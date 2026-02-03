// MeshAdjacency.h: interface for the MeshAdjacency class.
//
//////////////////////////////////////////////////////////////////////

#ifndef MESHADJACENCY_H
#define MESHADJACENCY_H

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Mesh Adjacency Computation class
// usefull to create edges informations
// of faces connectivity
// Based on source code by Pierre Terdiman
// (C) 2002 Virtools
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// MACROS
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#define		MAKE_ADJ_TRI(x)			(x&0x3fffffff)
#define		GET_EDGE_NB(x)			(x>>30)
#define		IS_BOUNDARY(x)			(x==0xffffffff)

class MeshAdjacency  
{
public:
	// Structures containing edges and faces informations

	class Edge
	{
	public:
		CKDWORD vertices[2];
		CKDWORD	faces[2];
	};

	class Face
	{
	public:
		CKBYTE	FindEdge(CKDWORD iV0, CKDWORD iV1) const;
		CKDWORD	OppositeVertex(CKDWORD iV0, CKDWORD iV1) const;
		
		CKDWORD vertices[3];
		CKDWORD faces[3];
	};

	// Ctor
	MeshAdjacency();
	
	// Dtor
	~MeshAdjacency();

	// Creation function
	void	Init(CKWORD* iIndices, int iCount);
	void	Init(CKDWORD* iIndices, int iCount);

	// THE Compute Function
	bool	Compute(bool iEdges, bool iFaces);

	///
	// accessors

	const XArray<Edge>&	GetEdges() 
	{
		return m_Edges;
	}

	const XArray<Face>& GetFaces() 
	{
		return m_Faces;
	}

	private:

	// member functions	
	void					AddTriangle(int iIndex, CKDWORD iV0, CKDWORD iV1, CKDWORD iV2);
	void					AddEdge(CKDWORD iV0, CKDWORD iV1, CKDWORD iFace, CKDWORD iEdgeIndex);
	bool					UpdateLink(CKDWORD iFace1, CKDWORD iFace2, CKDWORD iV0, CKDWORD iV1);
	CKBYTE					FindEdge(Face* iFace, CKDWORD iV0, CKDWORD iV1);
	
	// members

	// Edges
	XArray<Edge>			m_Edges;

	// Faces
	XArray<Face>			m_Faces;

};

#endif // MESHADJACENCY_H
