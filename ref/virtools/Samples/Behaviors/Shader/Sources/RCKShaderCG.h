/*************************************************************************/
/*	File : RCKShaderCG.h												 */
/*	Author : Guillaume Caurant											 */	
/*																		 */	
/*	Virtools SDK 														 */	 
/*	Copyright (c) Virtools 2005, All Rights Reserved.					 */	
/*************************************************************************/
#ifndef RCKSHADERCG_H
// {secret}
#define RCKSHADERCG_H "$Id:$"

#include "CKShader.h"

#if (defined(macintosh) && defined (VIRTOOLS_PLAYER)) 
	#define CG_EXPLICIT
	#define CGGL_EXPLICIT
	#include <Cg/cg.h>
	#include <Cg/cgGL.h>
	#include "CgFunctions.h"
#else
	#include <Cg/cg.h>
	#include <Cg/cgGL.h>
#endif

const unsigned int NUMBER_OF_CG_DOMAIN = 3; // number of CG domains we handle


class	ShaderManagerCG;

namespace ShaderDescriptorCG
{
	class ShaderCG;
}

// Interface to set a constant into a specific shader profile
// It holds the current set of local constants for a program, and allows to flush them at the end of the setup
// Each constant if a 4f vector
//
class ShaderConstantStore
{
public:
	ShaderConstantStore();
	virtual ~ShaderConstantStore() {} // not really useful right now, but does no harm
	// Set indexed constant
	void SetConstant(int index, const float value[4]);	
	//
	void Flush(CKRasterizerContext *rc);	
	// Set the max number of constants in the store (for indexed constants)
	// Do not call for named constant (when 'UsesNamedConstant' returns true), else an assert is fired
	void EnsureSize(int cstCount);
	// Register a named constant, returning its index (it is assumed we do not use both named and indexed constant at 
	// the same time). Multiple add will return consecutive indices
	int AddNamedConstant(const char *name);
	// Get the constant array size
	int GetSize() const { return m_ConstantArray.Size(); }
	// Set the program id for this constant store. Depending on the profile, the program string
	// may be needed to get the value of fixed constant declare inside the program (e.g with NV_vertex_program extensions)
	virtual void SetProgram(CGprogram program, const char *programString);
	virtual CGprofile GetProfile() const = 0;
	virtual CGdomain GetDomain() const = 0;
	CGprogram GetCGProgram() const { return m_CGProgram; }
	GLuint GetGLProgramID() const { return m_GLProgramID; }
	virtual bool AreParametersLocal() const { return true; }
	// Bind program into gl for the corresponding profile
	virtual void BindProgramIntoGL(CKRasterizerContext *rc) = 0;
	// Test wether this profile works with named constant (in which case 'AddNamedConstant' should be used
	// at init to alloc them -> a call to 'EnsureSize' would cause an assert
	virtual bool UsesNamedConstant() const { return false; }
	
protected:
	class CShaderConstantState
	{
	public:
		int     m_Index;
		float   m_Value[4];
		XString m_Name;   // name if constant is identified by its name instead of index (for fp30 & fp40)		                 
		bool    m_Modified; // true if this constant has been added to the list of constants to update
		CShaderConstantState() : m_Name(NULL), m_Modified(false), m_Index(-1) { m_Value[0] = m_Value[1] = m_Value[2] = m_Value[3] = 0.f; }
	};
	XClassArray<CShaderConstantState> m_ConstantArray;
	XArray<int> m_ModifiedConstant; // 
	CGprogram m_CGProgram;
	GLuint m_GLProgramID;
	virtual void SetConstantInternal(CKRasterizerContext *rc, CShaderConstantState &cstState) = 0;
};

//-----------------------------------------------------------------------------------
// Set a constant into arbvp1 profile
class ShaderConstantStoreARBVP1 : public ShaderConstantStore
{
protected:
	virtual void SetConstantInternal(CKRasterizerContext *rc, CShaderConstantState &cstState);	
	virtual void BindProgramIntoGL(CKRasterizerContext *rc);
	virtual CGprofile GetProfile() const { return CG_PROFILE_ARBVP1; }
	virtual CGdomain GetDomain() const { return CG_VERTEX_DOMAIN; }	
};

