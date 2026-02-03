/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//		            MarkSystem
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"

#include <cfloat>
#include <cassert>

CKObjectDeclaration	*FillBehaviorMarkSystemDecl();
CKERROR CreateMarkSystemProto(CKBehaviorPrototype **);
int MarkSystemFun(const CKBehaviorContext& behcontext);
CKERROR MarkSystemCallback(const CKBehaviorContext& behcontext);

#define MARKSINGLE		0
#define MARKBANDSTART	1
#define MARKBANDIN		2
#define MARKBANDEND		3

#define MARKSTYLE		3

#define STANDARDUVS		4

class MarkPolygon
{
public:
	
	// Ctor
	MarkPolygon() {}

	////
	// Methods

	void	AddVertex(const VxVector& iP)
	{
		vertices.PushBack(iP);
	}

	enum {
		OUTSIDE = 0,
		INSIDE	= 1,
		CLIPPED = 2
	};

	CKBOOL	Clip(const VxPlane& iPlane)
	{
		int vcount = vertices.Size();
		XArray<VxVector> newVertices(vcount);

		float dist0 = iPlane.Classify(vertices[0]);
		CKBOOL inside = (dist0 <= 0.0f);
		CKBOOL clipped = FALSE;

		float dist1 = dist0;
		int i;
		for (i=1; i<vcount; ++i) { // n-1 first edges
			float dist2 = iPlane.Classify(vertices[i]);

			/////////////////////////////////////
			// Sutherland - Hodgeman clipping
			
			if (inside && (dist2 <= 0.0f)) { // Both inside
				newVertices.PushBack(vertices[i]);
			} else if (!inside	&& (dist2 <= -EPSILON)) {  // Going In
				clipped = inside = TRUE;
				float d = dist1/(dist1-dist2);
				VxVector t( vertices[i-1].x + (vertices[i].x-vertices[i-1].x)*d,
							vertices[i-1].y + (vertices[i].y-vertices[i-1].y)*d,
							vertices[i-1].z + (vertices[i].z-vertices[i-1].z)*d);
				newVertices.PushBack(t);
				newVertices.PushBack(vertices[i]);
			} else if (inside	&& dist2 >= EPSILON) { // Going out
				clipped = TRUE;
				inside = FALSE;
				float d = dist1/(dist1-dist2);
				VxVector t( vertices[i-1].x + (vertices[i].x-vertices[i-1].x)*d,
							vertices[i-1].y + (vertices[i].y-vertices[i-1].y)*d,
							vertices[i-1].z + (vertices[i].z-vertices[i-1].z)*d);
				newVertices.PushBack(t);
			} else clipped = TRUE; // Both out

			dist1 = dist2;
		}

		// last edge
		if (inside && (dist0 <= 0.0f)) { // Both inside
			newVertices.PushBack(vertices[0]);
		} else if (!inside	&& (dist0 <= -EPSILON)) {  // Going In
			clipped = inside = TRUE;
			float d = dist1/(dist1-dist0);
			VxVector t( vertices[i-1].x + (vertices[0].x-vertices[i-1].x)*d,
						vertices[i-1].y + (vertices[0].y-vertices[i-1].y)*d,
						vertices[i-1].z + (vertices[0].z-vertices[i-1].z)*d);
			newVertices.PushBack(t);
			newVertices.PushBack(vertices[0]);
		} else if (inside	&& dist0 >= EPSILON) { // Going out
			clipped = TRUE;
			inside = FALSE;
			float d = dist1/(dist1-dist0);
			VxVector t( vertices[i-1].x + (vertices[0].x-vertices[i-1].x)*d,
						vertices[i-1].y + (vertices[0].y-vertices[i-1].y)*d,
						vertices[i-1].z + (vertices[0].z-vertices[i-1].z)*d);
			newVertices.PushBack(t);
		} else clipped = TRUE; // Both out

		if (!clipped) return INSIDE; // All IN
		
		if (newVertices.Size() < 3) return OUTSIDE; // All Out

		// change the polygon to the clipped one
		vertices.Swap(newVertices); 
		return CLIPPED;
	}

	CKBOOL	Clip(const VxFrustum& iFrustum)
	{
		CKBOOL clip = FALSE;
		clip |= Clip(iFrustum.GetLeftPlane());
		clip |= Clip(iFrustum.GetRightPlane());
		clip |= Clip(iFrustum.GetFarPlane());
		clip |= Clip(iFrustum.GetBottomPlane());
		clip |= Clip(iFrustum.GetNearPlane());
		clip |= Clip(iFrustum.GetUpPlane());
		return clip;
	}

	////
	// Members

	XArray<VxVector>	vertices;
	VxVector			normal;
};


class Mark
{
public:
	int			GetStyle() {return (m_Mode&MARKSTYLE);}

	VxVector	m_Positions[4]; // position relative to the entity of the 4 vertices compounding the mark
	VxColor		m_Color;		// color of the mark

	DWORD		m_ColorPacked;  // contains the color packed into one DWORD
	DWORD		m_Mode;			// mode of the mark, between single and band
	CK_ID		m_Entity;		// entity porting the mark
	CK3dEntity*	m_CheckEntity;	// check to be sure the entity is still the same
		
	float		m_DeltaAlpha;	// evolution of the alpha of the color
	float		m_Lifespan;
	Mark*		m_Next;
	Mark*		m_Prev;

	VxRect		m_UVs;			// uvs of the mark (the band use the first 2, the single uses the four)
	float		m_FadeTime;		// time when the mark will begin to fade
};

class DecalMark
{
public:
	DecalMark():m_Vertices(NULL),m_VerticesCount(0),m_VerticesACount(0),
		m_Indices(NULL),m_IndicesCount(0),m_IndicesACount(0)
	{}
	~DecalMark()
	{
		delete [] m_Vertices;
		delete [] m_Indices;
	}
	struct Vertex
	{
		VxVector	pos;
		VxUV		uvs;
	};

	void CheckVerticesCount(int count) {
		if (m_VerticesACount < count) {
			delete [] m_Vertices;
			m_Vertices = new Vertex[count];
			XASSERT(m_Vertices != 0);
			m_VerticesACount = count;
		}

		m_VerticesCount = count;
	}

	void CheckIndicesCount(int count) {
		if (m_IndicesACount < count) {
			delete [] m_Indices;
			m_Indices = new WORD[count];
			XASSERT(m_Indices != 0);
			m_IndicesACount = count;
		}

		m_IndicesCount = count;
	}

	void Weld(VxVector* iNormals,VxVector* ioWNormals);

	Vertex*		m_Vertices;
	WORD		m_VerticesCount;
	WORD		m_VerticesACount;

	WORD*		m_Indices;
	WORD		m_IndicesCount;
	WORD		m_IndicesACount;

	VxColor		m_Color;		// color of the mark

	DWORD		m_ColorPacked;  // contains the color packed into one DWORD
	DWORD		m_Mode;			// mode of the mark, between single and band
	CK_ID		m_Entity;		// entity porting the mark
	CK3dEntity*	m_CheckEntity;	// check to be sure the entity is still the same
		
	float		m_DeltaAlpha;	// evolution of the alpha of the color
	float		m_Lifespan;
	DecalMark*	m_Next;
	DecalMark*	m_Prev;

	float		m_FadeTime;		// time when the mark will begin to fade
};


// XHashFun defined for a VxVector
template<> struct XHashFun<VxVector> {
	int operator()(const VxVector& v) const { 
		return (int)((*(int*)&v.x^*(int*)&v.y)^*(int*)&v.z); 
	}
};
typedef XHashFun<VxVector> XHashFunVector;

void 
DecalMark::Weld(VxVector* iNormals, VxVector* ioWnormals)
{
#pragma todo("Faire le Weld differement")

	int i = 0;
	// clean the lowest bit of the float
	for (i = 0; i < m_VerticesCount; ++i) {
		VxVector& v = m_Vertices[i].pos;
		*(int*)&v.x &= 0xfffffff0;
		*(int*)&v.y &= 0xfffffff0;
		*(int*)&v.z &= 0xfffffff0;
	}

	XHashTable<int,VxVector,XHashFunVector> table(m_VerticesCount);
	
	XArray<WORD> remap;
	remap.Resize(m_VerticesCount);
	remap.Fill(-1);

	int index = 0;
	for (i=0; i<m_VerticesCount; ++i) {
		XHashTable<int,VxVector,XHashFunVector>::Pair p = table.TestInsert(m_Vertices[i].pos,index); 
		
		if (p.m_New) { // new vertex
			remap[i] = index++;
		} else {
			remap[i] = *(p.m_Iterator);
		}
	}

	// remap the vertices
	for (i=0; i<m_VerticesCount; ++i) {
		if (remap[i] != (WORD)-1) { // vertex remapped
			m_Vertices[(int)remap[i]] = m_Vertices[i];
			ioWnormals[(int)remap[i]] += iNormals[i];
		}
	}

	// normalize normals
	for (i=0; i<index; ++i) {
		ioWnormals[i].Normalize();
	}

	// remap the faces
	WORD* face = m_Indices;

	for (i=0; i<m_IndicesCount/3; ++i, face += 3) {
		*(face+0) = remap[*(face+0)];
		*(face+1) = remap[*(face+1)];
		*(face+2) = remap[*(face+2)];
	}

	m_VerticesCount = index;
}


