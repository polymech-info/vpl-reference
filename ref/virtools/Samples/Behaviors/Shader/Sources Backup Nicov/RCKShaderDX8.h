/*************************************************************************/
/*	File : RCKShader.h													 */
/*	Author : Laurent Mascherpa											 */	
/*																		 */	
/*	Virtools SDK 														 */	 
/*	Copyright (c) Virtools 2003, All Rights Reserved.					 */	
/*************************************************************************/
#ifndef RCKSHADER_H
// {secret}
#define RCKSHADER_H "$Id:$"

#include "CKShader.h"
#include <d3dx8effect.h>

#define SAFELASTRELEASE(x) { int refCount= 0; if (x)  refCount= x->Release(); x = NULL;  XASSERT(refCount == 0); } 

#ifndef D3DXHANDLE
	#ifdef _XBOX
		typedef DWORD D3DXHANDLE;
	#else
		typedef LPCSTR D3DXHANDLE;
	#endif
	typedef D3DXHANDLE *LPD3DXHANDLE;
#endif

class	ShaderManagerDX8;

class	RCKShaderDX8 : public CKShader
{
	friend class ShaderManagerDX8;
	//-----------------------------------------------------------------------//
	// Shader pass feature
	//-----------------------------------------------------------------------//
public:
	virtual int		Begin(CKRenderContext* rc);
	virtual void	End(CKRenderContext* rc);
	virtual void	BeginPass(CKDWORD Num,CKRenderContext* rc);
	virtual void	EndPass(CKRenderContext* rc);
	virtual void	CommitChanges(CKRenderContext* rc);
	virtual CKDWORD	NumPass() const { return 0; }
	virtual bool	IsTechniqueOf(const XString &str) const;
	virtual void	SetTechnique(const XString &str);
	virtual void	SetTechnique(const CKShader::Technique *tech);
	/**
	* Differs from the ID3DXShader::FindNextValidTechnique, because, if the
	* first technique is ok, it uses it. ID3DXFX starts after the specified
	* technique.
	* It also skips reserved techniques.
	* It returns false if no valid technique is found.
	*/
	virtual bool	FindNextValidTechnique(XString& tech) const;

	RCKShaderDX8(ShaderManagerDX8 *man);
	virtual ~RCKShaderDX8();
	virtual CKBOOL	IsSupported() const;

protected:
	XArray<ID3DXEffect*>	m_DXEffect;
#ifdef _XBOX
	//XArray<ID3DXTechnique*>	m_DXTechnique;
#endif
	void _UpdateInternalTechnique();
	int				m_CompID;

	//-----------------------------------------------------------------------//
	// Shader parameters feature
	// The AppData of the CKParameter is set to the handle of the parameter.
	//-----------------------------------------------------------------------//
public:
	virtual void	SetParameter(CKParameterLocal* param);
	virtual void	SetParameters(const XArray<CKParameterLocal*>& params);
	virtual bool	LinkTechnique(int& CompID, const XString& tech, BOOL fnvt, CKShader::Technique*& outtech);
	virtual bool	LinkParameters(int& CompID, XArray<CKParameterLocal*>& params, CKBOOL cleanup);
	
	virtual int		GetParameterCount(CKRenderContext* rc);
	virtual void	GetParameterInfo( int paramIndex, ParamInfo& paramInfo, CKRenderContext* rc);

	virtual BOOL IsAutomaticUsed( ShaderAutomaticParameter index );
	virtual void SetAutomaticValue( ShaderAutomaticParameter index, const void* valueBuffer, CKRenderContext* rc, CKDWORD iSize = 0);
	virtual void SetAutomaticValueTexture( ShaderAutomaticParameter index, CKTexture* iTex, CKRenderContext* rc);

	virtual void ComputeTexelSizes(CKRenderContext* rc);
	
	void ReleaseDxEffect(int rcIndex);

protected:

	D3DXHANDLE m_AutomaticHandle[FXAP_MAXSIZE];
	
	void	_SetParamWithTexture( D3DXHANDLE handle, CKTexture* iTex, CKRenderContext* rc );	
	void	_GetParameterInfo( D3DXPARAMETER_DESC& pdesc, ParamInfo& paramInfo );

	//-----------------------------------------------------------------------//
	// Compilation feature.
	//-----------------------------------------------------------------------//
public:
	void			Compile(CKContext* Context);

protected:
	ShaderManagerDX8*	m_ShaderManager;
	friend class	ShaderManager;

	//-----------------------------------------------------------------------//
	// Technique and passes
	//-----------------------------------------------------------------------//
public:
	enum	Options
	{
		FXOPT_NONE = 0x00000000,
		FXOPT_RESERVED = 0x00000001,		// On tech, pass
		FXOPT_USAGE2D = 0x00000002,			// On tech
		FXOPT_ONENTITY = 0x00000004,		// On param
		FXOPT_SKIPOCCLUSION = 0x00000008,	// On tech
		FXOPT_VALID = 0x00000010			// On tech
	};

public:
	virtual	CKGUID GetTechniqueEnum() const
	{
		return m_TechGuid;
	}
	virtual int	GetTechniqueEnumValue(const XString& name) const
	{
		for (int t = 0; t < m_Techniques.Size(); ++t)
			if (m_Techniques[t].name == name)
				return t;
		return 0;
	}
	virtual const XString&	GetTechniqueEnumString(int num) const
	{
		return m_Techniques[num].name;
	}
public:
	struct ParamAndTextureHandle {
		D3DXHANDLE param;
		D3DXHANDLE tex;
	};
	
	XArray<ParamAndTextureHandle> m_TexelArray;

	virtual bool	GetPass(const CKShader::Technique* tech, const char* name, int& pos) const;

protected:
	void	_RetrieveTechniques(CKRenderContext* rc);
	void	_RebuildTechniqueEnum();
	XString	_GetTechFlagString(DWORD options) const;

protected:
	Technique*				m_CurrTechnique;
	CKGUID					m_TechGuid;

	//-----------------------------------------------------------------------//
	// Registering
	//-----------------------------------------------------------------------//
public:
	static CKSTRING	 GetClassName();												// {secret}
};

#endif	//	RCKSHADER_H