//-----------------------------------------------------------------------------------
// Set a constant into arbfp1 profile
class ShaderConstantStoreARBFP1 : public ShaderConstantStore
{
protected:
	virtual void SetConstantInternal(CKRasterizerContext *rc, CShaderConstantState &cstState);	
	virtual void BindProgramIntoGL(CKRasterizerContext *rc);
	virtual CGprofile GetProfile() const { return CG_PROFILE_ARBFP1; }
	virtual CGdomain GetDomain() const { return CG_FRAGMENT_DOMAIN; }	
};


//-----------------------------------------------------------------------------------
class ShaderConstantStoreNVVertex : public ShaderConstantStore
{
protected:
	virtual void SetConstantInternal(CKRasterizerContext *rc, CShaderConstantState &cstState);	
	virtual void BindProgramIntoGL(CKRasterizerContext *rc);	
	// no constant parameters for NV_vertex_program extensions
	virtual bool AreParametersLocal() const { return false; }
	virtual void SetProgram(CGprogram program, const char *programString);
};

//-----------------------------------------------------------------------------------
// Set a constant into VP20 profile (based on NV_vertex_program1 & 1_1 -> GeForce 3 & 4)
class ShaderConstantStoreVP20 : public ShaderConstantStoreNVVertex
{
protected:
	virtual CGprofile GetProfile() const { return CG_PROFILE_VP20; }
	virtual CGdomain GetDomain() const { return CG_VERTEX_DOMAIN; }	
};

//-----------------------------------------------------------------------------------
// Set a constant into VP30 profile (based on NV_vertex_program2 -> GeForceFX)
class ShaderConstantStoreVP30 : public ShaderConstantStoreNVVertex
{
protected:
	virtual CGprofile GetProfile() const { return CG_PROFILE_VP30; }
	virtual CGdomain GetDomain() const { return CG_VERTEX_DOMAIN; }	
};

//-----------------------------------------------------------------------------------
// Set a constant into FP30 (based on NV_fragment_program -> GeForceFX)
class ShaderConstantStoreFP30 : public ShaderConstantStore
{
protected:	
	virtual CGprofile GetProfile() const { return CG_PROFILE_FP30; }
	virtual CGdomain GetDomain() const { return CG_FRAGMENT_DOMAIN; }	
	virtual void SetConstantInternal(CKRasterizerContext *rc, CShaderConstantState &cstState);	
	virtual void BindProgramIntoGL(CKRasterizerContext *rc);	
	virtual bool UsesNamedConstant() const { return true; }
};

//-----------------------------------------------------------------------------------
// Set a constant into VP40 profile (based on NV_fragment_program2)
// Special for VP40 (GeForce 6 and more) : program parameters are local unlike the 2 previous model (VP30 for GeForce FX 
// and VP for GeForce 3 & 4)
class ShaderConstantStoreVP40 : public ShaderConstantStore
{
protected:	
	virtual CGprofile GetProfile() const { return CG_PROFILE_VP40; }
	virtual CGdomain GetDomain() const { return CG_VERTEX_DOMAIN; }	
	virtual void SetConstantInternal(CKRasterizerContext *rc, CShaderConstantState &cstState);	
	virtual void BindProgramIntoGL(CKRasterizerContext *rc);	
};

//-----------------------------------------------------------------------------------
// Set a constant into FP40 (based on NV_vertex_program3)
class ShaderConstantStoreFP40 : public ShaderConstantStore
{
protected:	
	virtual CGprofile GetProfile() const { return CG_PROFILE_FP40; }
	virtual CGdomain GetDomain() const { return CG_FRAGMENT_DOMAIN; }	
	virtual void SetConstantInternal(CKRasterizerContext *rc, CShaderConstantState &cstState);	
	virtual void BindProgramIntoGL(CKRasterizerContext *rc);	
};


// Base class for cached render state
// Stored in each pass/each technique for each shader, so that calls to cgSetPassState may be bypassed
class CachedRenderStateBase
{
public:
	CachedRenderStateBase() : StateAssignment(NULL), ArrayIndex(-1), NeedReeval(false), m_ShaderConstantStore(NULL) {}

	CGstateassignment	StateAssignment; // state assignement for evaluation if value is not static
	int					ArrayIndex;
	bool				NeedReeval;	// Indicate that this state has been modified after one one the parameter it
									// depends on has been modified. A call to the cg runtime is necessary to recompute its value	
	ShaderManagerCG		*ShaderManager;	
	ShaderConstantStore *m_ShaderConstantStore; // Special for programs 
	virtual void Apply(CKRasterizerContext *rc, bool doReset) = 0;	
	virtual ~CachedRenderStateBase() {}
};