class MarkSystem
{
public:
	// Constructor
	MarkSystem()
	{
		m_MarksNumber	= 0;
		m_DecalVerticesNumber	= 0;
		m_DecalIndicesNumber	= 0;

		m_FreeMarks		= NULL;
		m_FreeDecalMarks= NULL;

		m_NextMarkToDie = NULL;
		m_NextDecalMarkToDie = NULL;
	}

	void Clear() {
		
		m_FreeMarks = m_MarksPool.Begin();
		m_FreeDecalMarks = m_DecalMarksPool.Begin();

		m_MarksNumber = 0;

		m_DecalVerticesNumber	= 0;
		m_DecalIndicesNumber	= 0;

		int loop;
		for (loop = 0; loop < m_MarksPool.Size() - 1; loop++) {
			m_MarksPool[loop].m_Next = &m_MarksPool[loop + 1];
		}	
		if (m_MarksPool.Size()) m_MarksPool[m_MarksPool.Size() - 1].m_Next = NULL;

		for (loop = 0; loop < m_DecalMarksPool.Size() - 1; loop++) {
			m_DecalMarksPool[loop].m_Next = &m_DecalMarksPool[loop + 1];
		}	
		if (m_DecalMarksPool.Size()) m_DecalMarksPool[m_DecalMarksPool.Size() - 1].m_Next = NULL;

		/*
		XSHashTableMarksIt end		= m_MaterialMarks.End();
		for (XSHashTableMarksIt begin	= m_MaterialMarks.Begin(); begin != end; ++begin) {
			MaterialMark& mm = *begin;

			mm.m_Marks		= NULL;
			mm.m_LastMark	= NULL;
		}
		*/
		m_MaterialMarks.Clear();

		m_NextMarkToDie = NULL;
		m_NextDecalMarkToDie = NULL;
	}

	// Check the size of the allocated marks
	void CheckSize(int n, CKBOOL decalmarks) 
	{
		if (decalmarks) {
			if (n != m_DecalMarksPool.Size()) {
				m_DecalMarksPool.Resize(n);
				Clear();
			}
			m_MarksPool.Clear(); // just to be sure
		} else {
			if (n != m_MarksPool.Size()) {
				m_MarksPool.Resize(n);
				Clear();
			}
			m_DecalMarksPool.Clear();
		}

	}

	static void RenderMarkSystem(CKRenderContext *dev,void *arg);
	
	// Add a new mark
	void AddSingleMark(const VxVector& p, const VxVector& n, const VxVector& d, CK3dEntity* ref,const VxColor& c,float size,float life,CK_ID mat,float fadetime,const VxRect& uvs,float iOffset,CKBOOL random);
	void AddContinuousMark(const VxVector& p, const VxVector& n,CK3dEntity* ref,const VxColor& c,float size,float life,float fadetime,CKBOOL last,CK_ID mat,float iOffset);
	void AddDecalMark(const VxVector& p, const VxVector& n, const VxVector& d, CK3dEntity* ref,const VxColor& c,float size,float life,CK_ID mat,float fadetime,const VxRect& uvs,float iOffset,CKBOOL random,CKBOOL wholePolygon);

	// Updates the marks
	void Update(float deltat);

	// the marks pool
	XSArray<Mark>			m_MarksPool;
	// the marks pool
	XClassArray<DecalMark>	m_DecalMarksPool;

	// number of active marks
	int				m_MarksNumber;
	// number of active decal marks
	int				m_DecalVerticesNumber;
	int				m_DecalIndicesNumber;

	class MaterialMark
	{
	public:
		// Methods
		MaterialMark():m_Marks(NULL),m_LastMark(NULL),m_NextToDie(NULL),m_DecalMarks(NULL),m_LastDecalMark(NULL),m_NextDecalToDie(NULL) {}
		CKBOOL Update(MarkSystem& ms, float deltat);

		///
		// Members

		// the marks to draw
		Mark*			m_Marks;
		Mark*			m_LastMark;
		Mark*			m_NextToDie;

		// the decal marks to draw
		DecalMark*		m_DecalMarks;
		DecalMark*		m_LastDecalMark;
		DecalMark*		m_NextDecalToDie;
	};

	Mark*		FreeLastMark();
	void		AddNewMark(MaterialMark& iMark,Mark* m);

	Mark*		FreeLastContinuousMark(MaterialMark& iMark);
	void		AddNewContinuousMark(MaterialMark& iMark,Mark* m);

	DecalMark*	FreeLastDecalMark();
	void		AddNewDecalMark(MaterialMark& iMark,DecalMark* m);

	typedef XSHashTable<MaterialMark,CK_ID>		XSHashTableMarks;
	typedef XSHashTableMarks::Iterator			XSHashTableMarksIt;
	
	XSHashTableMarks	m_MaterialMarks;
	MaterialMark*		m_NextMarkToDie;
	MaterialMark*		m_NextDecalMarkToDie;

	Mark*				m_FreeMarks;
	DecalMark*			m_FreeDecalMarks;
};

CKBOOL RenderMarkFrame(CKRenderContext *Dev,CKRenderObject* ent,void *Argument)
{
	MarkSystem::RenderMarkSystem(Dev,Argument);
	return TRUE;
}

CKBOOL 
MarkSystem::MaterialMark::Update(MarkSystem& ms,float deltat) 
{
	float minLifespan = FLT_MAX;

	{
	Mark* m = m_Marks;
	while (m) {
		if (m->m_Lifespan < 0) { // The mark should die
			if (m->GetStyle() == MARKBANDSTART) { // we are removing a band start
				if (m->m_Prev) m->m_Prev->m_Mode = MARKBANDSTART;
			}
			
			Mark* tmp = m->m_Next;
			if (m->m_Prev) m->m_Prev->m_Next = m->m_Next;
			else m_Marks = m->m_Next; // the fist mark is dying
			if (m->m_Next) m->m_Next->m_Prev = m->m_Prev;
			else m_LastMark = m->m_Prev;
			// we update the free marks
			m->m_Next	= ms.m_FreeMarks;
			ms.m_FreeMarks = m; 
			m = tmp;

			--ms.m_MarksNumber;
		} else { // Not die just yet
			if (XAbs(m->m_Lifespan) > EPSILON) { // it s not an infinite mark
				m->m_Lifespan -= deltat;
				if (XAbs(m->m_Lifespan) < EPSILON) m->m_Lifespan -= 1.0f;

				// Maybe this is not what the user want... Choose ?
				if (m->m_Lifespan < m->m_FadeTime) {
					m->m_Color.a += m->m_DeltaAlpha*deltat;
					m->m_ColorPacked = RGBAFTOCOLOR(&m->m_Color);
				}

				if(m->m_Lifespan < minLifespan) {
					m_NextToDie = m;
					minLifespan = m->m_Lifespan;
				}
			} 
			
			// Next Mark
			m = m->m_Next;
		}
	}
	}

	minLifespan = FLT_MAX;

	{
	DecalMark* m = m_DecalMarks;
	while (m) {
		if (m->m_Lifespan < 0) { // The mark should die
			DecalMark* tmp = m->m_Next;
			if (m->m_Prev) m->m_Prev->m_Next = m->m_Next;
			else m_DecalMarks = m->m_Next; // the fist mark is dying
			if (m->m_Next) m->m_Next->m_Prev = m->m_Prev;
			else m_LastDecalMark = m->m_Prev;
			// we update the free marks
			m->m_Next	= ms.m_FreeDecalMarks;
			ms.m_FreeDecalMarks = m; 
			
			// Decrease the vertices and indices count
			ms.m_DecalVerticesNumber -= m->m_VerticesCount;
			ms.m_DecalIndicesNumber -= m->m_IndicesCount;

			m = tmp;

		} else { // Not die just yet
			if (XAbs(m->m_Lifespan) > EPSILON) { // it s not an infinite mark
				m->m_Lifespan -= deltat;
				if (XAbs(m->m_Lifespan) < EPSILON) m->m_Lifespan -= 1.0f;

				// Maybe this is not what the user want... Choose ?
				if (m->m_Lifespan < m->m_FadeTime) {
					m->m_Color.a += m->m_DeltaAlpha*deltat;
					m->m_ColorPacked = RGBAFTOCOLOR(&m->m_Color);
				}

				if(m->m_Lifespan < minLifespan) {
					m_NextDecalToDie = m;
					minLifespan = m->m_Lifespan;
				}
			} 
			
			// Next Mark
			m = m->m_Next;
		}
	}
	}
	
	return (m_Marks!=NULL) || (m_DecalMarks!=NULL); // No more marks, we must return FALSE to be destroyed
}

