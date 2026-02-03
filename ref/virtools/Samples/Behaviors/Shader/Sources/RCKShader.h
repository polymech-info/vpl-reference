/*************************************************************************/
/*	File : RCKShader.h													 */
/*	Author : Francisco Cabrita											 */	
/*																		 */	
/*	Virtools SDK 														 */	 
/*	Copyright (c) Virtools 2003, All Rights Reserved.					 */	
/*************************************************************************/
#ifndef RCKSHADER_H
// {secret}
#define RCKSHADER_H "$Id:$"

#include "CKShader.h"
#include "CKHideContentManager.h"

#if defined(_XBOX) && (_XBOX_VER<200)
	#include <d3d8.h>	
	#include <d3dx8.h>	
	#define D3DXHANDLE DWORD
#else
	#include <d3d9.h>
	#include <d3dx9effect.h>
#endif
	
#include "ShaderDescriptor.h"

class	ShaderManager;

class	RCKShader : public CKShader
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

	RCKShader(ShaderManager *man);
	virtual ~RCKShader();
	virtual CKBOOL	IsSupported() const;

	//-----------------------------------------------------------------------//
	// Shader Text/Name
	//-----------------------------------------------------------------------//

	//--- Shader Text Accessors
	virtual void SetText(const XString& Text);
	virtual void SetText(const XString& Text, CK_SHADER_MANAGER_TYPE type);

	virtual void SetHideFlag(CKBOOL hide);
	virtual CKBOOL GetHideFlag() {	return m_Hide;	}
	virtual CKProtectable* GetProtectable()	{	return this;	}
	virtual void UnLock(const char* pass);
	virtual const XString& GetText() const{ return m_ShaderText;	}
	virtual const XString& GetText(CK_SHADER_MANAGER_TYPE type){ return m_ShaderText;	}
	virtual const XString& GetTextInternal() const;
	virtual const XString& GetTextInternal(CK_SHADER_MANAGER_TYPE type);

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
	virtual CK_SHADER_MANAGER_TYPE GetCurrentShaderType() const { return CKSM_HLSL; }


protected:
	XString		m_ShaderText;
#if defined(MULTIPLESHADERMANAGER)
	XString*	m_ShaderName;
#else
	XString		m_ShaderName;
#endif

	//--- As many elements as there's Render Contexts
	XArray<ID3DXEffect*>					m_DXEffect;
	XClassArray<ShaderDescriptor::Shader*>	m_ShaderDescriptor;

	int				m_CompID;
	ShaderManager*	m_ShaderManager;
	friend class	ShaderManager;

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
	void	_GenerateProceduralTexture( const D3DXPARAMETER_DESC& pdesc, int rcIndex, D3DXHANDLE h, BOOL& doNotExpose );

protected:
	int		m_CurrTechniqueIndex;
#if DIRECT3D_VERSION<0x0900
	ID3DXTechnique* m_CurrentTechnique; 	
#endif

	//-----------------------------------------------------------------------//
	// Registering
	//-----------------------------------------------------------------------//
public:
	static CKSTRING	 GetClassName();												// {secret}
};

#endif	//	RCKSHADER_H