// Cached value  of a render, specialized for a given type
template <class T>
class CachedRenderState : public CachedRenderStateBase
{
public:
	typedef T Type;
	typedef void (* StateCallback)(CKRasterizerContext *rc, CachedRenderState &cachedState, const T *value, bool reset);
	StateCallback		Callback;	
	T                   StaticValue[4]; // Store up to 4 components (should handle all cases)
	T                   DefaultValue[4]; // Value to reset the state				
};



class CachedRenderStateBool : public CachedRenderState<CGbool>
{
public:
	virtual void Apply(CKRasterizerContext *rc, bool doReset);	
};

class CachedRenderStateInt : public CachedRenderState<int>
{
public:
	virtual void Apply(CKRasterizerContext *rc, bool doReset);	
};

class CachedRenderStateFloat : public CachedRenderState<float>
{
public:
	virtual void Apply(CKRasterizerContext *rc, bool doReset);
};

class CachedRenderStateProgram : public CachedRenderState<CGprogram>
{
public:	
	virtual void Apply(CKRasterizerContext *rc, bool doReset);	
};



// Description of a cachable render state
template <class T>
class RenderStateDesc
{
public:
	const char					  *m_StateName;
	typename CachedRenderState<T>::StateCallback m_Callback; 
	T                             m_DefaultValue[4]; // Store up to 4 values (should handle all cases)
	RenderStateDesc(const char *stateName, typename CachedRenderState<T>::StateCallback cb, T v0 = (T) 0, T v1 = (T) 0, T v2 = (T) 0, T v3 = (T) 0)
	{
		m_StateName = stateName;
		m_Callback = cb;
		m_DefaultValue[0] = v0;
		m_DefaultValue[1] = v1;
		m_DefaultValue[2] = v2;
		m_DefaultValue[3] = v3;
	}
};

typedef RenderStateDesc<CGbool>   RenderStateDescBool;
typedef RenderStateDesc<int>      RenderStateDescInt;
typedef RenderStateDesc<float>    RenderStateDescFloat;
typedef RenderStateDesc<CGprogram>  RenderStateDescProgram;

class	RCKShaderCG : public CKShader
{
	//-----------------------------------------------------------------------//
	// Shader Technique/Pass feature
	//-----------------------------------------------------------------------//
public:
	virtual int		Begin( CKRenderContext* rc );
	virtual void	End( CKRenderContext* rc );
	virtual void	BeginPass( CKDWORD Num, CKRenderContext* rc );
	virtual void	EndPass(CKRenderContext* rc );
	virtual void	CommitChanges(CKRenderContext* rc );

	virtual void	SetTechnique( const XString &iTechName );
	virtual void	SetTechnique( int iTechIndex );
	/**
	* Differs from the ID3DXShader::FindNextValidTechnique, because, if the
	* first technique is ok, it uses it. ID3DXFX starts after the specified
	* technique.
	* It also skips reserved techniques.
	* It returns false if no valid technique is found.
	*/
	virtual bool	FindNextValidTechnique( int& ioTechIndex, XString* oTechName=NULL ) const;

	RCKShaderCG(ShaderManagerCG *man);
	virtual ~RCKShaderCG();
	virtual CKBOOL	IsSupported() const;
	
	//-----------------------------------------------------------------------//
	// Shader Text/Name
	//-----------------------------------------------------------------------//

	//--- Shader Text Accessors
	virtual void			SetText(const XString& Text);
	virtual void			SetText(const XString& Text, CK_SHADER_MANAGER_TYPE type);
	virtual void			SetHideFlag(CKBOOL hide);
	virtual CKBOOL			GetHideFlag(){return m_Hide;	}	
	virtual CKProtectable*	GetProtectable() {return this;	}
	virtual void			UnLock(const char* pass);
	virtual const XString&	GetText() const{ return m_ShaderText; 	}
	virtual const XString&	GetText(CK_SHADER_MANAGER_TYPE type){return m_ShaderText; 	}
	virtual const XString&	GetTextInternal() const;
	virtual const XString&	GetTextInternal(CK_SHADER_MANAGER_TYPE type);