void 
MarkSystem::Update(float deltat) 
{
	XSHashTableMarksIt begin	= m_MaterialMarks.Begin();
	XSHashTableMarksIt end		= m_MaterialMarks.End();
	
	float minLifespan = FLT_MAX;
	float minDecalLifespan = FLT_MAX;

	while (begin != end) {
		MaterialMark* m = &(*begin);
		if (m->Update(*this,deltat)) {
			
			if(m->m_NextToDie && m->m_NextToDie->m_Lifespan < minLifespan) {
				minLifespan = m->m_NextToDie->m_Lifespan;
				m_NextMarkToDie = m;
			}
			
			if(m->m_NextDecalToDie && m->m_NextDecalToDie->m_Lifespan < minDecalLifespan) {
				minDecalLifespan = m->m_NextDecalToDie->m_Lifespan;
				m_NextDecalMarkToDie = m;
			}
				
			++begin;
		} else { // the mark material is empty
			begin = m_MaterialMarks.Remove(begin);
		}

	}
}

#define ISZERO(a) XAbs(a) < EPSILON

Mark*
MarkSystem::FreeLastMark()
{
	assert(m_NextMarkToDie);
	assert(m_NextMarkToDie->m_DecalMarks);	

	MaterialMark* mark = m_NextMarkToDie;

	if (mark->m_LastMark == mark->m_Marks) { // there is 1 mark
		Mark* m = mark->m_Marks; 
		assert(m->m_Prev == NULL);
		assert(m->m_Next == NULL);
		mark->m_Marks		= NULL;
		mark->m_LastMark	= NULL;
		mark->m_NextToDie	= NULL;
		return m;	
	}
	
	Mark* m = mark->m_NextToDie;

	if(m->m_Prev == NULL) { // first mark
		mark->m_Marks	= m->m_Next;
		mark->m_Marks->m_Prev = NULL;		
	}
	else if(m->m_Next == NULL) { // last mark
		mark->m_LastMark = m->m_Prev;
		mark->m_LastMark->m_Next = NULL;				
	}
	else {
		m->m_Prev->m_Next = m->m_Next;
		m->m_Next->m_Prev = m->m_Prev;	
	}

	m->m_Next = NULL;
	m->m_Prev = NULL;	

	return m;
}

Mark*
MarkSystem::FreeLastContinuousMark(MaterialMark& iMark)
{
	if (iMark.m_LastMark == iMark.m_Marks) { // there is 1 mark
		Mark* m = iMark.m_Marks; 
		assert(m->m_Prev == NULL);
		assert(m->m_Next == NULL);
		iMark.m_Marks		= NULL;
		iMark.m_LastMark	= NULL;
		return m;
	} else { // at least 2 marks
		Mark* m = iMark.m_LastMark;
		if (m->GetStyle() == MARKBANDSTART) { // we are removing a band start
			if (m->m_Prev) m->m_Prev->m_Mode = MARKBANDSTART;
		}
		iMark.m_LastMark->m_Prev->m_Next = m->m_Next;
		iMark.m_LastMark = iMark.m_LastMark->m_Prev;
		if (m->m_Next) m->m_Next->m_Prev = m->m_Prev;
		m->m_Next = NULL;
		m->m_Prev = NULL;
		return m;			
	}
}

void	
MarkSystem::AddNewMark(MaterialMark& iMark,Mark* m)
{
	if (iMark.m_Marks) {
		iMark.m_LastMark->m_Next	= m;
		m->m_Next					= NULL;
		m->m_Prev					= iMark.m_LastMark;
		iMark.m_LastMark			= m;
	} else { // First mark
		m->m_Next				= NULL;
		m->m_Prev				= NULL;
		iMark.m_Marks			= m;
		iMark.m_LastMark		= m;
		iMark.m_NextToDie		= m;
	}
}

void	
MarkSystem::AddNewContinuousMark(MaterialMark& iMark,Mark* m)
{
	if (iMark.m_Marks) {
		iMark.m_Marks->m_Prev	= m;
		m->m_Next					= iMark.m_Marks;
		m->m_Prev					= NULL;
		iMark.m_Marks			= m;
	} else { // First mark
		m->m_Next				= NULL;
		m->m_Prev				= NULL;
		iMark.m_Marks			= m;
		iMark.m_LastMark		= m;
		iMark.m_NextToDie		= m;
	}
}

DecalMark*
MarkSystem::FreeLastDecalMark()
{
	assert(m_NextDecalMarkToDie);
	assert(m_NextDecalMarkToDie->m_DecalMarks);

	MaterialMark* mark = m_NextDecalMarkToDie;

	m_DecalIndicesNumber	-= mark->m_LastDecalMark->m_IndicesCount;
	m_DecalVerticesNumber	-= mark->m_LastDecalMark->m_VerticesCount;

	if (mark->m_LastDecalMark == mark->m_DecalMarks) { // there is 1 mark
		DecalMark* m = mark->m_DecalMarks; 
		assert(m->m_Prev == NULL);
		assert(m->m_Next == NULL);
		mark->m_DecalMarks		= NULL;
		mark->m_LastDecalMark	= NULL;
		mark->m_NextDecalToDie	= NULL;
		return m;	
	}
	
	DecalMark* m = mark->m_NextDecalToDie;

	if(m->m_Prev == NULL) { // first mark
		mark->m_DecalMarks	= m->m_Next;
		mark->m_DecalMarks->m_Prev = NULL;		
	}
	else if(m->m_Next == NULL) { // last mark
		mark->m_LastDecalMark = m->m_Prev;
		mark->m_LastDecalMark->m_Next = NULL;				
	}
	else {
		m->m_Prev->m_Next = m->m_Next;
		m->m_Next->m_Prev = m->m_Prev;	
	}

	m->m_Next = NULL;
	m->m_Prev = NULL;	

	return m;

	/*
	if (iMark.m_LastDecalMark == iMark.m_DecalMarks) { // there is 1 mark
		DecalMark* m = iMark.m_DecalMarks; 
		assert(m->m_Prev == NULL);
		assert(m->m_Next == NULL);
		iMark.m_DecalMarks		= NULL;
		iMark.m_LastDecalMark	= NULL;
		return m;
	} else { // at least 2 marks
		DecalMark* m = iMark.m_LastDecalMark;
		iMark.m_LastDecalMark->m_Prev->m_Next = m->m_Next;
		iMark.m_LastDecalMark = iMark.m_LastDecalMark->m_Prev;
		if (m->m_Next) m->m_Next->m_Prev = m->m_Prev;
		m->m_Next = NULL;
		m->m_Prev = NULL;
		return m;			
	}
	*/
}

void	
MarkSystem::AddNewDecalMark(MaterialMark& iMark,DecalMark* m)
{
	if (iMark.m_DecalMarks) {
		iMark.m_LastDecalMark->m_Next	= m;
		m->m_Next						= NULL;
		m->m_Prev						= iMark.m_LastDecalMark;
		iMark.m_LastDecalMark			= m;
	} else { // First mark
		m->m_Next				= NULL;
		m->m_Prev				= NULL;
		iMark.m_DecalMarks			= m;
		iMark.m_LastDecalMark		= m;
		iMark.m_NextDecalToDie		= m;
	}
}

