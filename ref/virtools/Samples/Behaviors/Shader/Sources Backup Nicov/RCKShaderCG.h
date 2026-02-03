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




class	ShaderManagerCG;

namespace ShaderDescriptorCG
{
	class ShaderCG;
}

// Base class for cached render state
class CachedRenderStateBase
{
public:
	CGstateassignment	StateAssignment; // state assignement for evaluation if value is not static
	int					ArrayIndex;
	bool				NeedReeval;	// Indicate that this state has been modified after one one the parameter it
									// depends on has been modified. A call to the cg runtime is necessary to recompute its value
	ShaderManagerCG		*ShaderManager;	
	virtual void Apply(CKRasterizerContext *rc, bool doReset) = 0;	
	virtual ~CachedRenderStateBase() {}
};

// Cached value  of a state, based on its type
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



// description of a cachable state

template <class T>
class StateDesc
{
public:
	const char					  *m_StateName;
	typename CachedRenderState<T>::StateCallback m_Callback; 
	T                             m_DefaultValue[4]; // Store up to 4 values (should handle all cases)
	StateDesc(const char *stateName, typename CachedRenderState<T>::StateCallback cb, T v0 = (T) 0, T v1 = (T) 0, T v2 = (T) 0, T v3 = (T) 0)
	{
		m_StateName = stateName;
		m_Callback = cb;
		m_DefaultValue[0] = v0;
		m_DefaultValue[1] = v1;
		m_DefaultValue[2] = v2;
		m_DefaultValue[3] = v3;
	}
};

typedef StateDesc<CGbool>   StateDescBool;
typedef StateDesc<int>      StateDescInt;
typedef StateDesc<float>    StateDescFloat;
typedef StateDesc<CGprogram>  StateDescProgram;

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
	virtual void SetText(const XString& Text){ 
		m_ShaderText = Text; 
	}
	virtual void SetText(const XString& Text, CK_SHADER_MANAGER_TYPE type){ 
		m_ShaderText = Text; 
	}

	virtual const XString& GetText() const{ 
		return m_ShaderText; 
	}
	virtual const XString& GetText(CK_SHADER_MANAGER_TYPE type){ 
		return m_ShaderText; 
	}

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
protected:
	class PassStateCache
	{	
	public:				
		XArray<CachedRenderStateBase *>       m_RenderStateCacheArray;		
		CachedRenderStateBase				  *m_LightPositionRenderState;		// special : this one require the world matrix to have been set, which is done prior to ExecuteMeanings-> setup in commitChanges
		CachedRenderStateBase				  *m_LightSpotDirectionRenderState; // idem

		//
		bool							 m_CallCGSetPassState; // Some states are unknown. 		
		CKDWORD							 m_TextureStageBits; // texture stages used for that pass
		// for each domain, tell is a program is bound
		bool							 ProgramEnabled[CG_NUMBER_OF_DOMAINS];
		void Clear()
		{
			for (int k = 0; k < m_RenderStateCacheArray.Size(); ++k) 
			{
				delete m_RenderStateCacheArray[k];
			}
			m_RenderStateCacheArray.Clear();			
		}		
	};
	
	typedef XClassArray<PassStateCache> TechniqueStateCache;

	class EffectStateCache
	{	
	public:
		XClassArray<TechniqueStateCache> m_TechniquesStateCache;
		bool							 m_StateCacheRecorded;
		EffectStateCache() : m_StateCacheRecorded(false) {}
	};


	XClassArray<EffectStateCache> m_EffectStateCachePerContext;

	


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

	virtual void ExecuteMeanings( CK3dEntity* iEnt, CKMaterial* iMat, CKRenderContext* iRC );
	virtual void ExecutePerPassMeanings( CK3dEntity* iEnt, CKMaterial* iMat, CKRenderContext* rc );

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
};



#endif	//	RCKSHADERCG_H