	virtual CKBOOL GetSaveFlag() const { XASSERT(0); return TRUE; }
	virtual void SetSaveFlag(CKBOOL saveFlag) { XASSERT(0); }	
	virtual CKBOOL GetListInEditorFlag() const { XASSERT(0); return TRUE; }
	virtual void SetListInEditorFlag(CKBOOL listInEditor) { XASSERT(0); }

	//--- Shader Name Accessors
#if defined(MULTIPLESHADERMANAGER)
	friend class	RCKShaderWrapper;
	friend class	ShaderManagerWrapper;

	// Do nothing, the RCKShaderWrapper do it for you.
	virtual void SetName(const XString& Name){}
	// Use a references on the ShaderName present is the RCKShaderWrapper
	virtual	const XString&	GetName() const
	{
		static const XString	defaultShaderName("");
		if (m_ShaderName)
			return *m_ShaderName;
		else
			return defaultShaderName;
	}
#else
	virtual void SetName(const XString& Name){
		m_ShaderName = Name;
	}
	virtual	const XString&	GetName() const{
		return m_ShaderName;
	}
#endif

	//--- F2 Marks
#ifndef VIRTOOLS_RUNTIME_VERSION
	XArray<int>	m_F2Marks; //index is line index
	virtual XArray<int>*	GetF2Marks() { return &m_F2Marks; }
#else
	virtual XArray<int>*	GetF2Marks() { return NULL; }
#endif

	//--- Special function used with the Shader Wrapper
	virtual CK_SHADER_MANAGER_TYPE GetCurrentShaderType() const { return CKSM_CGFX; }

	int GetCurrentPassIndex() const { return m_CurrentPassIndex; }	

	// Clear current state cache for all render context.
	void ClearStateCache();
	// recreate the state cache
	void RecordStates();
	
protected:

	XString		m_ShaderText;
#if defined(MULTIPLESHADERMANAGER)
	XString*	m_ShaderName;
#else
	XString		m_ShaderName;
#endif

	//--- As many elements as there's Render Contexts
	XArray<CGeffect>						m_Effect;
	XClassArray<ShaderDescriptorCG::ShaderCG *>	m_ShaderDescriptor;

	XArray<CGtechnique>						m_CurrentTechnique;
	XArray<int>								m_CurrentTechniqueIndex;
	typedef XArray<CGpass> passArray;
	XClassArray<passArray>					m_CurrentActivePass;
	int										m_CurrentPassIndex;
	int										m_CurrentPassCount;

	int					m_CompID;
public:
	ShaderManagerCG*	m_ShaderManager;
	friend class		ShaderManagerCG;	
public:

	// State cache for a pass, in a technique, in an effect, in a render context
	class PassStateCache
	{	
	public:				
		XArray<CachedRenderStateBase *>       m_RenderStateCacheArray;		
		CachedRenderStateBase				  *m_LightPositionRenderState;		// special : this one require the world matrix to have been set, which is done prior to ExecuteMeanings-> setup in commitChanges
		CachedRenderStateBase				  *m_LightSpotDirectionRenderState; // idem

		//
		bool							 m_CallCGSetPassState; // Some states are unknown -> need to call
		                                                       // cgSetPassState as a fallback

		CKDWORD							 m_TextureStageBits; // Texture stage bits used for that pass


		// On/off flag for each program domain
		int							 m_ProgramEnabled[NUMBER_OF_CG_DOMAIN];		
		
		// Constant store for each domain
		ShaderConstantStore*		 m_ConstantStore[NUMBER_OF_CG_DOMAIN];
	
		
		PassStateCache()
		{
			m_CallCGSetPassState = false;
			m_TextureStageBits = 0;			
			memset(m_ConstantStore, 0, sizeof(m_ConstantStore));
			memset(m_ProgramEnabled, 0, sizeof(m_ProgramEnabled));
		}

		// Reset this pass state to
		void ClearRenderStateCache()
		{
			for (int k = 0; k < m_RenderStateCacheArray.Size(); ++k) 
			{
				delete m_RenderStateCacheArray[k];
			}
			m_RenderStateCacheArray.Clear();			
		}	

		void RemoveConstantStores();
	
		~PassStateCache()
		{
			ClearRenderStateCache();
			RemoveConstantStores();
		}
	};
	
	class TechniqueStateCache
	{
	public:
		XClassArray<PassStateCache *> m_Passes;
		~TechniqueStateCache()
		{
			for (int passIndex = 0; passIndex < m_Passes.Size(); ++passIndex)
			{
				delete m_Passes[passIndex];
				m_Passes.Clear();
			}
		}
		// Remove all constant stores in sub passes
		void RemoveConstantStores();
	};