void 
MarkSystem::AddContinuousMark(const VxVector& p, const VxVector& n,CK3dEntity* ref,const VxColor& c,float size,float life,float fadetime,CKBOOL last,CK_ID material, float iOffset)
{
	VxVector point(p);
	VxVector normal(n);
	if (ref) {
		ref->Transform(&point,&p);
		ref->TransformVector(&normal,&n);
	}
	if (normal == VxVector::axis0()) {
		normal = VxVector::axisY();
	}
	// just in case...
	normal.Normalize();

	point += normal*iOffset;

	MaterialMark& mark = *(m_MaterialMarks.InsertUnique(material,MaterialMark()));

	VxVector lastpos;
	Mark* oldmark = mark.m_Marks;
	CKBOOL first = TRUE;
	CKBOOL second = FALSE;
	
	if (oldmark) { // We have to test if we have move enough
		if (oldmark->GetStyle() != MARKBANDEND) { // we are not the first
			if (oldmark->GetStyle() == MARKBANDSTART) { // we are the second
				second = TRUE;
			}
			first = FALSE;
			lastpos = oldmark->m_Positions[2];
			if (SquareMagnitude(oldmark->m_Positions[2]-point) <= 0.01f) { // Same position
				//if (last) oldmark->m_Mode = MARKBANDEND; ?????????????????
				return;
			}
		}
	}

	if (first && last) return;

	// new mark
	Mark* m = NULL;
	
	if (!m_FreeMarks) { // No more marks free
		// we'll have to pick from oldest existing marks...
		m = FreeLastContinuousMark(mark);
	} else {
		m = m_FreeMarks;
		m_FreeMarks = m->m_Next;
		
		++m_MarksNumber;
	}


	// we insert the mark in the active mark list
	AddNewContinuousMark(mark,m);
	/*
	if (mark.m_Marks) mark.m_Marks->m_Prev = m;
	m->m_Next			= mark.m_Marks;
	m->m_Prev			= NULL;
	mark.m_Marks		= m;
	*/

	// the halfsize is enough
	size *= 0.5f;

	VxVector dir;
	if (first) {
		dir = VxVector::axisY();
	} else { // not the first
		dir = Normalize(point - lastpos);
	}

	VxVector v = Normalize(CrossProduct(dir,normal));
	
	// adjustement with size
	v *= size;

	// Positions
	m->m_Positions[0] = point + v;
	m->m_Positions[1] = point - v;
	m->m_Positions[2] = point; // for future use

	// Life
	m->m_Lifespan = life;
	m->m_FadeTime = fadetime;
	
	// we must now reshape the oldposition
	if (second) {
	  oldmark->m_Positions[0] = oldmark->m_Positions[2] + v;
	  oldmark->m_Positions[1] = oldmark->m_Positions[2] - v;
	}

	// Uvs
	if (!first) {
		float uvstart = (oldmark->m_UVs.left+oldmark->m_UVs.right)*0.5f;
		VxVector startpos = oldmark->m_Positions[2];
		VxVector dir =Normalize(m->m_Positions[2] - startpos);
		m->m_UVs.left = uvstart+DotProduct(m->m_Positions[1]-startpos,dir);
		m->m_UVs.right = uvstart+DotProduct(m->m_Positions[0]-startpos,dir);
	} else { // first point
		m->m_UVs.left = 0.0f;
		m->m_UVs.right = 0.0f;
	}
	  
	// colors
	m->m_Color			= c;
	m->m_ColorPacked	= RGBAFTOCOLOR(&c);
	m->m_DeltaAlpha		= -c.a/fadetime;

	// Position in the band
	if (first) m->m_Mode = MARKBANDSTART;
	else if (last) m->m_Mode = MARKBANDEND;
	else m->m_Mode = MARKBANDIN;

}

void 
MarkSystem::AddSingleMark(const VxVector& p, const VxVector& n, const VxVector& d, CK3dEntity* ref,const VxColor& c,float size,float life,CK_ID material,float fadetime,const VxRect& uvs, float iOffset,CKBOOL random)
{
	// Getting the material mark
	MaterialMark& mark = *(m_MaterialMarks.InsertUnique(material,MaterialMark()));

	Mark* m = NULL;
	
	if (!m_FreeMarks) { // No more marks free
		// we'll have to pick from oldest existing marks...
		m = FreeLastMark();
	} else {
		m = m_FreeMarks;
		m_FreeMarks = m->m_Next;
		++m_MarksNumber;
	}

	// we insert the mark in the active mark list
	AddNewMark(mark,m);

	VxVector point(p);
	VxVector normal(n);

	// we store the referential, for the mark to be attached to it
	m->m_CheckEntity	= ref;
	m->m_Entity			= CKOBJID(ref);

	VxVector entscale(1.0f,1.0f,1.0f);
	if (ref) {
		ref->GetScale(&entscale,FALSE);
		iOffset /= Magnitude(entscale);
		entscale = 1.0f / entscale;
	}
	
	point += normal*iOffset;

	// the halfsize is enough
	size *= 0.5f;

	VxVector v;

	if (d == VxVector::axis0()) {
		if (ISZERO(normal.x) && ISZERO(normal.z)) 
			v = VxVector::axisZ();
		else 
			v = Normalize(CrossProduct(VxVector::axisY(),normal));
	} else {
		v = Normalize(d);
	}

	if (random) {
		float angle = rand() * (2*PI) / RAND_MAX;
		v = Rotate(v,normal,angle);
	}
	
	VxVector w = Normalize(CrossProduct(normal,v));
	// adjustement with size
	v *= size;
	w *= size;
	if (ref) {
		v *= entscale;
		w *= entscale;
	}

	// Positions
	m->m_Positions[0] = point + v - w;
	m->m_Positions[1] = point + v + w;
	m->m_Positions[2] = point - v - w;
	m->m_Positions[3] = point - v + w;

	// Life
	m->m_Lifespan = life;
	m->m_FadeTime = fadetime;

	// colors
	m->m_Color		= c;
	m->m_ColorPacked= RGBAFTOCOLOR(&c);
	m->m_DeltaAlpha = -c.a/fadetime;

	// Last One ? for the moment no
	m->m_Mode = MARKSINGLE;

	// UVs
	if (uvs.IsNull()) {
		m->m_Mode |= STANDARDUVS;
	} else {
		m->m_UVs = uvs;
	}
}

void 
MarkSystem::AddDecalMark(const VxVector& p, const VxVector& n, const VxVector& d, CK3dEntity* ref,const VxColor& c,float size,float life,CK_ID material,float fadetime,const VxRect& uvs, float iOffset,CKBOOL random,CKBOOL wholePolygon)
{
	// Getting the material mark
	MaterialMark& mark = *(m_MaterialMarks.InsertUnique(material,MaterialMark()));

	DecalMark* m = NULL;
	
	if (!m_FreeDecalMarks) { // No more marks free
		// we'll have to pick from oldest existing marks...
		m = FreeLastDecalMark();
	} else {
		m = m_FreeDecalMarks;
		m_FreeDecalMarks = m->m_Next;
	}

	// we insert the mark in the active mark list
	AddNewDecalMark(mark,m);

	VxVector point(p);
	VxVector normal(n);

	// we store the referential, for the mark to be attached to it
	m->m_CheckEntity	= ref;
	m->m_Entity			= CKOBJID(ref);

	VxVector entscale(1.0f,1.0f,1.0f);
	if (ref) {
		ref->GetScale(&entscale,FALSE);
		iOffset /= Magnitude(entscale);
		entscale = 1.0f / entscale;
	}
	
	// the halfsize is enough
	size *= 0.5f;

	VxVector v;
	VxVector w;
	if (d == VxVector::axis0()) {
		if (XAbs(normal.Dot(VxVector::axisY())) < 0.8) {
			v = VxVector::axisY();
		} else {
			v = VxVector::axisX();
		}
	} else {
		v = Normalize(d);
	}

	if(random) {
		float angle = rand() * (2*PI) / RAND_MAX;
		v = Rotate(v,normal,angle);		
	}	
	w = Normalize(CrossProduct(v,normal));

	//if (ISZERO(normal.x) && ISZERO(normal.z)) v = VxVector::axisZ();
	//else v = Normalize(CrossProduct(VxVector::axisY(),normal));
	//VxVector w = Normalize(CrossProduct(normal,v));

	// adjustement with size
	VxVector sv = v*size;
	VxVector sw = w*size;
	VxVector sdir = normal*size;
	if (ref) {
		sv *= entscale;
		sw *= entscale;
		sdir *= entscale;
	}

	// we now can produce 6 planes to classify
	VxPlane planes[6];
	planes[0].Create(normal, p+sdir); // back plane
	planes[1].Create(-normal, p-sdir); // front plane
	planes[2].Create(v, p+sv); // top plane
	planes[3].Create(-v, p-sv); // bottom plane
	planes[4].Create(w, p+sw); // right plane
	planes[5].Create(-w, p-sw); // left plane

	CKContext* ctx = ref->GetCKContext();

	/*
	CKRenderManager* rm = ctx->GetRenderManager();
	rm->RegisterPlane(planes[0], p+sdir, 0x00ffffff, 50000.0f, &ref->GetWorldMatrix());
	rm->RegisterPlane(planes[1], p-sdir, 0x0000ff00, 50000.0f, &ref->GetWorldMatrix());
	rm->RegisterPlane(planes[2], p+sv, 0x000000ff, 50000.0f, &ref->GetWorldMatrix());
	rm->RegisterPlane(planes[3], p-sv, 0x00ffff00, 50000.0f, &ref->GetWorldMatrix());
	rm->RegisterPlane(planes[4], p+sw, 0x00ff00ff, 50000.0f, &ref->GetWorldMatrix());
	rm->RegisterPlane(planes[5], p-sw, 0x0000ffff, 50000.0f, &ref->GetWorldMatrix());
	*/
	
	// we now classify the mesh vertices
	CKMesh* mesh = (CKMesh*)ref->GetCurrentMesh();
	if (!mesh) return;

	int vcount = mesh->GetVertexCount();

	///
	// First, flag the vertex to the frustum

	VxScratch mem(vcount * sizeof(CKDWORD));
	
	CKDWORD* vflags = (CKDWORD*)mem.Mem();
	
	CKDWORD pStride;
	void*	ptr = mesh->GetPositionsPtr(&pStride);
	XPtrStrided<VxVector> vpos(ptr,pStride);

	CKDWORD nStride;
	void*	nptr = mesh->GetNormalsPtr(&nStride);
	XPtrStrided<VxVector> vnorm(nptr,nStride);
	
	for (int i=0; i<vcount; ++i) {
		DWORD flags = 0;
		// Classification of the vertex to the 6 planes
		if (planes[1].Classify(vpos[i]) > 0.0f)			flags |= VXCLIP_FRONT; // the vertex is fully off near
		else if (planes[0].Classify(vpos[i]) > 0.0f)	flags |= VXCLIP_BACK; // the vertex is fully off back
		if (planes[3].Classify(vpos[i]) > 0.0f)			flags |= VXCLIP_BOTTOM; // the vertex is fully off left
		else if (planes[2].Classify(vpos[i]) > 0.0f)	flags |= VXCLIP_TOP; // the vertex is fully off right
		if (planes[5].Classify(vpos[i]) > 0.0f)			flags |= VXCLIP_LEFT; // the vertex is fully off left
		else if (planes[4].Classify(vpos[i])> 0.0f)		flags |= VXCLIP_RIGHT; // the vertex is fully off right
		vflags[i] = flags;
	}


	///
	// now selection the faces

	XArray<CKWORD>			insideFaces;
	insideFaces.Reserve(4);

	XArray<VxVector>		insideVertices;
	insideVertices.Reserve(4);

	XArray<VxVector>		insideNormals;
	insideNormals.Reserve(4);

	XArray<WORD> verticesSrc2Dst;
	verticesSrc2Dst.Resize(vcount);
	verticesSrc2Dst.Fill(-1);

	int fcount = mesh->GetFaceCount();
	CKVINDEX* face = mesh->GetFacesIndices();

	XClassArray<MarkPolygon>	polygons;
	polygons.Reserve(fcount*3);

	int verticesNumber = 0;
	int facesNumber = 0;

	MarkPolygon pol;
	pol.vertices.Resize(9);

	for (int f=0; f<fcount; ++f, face+=3) {
		CKDWORD af = vflags[*(face+0)];
		CKDWORD bf = vflags[*(face+1)];
		CKDWORD cf = vflags[*(face+2)];

		const VxVector& fnormal = mesh->GetFaceNormal(f);
		if (DotProduct(normal,fnormal) < 0.1f) 
			continue;

		if (!(af&bf&cf)) { // Crossing or inside
			if (wholePolygon || (!af && !bf && !cf)) { // Inside
				for (int i=0; i<3; ++i) {
					int vertexIndex = *(face+i);
					if (verticesSrc2Dst[vertexIndex] == (WORD)-1) { // new vertex
						verticesSrc2Dst[vertexIndex] = insideVertices.Size();
					
						insideVertices.PushBack(vpos[vertexIndex]);
						insideNormals.PushBack(vnorm[vertexIndex]);
					}
					insideFaces.PushBack(verticesSrc2Dst[vertexIndex]);
				}
			}
			else { // Crossing

				pol.vertices.Resize(3);
				pol.vertices[0] = vpos[(int)*(face+0)];
				pol.vertices[1] = vpos[(int)*(face+1)];
				pol.vertices[2] = vpos[(int)*(face+2)];
				pol.normal = fnormal; 
				
				DWORD ff = (af^bf)|(af^cf);
				
				CKBOOL clip = FALSE;
				for (;;) {
					if (ff & VXCLIP_LEFT) {
						if (!pol.Clip(planes[5])) break;
					}
					if (ff & VXCLIP_RIGHT) {
						if (!pol.Clip(planes[4])) break;
					}
					if (ff & VXCLIP_FRONT) {
						if (!pol.Clip(planes[1])) break;
					}
					if (ff & VXCLIP_BACK) {
						if (!pol.Clip(planes[0])) break;
					}
					if (ff & VXCLIP_BOTTOM) {
						if (!pol.Clip(planes[3])) break;
					}
					if (ff & VXCLIP_TOP) {
						if (!pol.Clip(planes[2])) break;
					}

					clip = TRUE;
					break;
				}
				if (clip) { // The polygon is completely or partly inside
					
					verticesNumber	+= pol.vertices.Size();
					facesNumber		+= pol.vertices.Size()-2;
					
					polygons.PushBack(pol);
				}
			}
		}
	}


	// filling vertices
	if (insideVertices.Size()+verticesNumber) {
		m->CheckVerticesCount(insideVertices.Size()+verticesNumber);

		// Add the inside vertices
		int i = 0;
		for (VxVector* v = insideVertices.Begin(); v != insideVertices.End(); ++v) {
			m->m_Vertices[i++].pos = *v;
		}

		// then the crossing vertices
		for (MarkPolygon* poly = polygons.Begin(); poly != polygons.End(); ++poly) {
			for (VxVector* v = poly->vertices.Begin(); v != poly->vertices.End(); ++v) {				
				XASSERT(i < m->m_VerticesACount);
				m->m_Vertices[i++].pos = *v;
			}
		}

	}

	// filling normals
	VxScratch nmem(m->m_VerticesCount * sizeof(VxVector));	
	VxVector* normals = (VxVector*)nmem.Mem();
	
	if(m->m_VerticesCount) {
		int i = 0;
		for (VxVector* n = insideNormals.Begin(); n != insideNormals.End(); ++n) {
			normals[i++] = *n;
		}

		// then the crossing vertices
		for (MarkPolygon* p = polygons.Begin(); p != polygons.End(); ++p) {
			for (VxVector* v = p->vertices.Begin(); v != p->vertices.End(); ++v) {
				normals[i++] = p->normal;
			}			
		}
	}

	// filling faces indices
	if (insideFaces.Size()+facesNumber) {
		m->CheckIndicesCount(insideFaces.Size()+facesNumber*3);

		// Add the insides faces
		memcpy(m->m_Indices, insideFaces.Begin(), insideFaces.Size()*sizeof(WORD));

		// then the crossing faces
		WORD baseIndex = insideVertices.Size();
		WORD index = insideFaces.Size();
		for (MarkPolygon* pol = polygons.Begin(); pol != polygons.End(); ++pol) {
			int faceCount = pol->vertices.Size()-2;
			for (int i=0; i<faceCount; ++i) {
				m->m_Indices[index++] = baseIndex;
				m->m_Indices[index++] = baseIndex+i+1;
				m->m_Indices[index++] = baseIndex+i+2;
			}
			baseIndex += pol->vertices.Size();
		}
	}

	// UVs
	if (insideVertices.Size()+verticesNumber) {

		VxVector dir = -normal;

		VxMatrix dirMapper = VxMatrix::Identity();
		const VxMatrix& worldMat = ref->GetWorldMatrix();

		Vx3DRotateVector(&dirMapper[0], worldMat, &w);
		Vx3DRotateVector(&dirMapper[1], worldMat, &v);
		Vx3DRotateVector(&dirMapper[2], worldMat, &dir);
		Vx3DMultiplyMatrixVector(&dirMapper[3], worldMat, &point);

		VxMatrix invMapper;
		Vx3DInverseMatrix(invMapper, dirMapper);

		/*
		invMapper[0][0] = v.x;
		invMapper[1][0] = v.y;
		invMapper[2][0] = v.z;
		invMapper[0][1] = w.x;
		invMapper[1][1] = w.y;
		invMapper[2][1] = w.z;
		invMapper[0][2] = dir.x;
		invMapper[1][2] = dir.y;
		invMapper[2][2] = dir.z;
		invMapper[3][0] = -DotProduct(v, point);
		invMapper[3][1] = -DotProduct(w, point);
		invMapper[3][2] = -DotProduct(dir, point);
		*/		

		// Transfo Matrix creation
		VxMatrix mat2;
		Vx3DMultiplyMatrix(mat2,invMapper, worldMat);

		Vx2DVector tiling(1.0f/(size*2.0f), 1.0f/(size*2.0f));

		// Add planar mapping information to the matrix
		mat2[0][0] *= tiling.x; mat2[0][1] *= -tiling.y;
		mat2[1][0] *= tiling.x; mat2[1][1] *= -tiling.y;
		mat2[2][0] *= tiling.x; mat2[2][1] *= -tiling.y;

		mat2[3][0] *= tiling.x; mat2[3][1] *= -tiling.y; 
		mat2[3][0] += 0.5f; mat2[3][1] += 0.5f; 


		int count = m->m_VerticesCount;

		VxScratch memv(count * sizeof(VxVector4));

		VxStridedData src(m->m_Vertices, sizeof(DecalMark::Vertex));
		VxStridedData dst(memv.Mem(), sizeof(VxVector4));

		VxVector4* v4 = (VxVector4*)memv.Mem();

		Vx3DMultiplyMatrixVectorStrided(&dst, &src, mat2, count);

		XPtrStrided<VxUV> uvs(&m->m_Vertices[0].uvs, sizeof(DecalMark::Vertex));
		for (int i=0; i<count; ++i, ++uvs) {
			uvs->u = v4[i].x;
			uvs->v = v4[i].y;
		}
	}

	// weld
	VxScratch wnmem(m->m_VerticesCount * sizeof(VxVector));	
	VxVector* wnormals = (VxVector*)wnmem.Mem();
	memset(wnormals,0,m->m_VerticesCount * sizeof(VxVector));
	
	// display normals
	/*
	CKRenderManager* rm = ctx->GetRenderManager();
	VxRay ray;
	for(i=0; i<m->m_VerticesCount; ++i) {
		ray.m_Origin = m->m_Vertices[i].pos;
		ray.m_Direction = wnormals[i];
		rm->RegisterNormal(ray,0xff00ff00,5000.0f,&ref->GetWorldMatrix());
	}
	*/

	// apply offset to vertices
	if(iOffset) {
		m->Weld(normals,wnormals);
		for(int i=0; i<m->m_VerticesCount; ++i) {
			m->m_Vertices[i].pos += wnormals[i]*iOffset;
		}
	}


	// add the vertices and indices
	m_DecalIndicesNumber	+= m->m_IndicesCount;
	m_DecalVerticesNumber	+= m->m_VerticesCount;



	// Life
	m->m_Lifespan = life;
	m->m_FadeTime = fadetime;

	// colors
	m->m_Color		= c;
	m->m_ColorPacked= RGBAFTOCOLOR(&c);
	m->m_DeltaAlpha = -c.a/fadetime;

	// Last One ? for the moment no
	m->m_Mode = MARKSINGLE;
}