	class EffectStateCache
	{	
	public:
		XClassArray<TechniqueStateCache *> m_TechniquesStateCache;
		bool							 m_StateCacheRecorded;
		EffectStateCache() : m_StateCacheRecorded(false) {}
		void Clear()
		{
			for (int techIndex = 0; techIndex < m_TechniquesStateCache.Size(); ++techIndex)
			{
				delete m_TechniquesStateCache[techIndex];
			}
			m_TechniquesStateCache.Clear();
			m_StateCacheRecorded = false;
		}
		~EffectStateCache()
		{
			Clear();
		}
	};


	XArray<EffectStateCache *> m_EffectStateCachePerContext;

	


	//-----------------------------------------------------------------------//
	// Shader parameters feature
	// The AppData of the CKParameter is set to the handle of the parameter.
	//-----------------------------------------------------------------------//
public:
	virtual void	SetParameters(const XArray<CKParameterLocal*>& params);
	virtual bool	LinkTechnique( int& CompID, const XString& tech, BOOL fnvt, int& oTechIndex );
	virtual bool	LinkParameters( int& CompID, XArray<CKParameterLocal*>& params, CKBOOL cleanup);

	virtual int		GetAutoParameterCount( CKRenderContext* rc );
	virtual void	GetAutoParameterInfo( int paramIndex, ParamInfo& paramInfo, CKRenderContext* rc );
	virtual int		GetExposedParameterCount( CKRenderContext* rc );
	virtual void	GetExposedParameterInfo( int paramIndex, ParamInfo& paramInfo, CKRenderContext* rc );

	virtual void ExecuteMeanings( CK3dEntity* iEnt, CKMaterial* iMat, CKMaterialShader* iMatShader, CKRenderContext* iRC );
	virtual void ExecutePerPassMeanings( CK3dEntity* iEnt, CKMaterial* iMat, CKMaterialShader* iMatShader, CKRenderContext* rc );

protected:
	void	_AddRenderContextSlot();
	void	_RemoveRenderContextSlot( int iRCIndex );

	//-----------------------------------------------------------------------//
	// Compilation feature.
	//-----------------------------------------------------------------------//
public:
	void			Compile(CKContext* Context);
	void			Clean();

	//-----------------------------------------------------------------------//
	// Technique and passes
	//-----------------------------------------------------------------------//
public:
	virtual int		GetTechniquesCount() const;
	virtual void	GetTechniqueInfo( int iTechIndex, TechniqueInfo& oTechInfo ) const;
	virtual bool	GetTechIndexByName( const XString& iTechName, int& oPos ) const;

	virtual int		GetTechniqueEnumValue( const XString& iTechName ) const;
	virtual void	GetTechniqueEnumString( int num, XString& oName ) const;

	virtual int		GetPassCount( int iTechIndex ) const;
	virtual void	GetPassInfo( int iTechIndex, int iPassIndex, PassInfo& oPassInfo ) const;
	virtual bool	GetPassIndexByName( int iTechIndex, const char* iPassName, int& oPos ) const;

protected:
	void	_GenerateProceduralTexture( const /*D3DXPARAMETER_DESC&*/void* pdesc, int rcIndex, /*D3DXHANDLE*/void* h, BOOL& doNotExpose );

protected:
	int		m_CurrTechniqueIndex;	
//#if DIRECT3D_VERSION<0x0900
//	ID3DXTechnique* m_CurrentTechnique; 	
//#endif


	//-----------------------------------------------------------------------//
	// Registering
	//-----------------------------------------------------------------------//
public:
	static CKSTRING	 GetClassName();												// {secret}

private:
	void	RecordEffectStates(CGeffect effect, ShaderDescriptorCG::ShaderCG *shaderCG, EffectStateCache &effectStateCache);
	void	ReplayStates(int rcIndex, CKRasterizerContext *rc, PassStateCache &passStateCache, bool doReset);

	// Mark meanings / parameter that have sampler state assignement connected to them. For those params, we
	// need to call the appropriate cgSetParameter function for CG to be able to recompute the associated 
	// sampler state (instead of simply setting the constant directly)
	void	MarkSamplerStateConnectedParameters(CGeffect effect, ShaderDescriptorCG::ShaderCG *shaderCG);	
};



#endif	//	RCKSHADERCG_H