CKObjectDeclaration	*FillBehaviorMarkSystemDecl()
{                   
	CKObjectDeclaration *od = CreateCKObjectDeclaration("Mark System");	
	od->SetDescription("Creates marks (single or continuous) on surfaces.");
	/* rem:
	<SPAN CLASS=in>On: </SPAN>activates the building block.<BR>
	<SPAN CLASS=in>Off: </SPAN>deactivates the building block.<BR>
	<SPAN CLASS=in>Mark: </SPAN>creates a new mark.<BR>
	<SPAN CLASS=in>End Mark: </SPAN>ends a mark band.<BR>
	<BR>
	<SPAN CLASS=out>Exit On: </SPAN>is activated when On is activated.<BR>
	<SPAN CLASS=out>Exit Off: </SPAN>is activated when Off is activated.<BR>
	<SPAN CLASS=out>Exit Mark: </SPAN>is activated when Mark is activated.<BR>
	<SPAN CLASS=out>Exit End Mark: </SPAN>is activated when End Mark is activated.<BR>
	<BR>
	<SPAN CLASS=pin>Position: </SPAN>Position of the mark.<BR>
	<SPAN CLASS=pin>Normal: </SPAN>Normal of the mark.<BR>
	<SPAN CLASS=pin>Referential: </SPAN>Referential in which the position and normal are provided.<BR>
	<SPAN CLASS=pin>Color and Alpha: </SPAN>Color and alpha of the mark.<BR>
	<SPAN CLASS=pin>Size: </SPAN>Color and alpha of the mark.<BR>
	<SPAN CLASS=pin>Material: </SPAN>Material used by the marks (not considering the colors).<BR>
	<SPAN CLASS=pin>Lifespan: </SPAN>Life span of the marks.<BR>
	<SPAN CLASS=pin>Texture Factor:</SPAN>Texture mapping factor.<BR>
	<SPAN CLASS=pin>Fading Time:</SPAN>Duration of the mark fading.<BR>
	<SPAN CLASS=pin>UVs:</SPAN>Texture coordinates of the mark. (0,0,0,0) means the whole texture.<BR>
	<BR>
	<SPAN CLASS=setting>Maximum Marks:</SPAN>Maximum number of simultaneous marks.<BR>
	<SPAN CLASS=setting>Continuous Marks:</SPAN>Should the mark be continuous or not (it adds inputs and parameters).<BR>
	<SPAN CLASS=setting>Render Frame:</SPAN>If a 3D Frame is given, the marks will be rendered just after it, otherwise, rendering will be done
	after all the objects.<BR>
	*/
	od->SetType( CKDLL_BEHAVIORPROTOTYPE);
	od->SetGuid(CKGUID(0x9a06075,0x760a4720));
	od->SetAuthorGuid(VIRTOOLS_GUID);
	od->SetAuthorName("Virtools");
	od->SetVersion(0x00010000);
	od->SetCreationFunction(CreateMarkSystemProto);
	od->SetCompatibleClassId(CKCID_BEOBJECT);
	od->SetCategory("Visuals/FX");
	return od;
}

#define I_POSITION		0
#define I_NORMAL		1
#define I_REFERENTIAL	2
#define I_COLOR			3
#define I_SIZE			4
#define I_MATERIAL		5
#define I_LIFESPAN		6
#define I_FADINGTIME	7
#define I_UVS			8
#define I_OFFSET		9
#define I_FACTOR		10
#define I_WHOLEFACE		10
#define I_DIRECTION				10
#define I_DECAL_DIRECTION		11

CKERROR CreateMarkSystemProto(CKBehaviorPrototype **pproto)
{
	CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Mark System");
	if(!proto) return CKERR_OUTOFMEMORY;
	
	proto->DeclareInput("On");
	proto->DeclareInput("Off");
	proto->DeclareInput("Mark");
	proto->DeclareOutput("Exit On");
	proto->DeclareOutput("Exit Off");
	proto->DeclareOutput("Exit Mark");
	
	proto->DeclareInParameter("Position",CKPGUID_VECTOR,"0,0,0");
	proto->DeclareInParameter("Normal",CKPGUID_VECTOR,"0,1,0");
	proto->DeclareInParameter("Referential",CKPGUID_3DENTITY);
	proto->DeclareInParameter("Color and Alpha",CKPGUID_COLOR,"255,255,255,255");
	proto->DeclareInParameter("Size",CKPGUID_FLOAT,"1");
	proto->DeclareInParameter("Material", CKPGUID_MATERIAL);
	proto->DeclareInParameter("Lifespan",CKPGUID_TIME,"0m 5s 0ms");
	proto->DeclareInParameter("Fading Time",CKPGUID_TIME,"0m 1s 0ms");
	proto->DeclareInParameter("UVs",CKPGUID_RECT,"0,0,0,0");
	proto->DeclareInParameter("Position Offset",CKPGUID_FLOAT,"0");
	
	proto->DeclareLocalParameter(NULL, CKPGUID_POINTER);// Marks Data
	proto->DeclareSetting("Maximum Marks", CKPGUID_INT,"200");
	proto->DeclareSetting("Continuous Marks", CKPGUID_BOOL,"FALSE");
	proto->DeclareSetting("Supporting Entity", CKPGUID_3DENTITY);
	proto->DeclareSetting("Decal Marks", CKPGUID_BOOL, "FALSE"); // Not compatible with continuous
	proto->DeclareSetting("Random Orientation", CKPGUID_BOOL, "FALSE");
	
	proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
	proto->SetFunction(MarkSystemFun);
	proto->SetBehaviorFlags((CK_BEHAVIOR_FLAGS)(CKBEHAVIOR_INTERNALLYCREATEDINPUTPARAMS|CKBEHAVIOR_INTERNALLYCREATEDINPUTS|CKBEHAVIOR_INTERNALLYCREATEDOUTPUTS));
	
	proto->SetBehaviorCallbackFct( MarkSystemCallback  );
	
	*pproto = proto;
	return CK_OK;	
}

int 
MarkSystemFun(const CKBehaviorContext& behcontext)
{
	CKBehavior* beh = behcontext.Behavior;

	MarkSystem* marks = *(MarkSystem**)beh->GetLocalParameterReadDataPtr(0);

	if(beh->IsInputActive(0) ){ // We enter by 'ON'
		beh->ActivateInput(0, FALSE);
		beh->ActivateOutput(0);
	
		marks->Clear();
	} else { // we enter by off
		if(beh->IsInputActive(1) ){ // We enter by 'ON'
			beh->ActivateInput(1, FALSE);
			beh->ActivateOutput(1);
			
			return CKBR_OK;
		}
	}
	
	CK3dEntity* renderframe = (CK3dEntity*)beh->GetLocalParameterObject(3);
	if (renderframe) {
	
		if (renderframe->GetClassID() == CKCID_3DENTITY) {
			VxBbox box;
			box.Max.Set(10000.0f,10000.0f,10000.0f);
			box.Min.Set(-10000.0f,-10000.0f,-10000.0f);
			renderframe->SetBoundingBox(&box,TRUE);
		}
		renderframe->AddPostRenderCallBack(RenderMarkFrame,(void*)beh->GetID(),TRUE,TRUE);
	} else {
		// we add the render callback
		behcontext.CurrentRenderContext->AddPostRenderCallBack(MarkSystem::RenderMarkSystem,(void*)beh->GetID(),TRUE);
	}

	CKBOOL endmark = FALSE;

	if (beh->IsInputActive(3)) { // Finish a mark
		beh->ActivateInput(3,FALSE);
		beh->ActivateOutput(3);
		
		endmark = TRUE;
	}
	
	if (endmark || beh->IsInputActive(2)) { // New mark
		if (beh->IsInputActive(2)) {
			beh->ActivateInput(2,FALSE);
			beh->ActivateOutput(2);
		}

		VxVector p;
		beh->GetInputParameterValue(I_POSITION,&p);

		CK3dEntity* ref = (CK3dEntity*)beh->GetInputParameterObject(I_REFERENTIAL);

		VxVector n;
		beh->GetInputParameterValue(I_NORMAL,&n);

		VxColor c(1.0f,1.0f,1.0f,1.0f);
		beh->GetInputParameterValue(I_COLOR,&c);

		float size = 1.0f;
		beh->GetInputParameterValue(I_SIZE,&size);

		float life = 5000.0f;
		beh->GetInputParameterValue(I_LIFESPAN,&life);

		float offset = 0.0f;
		beh->GetInputParameterValue(I_OFFSET,&offset);

		CKMaterial* mat = (CKMaterial*)beh->GetInputParameterObject(I_MATERIAL);
		
		// fading Time
		float ftime = 1000.0f;
		beh->GetInputParameterValue(I_FADINGTIME,&ftime);
		
		// UVs
		VxRect uvs;
		beh->GetInputParameterValue(I_UVS,&uvs);

		CKBOOL cm = FALSE;
		beh->GetLocalParameterValue(2,&cm);

		CKBOOL dm = FALSE;
		beh->GetLocalParameterValue(4,&dm);

		CKBOOL random = FALSE;
		beh->GetLocalParameterValue(5,&random);

		if (dm) { // Decal marks
			if (cm) { 
				behcontext.Context->OutputToConsole("Decal Marks can't be continuous");
			} else {
				if (!ref || !ref->GetCurrentMesh()) {
					behcontext.Context->OutputToConsole("Decal Marks need a referential with a mesh");
				} else {
					CKBOOL wholePolygon = FALSE;
					beh->GetInputParameterValue(I_WHOLEFACE, &wholePolygon);

					VxVector dir(0.f,0.f,0.f);
					beh->GetInputParameterValue(I_DECAL_DIRECTION, &dir);
					
					marks->AddDecalMark(p, n, dir, ref,c,size,life,CKOBJID(mat),ftime,uvs,offset,random,wholePolygon);
				}
			}
		} else {
			if (cm) 
				marks->AddContinuousMark(p, n,ref,c,size,life,ftime,endmark,CKOBJID(mat),offset);
			else {
				VxVector dir(0.f,0.f,0.f);
				beh->GetInputParameterValue(I_DIRECTION, &dir);

				marks->AddSingleMark(p, n, dir, ref,c,size,life,CKOBJID(mat),ftime,uvs,offset,random);
			}
		}
	}


	return CKBR_ACTIVATENEXTFRAME;
}



/*******************************************************/
/******************** INIT CALLBACK ********************/
CKERROR MarkSystemCallback(const CKBehaviorContext& behcontext)
{
	CKBehavior* beh = behcontext.Behavior;

	switch(behcontext.CallbackMessage) {
	case CKM_BEHAVIORCREATE:
	case CKM_BEHAVIORLOAD:
		{
			MarkSystem* marks = new MarkSystem;
			beh->SetLocalParameterValue(0, &marks);
		}
	case CKM_BEHAVIORRESET:
		{
			MarkSystem* marks = *(MarkSystem**)beh->GetLocalParameterReadDataPtr(0);
			marks->Clear();
		}
	case CKM_BEHAVIORSETTINGSEDITED:
		{
			MarkSystem* marks = *(MarkSystem**)beh->GetLocalParameterReadDataPtr(0);
			
			int n = 200;
			beh->GetLocalParameterValue(1,&n);

			CKBOOL cm = FALSE;
			beh->GetLocalParameterValue(2,&cm);

			CKBOOL dm = FALSE;
			beh->GetLocalParameterValue(4,&dm);

			if(dm && cm) {
				behcontext.Context->OutputToConsole("Decal Marks are incompatible with Continuoud Marks : Decal disabled");	
				dm = FALSE;
				beh->SetLocalParameterValue(4,&dm);
			}

			marks->CheckSize(n, dm);

			if (cm) { // we want continuous marks
				if (beh->GetInputCount() == 3) { // there wasn't created yet
					beh->AddInput("End Mark");
					beh->AddOutput("Exit End Mark");
					
					if(beh->GetInputParameterCount() == 10) {
						beh->CreateInputParameter("Texture Scale",CKPGUID_FLOAT);
					}
					else {
						CKParameterIn* pin = beh->GetInputParameter(10);
						if(pin) {
							pin->SetName("Texture Scale");
							pin->SetGUID(CKPGUID_FLOAT);
						}
					}
				}
				// delete the optionnal extra parameters
				CKDestroyObject(beh->RemoveInputParameter(I_DECAL_DIRECTION));
			} else { // single marks

				CKParameterIn* pin = beh->GetInputParameter(I_WHOLEFACE);
				if(dm) {
					if(pin) {
						pin->SetName("Whole Faces");
						pin->SetGUID(CKPGUID_BOOL);
					} else {
						beh->CreateInputParameter("Whole Faces",CKPGUID_BOOL);
					}
					// Add the direction
					CKParameterIn* pin = beh->GetInputParameter(I_DECAL_DIRECTION);
					if(pin) {
						pin->SetName("Direction");
						pin->SetGUID(CKPGUID_VECTOR);
					} else {
						beh->CreateInputParameter("Direction",CKPGUID_VECTOR);
					}
				} else {
					// Now replace an existing ip with the direction or add one
					if(pin) {
						pin->SetName("Direction");
						pin->SetGUID(CKPGUID_VECTOR);
					} else {
						beh->CreateInputParameter("Direction",CKPGUID_VECTOR);
					}
					// delete the optionnal extra parameters
					CKDestroyObject(beh->RemoveInputParameter(I_DECAL_DIRECTION));

				}

				if (beh->GetInputCount() == 4) { // there is something to delete
					beh->DeleteInput(3);
					beh->DeleteOutput(3);
				}
			}

		}
		break;
	case CKM_BEHAVIORDELETE:
		{
			MarkSystem* marks = *(MarkSystem**)beh->GetLocalParameterReadDataPtr(0);
			delete marks;
		}
		break;


	}
	return CKBR_OK; 	
}



/*******************************************************/
/****************** RENDER FUNCTIONS *******************/
void 
MarkSystem::RenderMarkSystem(CKRenderContext *dev,void *arg)
{
	static float singleuvs[8] = {0.0f,0.0f,1.0f,0.0f,0.0f,1.0f,1.0f,1.0f};

	CKContext* ctx = dev->GetCKContext();
	CKBehavior* beh = (CKBehavior*)ctx->GetObject((CK_ID)arg);
	if (!beh) return;
	
	MarkSystem* marks = *(MarkSystem**)beh->GetLocalParameterReadDataPtr(0);
	if (!marks) return;

	// we update the marks
	marks->Update(ctx->GetTimeManager()->GetLastDeltaTime());

	CKBOOL cm = FALSE;
	beh->GetLocalParameterValue(2,&cm);

	// render the decals
	if (marks->m_DecalVerticesNumber) {

		///
		// Prepare the drawPrimitive
		VxDrawPrimitiveData* data = dev->GetDrawPrimitiveStructure(CKRST_DP_TR_CL_VCT, marks->m_DecalVerticesNumber*2);
		WORD* IndicesPtr = dev->GetDrawPrimitiveIndices(marks->m_DecalIndicesNumber*2);
		
		dev->SetWorldTransformationMatrix( VxMatrix::Identity() );


		// We render all the marks of each material
		
		XSHashTableMarksIt end		= marks->m_MaterialMarks.End();
		for (XSHashTableMarksIt begin	= marks->m_MaterialMarks.Begin(); begin != end; ++begin) {
			MaterialMark& mm = *begin;
			
			WORD* indices = IndicesPtr;
			///
			// Render STATES
			CKMaterial* mat = (CKMaterial*)ctx->GetObject(begin.GetKey());
			
			if (mat) mat->SetAsCurrent(dev,FALSE);
			//dev->SetState(VXRENDERSTATE_CULLMODE, VXCULL_NONE);
			dev->SetTextureStageState(CKRST_TSS_STAGEBLEND,0,1);
			
			XPtrStrided<VxUV>			uvs		= data->TexCoord;
			XPtrStrided<VxVector4> positions	= data->Positions;
			XPtrStrided<DWORD>		colors		= data->Colors;
			
			DecalMark* m = mm.m_DecalMarks;
			int	vertexcount = 0;
			int indicescount = 0;
			BOOL waslast = TRUE;
			
			VxStridedData src;
			src.Stride	= sizeof(DecalMark::Vertex);

			// the filling
			while (m) {
				// Positions
				CK3dEntity* ref = (CK3dEntity*)ctx->GetObject(m->m_Entity);
				if (ref != m->m_CheckEntity) { // The referential has been destroyed
					m->m_Lifespan	= -1.0f; // Mark as dead
					m				= m->m_Next; // next mark
					continue;
				}

				if (ref->IsAllOutsideFrustrum()) { // If the entity is not rendered, not render the mark neither
					m				= m->m_Next; // next mark
					continue;
				}
				
				src.Ptr			= m->m_Vertices;
				VxStridedData dst(positions);

				int vcount		= m->m_VerticesCount;

				Vx3DMultiplyMatrixVectorStrided(&dst, &src, ref->GetWorldMatrix(), vcount);
				positions += vcount;
				
				// Colors
				VxFillStructure(vcount, colors,sizeof(DWORD),&m->m_ColorPacked);
				colors	+= vcount;
				
				// Uvs
				VxCopyStructure(vcount, uvs, sizeof(VxUV), 
					VxStridedData(&m->m_Vertices[0].uvs, sizeof(DecalMark::Vertex)));
				uvs += vcount;

				// Indices
				memcpy(indices, m->m_Indices, m->m_IndicesCount*sizeof(WORD));
				for (int i=0; i < m->m_IndicesCount; ++i, ++indices) {
					*indices += vertexcount;
				}
				
				vertexcount += vcount;
				indicescount += m->m_IndicesCount;
				
				m = m->m_Next;
			}
			
			// the drawing itself
			if (vertexcount > 2) {
				VxMatrix projmat = dev->GetProjectionTransformationMatrix();
				float oldproj = projmat[3].z; 
				projmat[3].z = oldproj*1.001f; // to disable Z buffer fighting
				dev->SetProjectionTransformationMatrix( projmat );
				
				// XASSERT(vertexcount <= marks->m_DecalVerticesNumber);
				// XASSERT(indicescount <= marks->m_DecalIndicesNumber);

				data->VertexCount = vertexcount;
				dev->DrawPrimitive( VX_TRIANGLELIST, IndicesPtr, indicescount, data );
				
				projmat[3].z = oldproj; // restore projection matrix
				dev->SetProjectionTransformationMatrix( projmat );
			}
		}

		return;
	}



	///
	// Prepare the drawPrimitive
	VxDrawPrimitiveData* data = dev->GetDrawPrimitiveStructure(CKRST_DP_TR_CL_VCT,4*marks->m_MarksNumber);
	WORD* IndicesPtr = dev->GetDrawPrimitiveIndices(6*marks->m_MarksNumber);
	WORD* indices = IndicesPtr;

	dev->SetWorldTransformationMatrix( VxMatrix::Identity() );


	// We render all the marks of each material
	
	XSHashTableMarksIt end		= marks->m_MaterialMarks.End();
	for (XSHashTableMarksIt begin	= marks->m_MaterialMarks.Begin(); begin != end; ++begin) {
		MaterialMark& mm = *begin;
		
		///
		// Render STATES
		CKMaterial* mat = (CKMaterial*)ctx->GetObject(begin.GetKey());
		
		if (mat) mat->SetAsCurrent(dev,FALSE);
		dev->SetState(VXRENDERSTATE_CULLMODE, VXCULL_NONE);
		dev->SetTextureStageState(CKRST_TSS_STAGEBLEND,0,1);
		
		XPtrStrided<VxUV>			uvs  = data->TexCoord;
		XPtrStrided<VxVector4> positions = data->Positions;
		XPtrStrided<DWORD>		 colors  = data->Colors;
		
		Mark* m = mm.m_Marks;
		int	vertexcount = 0;
		int indicescount = 0;
		BOOL waslast = TRUE;
		
		float factor = 0.2f;
		if (cm) {
		beh->GetInputParameterValue(I_FACTOR,&factor);
		}
		// TODO read from parameter
		
		VxStridedData src;
		src.Stride	= sizeof(VxVector);

		// the filling
		while (m) {
			if (m->GetStyle() == MARKSINGLE) {
				// Positions
				if (m->m_Entity) { // Local
					CK3dEntity* ref = (CK3dEntity*)ctx->GetObject(m->m_Entity);
					if (ref != m->m_CheckEntity) { // The referential has been destroyed
						m->m_Lifespan	= -1.0f; // Mark as dead
						m				= m->m_Next; // next mark
						continue;
					}

					if (ref->IsAllOutsideFrustrum()) { // If the entity is not rendered, not render the mark neither
						m				= m->m_Next; // next mark
						continue;
					}
					
					src.Ptr		= m->m_Positions;
					VxStridedData dst(positions);

					Vx3DMultiplyMatrixVectorStrided(&dst,&src,ref->GetWorldMatrix(),4);
					positions += 4;
				} else { // World position
					VxCopyStructure(4,positions.Ptr,positions.Stride,sizeof(VxVector),&m->m_Positions[0],sizeof(VxVector));
					positions += 4;
				}
				
				// Colors
				VxFillStructure(4,colors,sizeof(DWORD),&m->m_ColorPacked);
				//colors[0] = 0xff00ffff; //this line should have been used for a test some day
				colors	+= 4;
				
				// Uvs
				if (m->m_Mode & STANDARDUVS) {
					VxCopyStructure(4,uvs.Ptr,uvs.Stride,sizeof(VxUV),singleuvs,sizeof(VxUV));
					uvs += 4;
				} else {
					uvs->u = m->m_UVs.left;
					uvs->v = m->m_UVs.top;
					++uvs;
					uvs->u = m->m_UVs.right;
					uvs->v = m->m_UVs.top;
					++uvs;
					uvs->u = m->m_UVs.left;
					uvs->v = m->m_UVs.bottom;
					++uvs;
					uvs->u = m->m_UVs.right;
					uvs->v = m->m_UVs.bottom;
					++uvs;
				}

				// Indices
				indices[indicescount++] = vertexcount;
				indices[indicescount++] = vertexcount+1;
				indices[indicescount++] = vertexcount+2;
				indices[indicescount++] = vertexcount+1;
				indices[indicescount++] = vertexcount+3;
				indices[indicescount++] = vertexcount+2;
				
				vertexcount += 4;
			} else {
				// Positions
				VxCopyStructure(2,positions.Ptr,positions.Stride,sizeof(VxVector),&m->m_Positions[0],sizeof(VxVector));
				positions += 2;
				
				// Colors
				DWORD col = RGBAFTOCOLOR(&m->m_Color);
				VxFillStructure(2,colors,sizeof(DWORD),&col);
				colors	+= 2;
				
				// Uvs
				// Vertex 0
				uvs->u = 0.0f;
				uvs->v = factor*m->m_UVs.left;
				++uvs;
				// Vertex 1
				uvs->u = 1.0f;
				uvs->v = factor*m->m_UVs.right;
				++uvs;
				
				// indices
				if (m->GetStyle() != MARKBANDSTART) {
					indices[indicescount++] = vertexcount;
					indices[indicescount++] = vertexcount+2;
					indices[indicescount++] = vertexcount+1;
					indices[indicescount++] = vertexcount+2;
					indices[indicescount++] = vertexcount+3;
					indices[indicescount++] = vertexcount+1;
				} else {
					int a = 5;
				}
				
				vertexcount += 2;
			}
			
			m = m->m_Next;
		}
		
		// the drawing itself
		if (vertexcount > 2) {
			VxMatrix projmat = dev->GetProjectionTransformationMatrix();
			float oldproj = projmat[3].z; 
			projmat[3].z = oldproj*1.001f; // to disable Z buffer fighting
			dev->SetProjectionTransformationMatrix( projmat );
			
			data->VertexCount = vertexcount;
			dev->DrawPrimitive( VX_TRIANGLELIST, IndicesPtr, indicescount, data );
			
			projmat[3].z = oldproj; // restore projection matrix
			dev->SetProjectionTransformationMatrix( projmat );
		}
	}
}
