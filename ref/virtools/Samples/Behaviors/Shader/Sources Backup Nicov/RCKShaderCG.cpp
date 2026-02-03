#include "stdafx.h"
#include "RCKShaderCG.h"
#include "ShaderManagerCG.h"
#include "CKGL15RasterizerContext.h"
#include "CKGL15Rasterizer.h"
#include "ShaderDescriptorCG.h"


//-----------------------------------------------------------------------------
RCKShaderCG::RCKShaderCG(ShaderManagerCG *man) :
	m_ShaderManager(man),
	m_CurrTechniqueIndex(-1),	
	m_ShaderText("// Shader")
#if defined(MULTIPLESHADERMANAGER)
	,m_ShaderName(NULL)	
#endif
	,m_CurrentPassIndex(0)
	,m_CurrentPassCount(0)
{
	//--- Initialize the Effect for all render context
	const int rcCount = man->m_rcList.Size();
	m_Effect.Resize(rcCount);
	m_Effect.Fill(NULL);
	m_CurrentTechnique.Resize(rcCount);
	m_CurrentTechnique.Fill(NULL);
	m_CurrentTechniqueIndex.Resize(rcCount);	
	m_EffectStateCachePerContext.Resize(rcCount);
	m_CurrentTechnique.Fill(0);
	m_CurrentActivePass.Resize(rcCount);

	//--- Allocate a ShaderDescriptorCG for each RenderContext
	m_ShaderDescriptor.Resize(rcCount);
	for( int rcIndex=0 ; rcIndex<rcCount ; ++rcIndex ){
		m_ShaderDescriptor[rcIndex] = new ShaderDescriptorCG::ShaderCG;
	}

}

//-----------------------------------------------------------------------------
RCKShaderCG::~RCKShaderCG()
{
	ClearStateCache();
	//--- Release all CG Effects for all Render Context
	///// and deallocate every ShaderDescriptorCG of each RenderContext
	const int rcCount = m_Effect.Size();
	for( int rcIndex=0 ; rcIndex<rcCount ; ++rcIndex ){
		if( m_Effect[rcIndex] ) 
		{
			cgDestroyEffect( m_Effect[rcIndex] ); 
			m_Effect[rcIndex] = NULL;
		}
		delete m_ShaderDescriptor[rcIndex];
	}
	m_EffectStateCachePerContext.Clear();
	m_Effect.Clear();
	m_CurrentTechnique.Clear();
	m_CurrentTechniqueIndex.Clear();
	
	m_CurrentActivePass.Clear();
	m_ShaderDescriptor.Clear();
}

//-----------------------------------------------------------------------------
CKBOOL	RCKShaderCG::IsSupported() const
{
	const int rcCount = m_Effect.Size();
	for( int rcIndex=0 ; rcIndex<rcCount ; ++rcIndex ){
		if( !m_Effect[rcIndex] ) return FALSE;
	}
	return TRUE;
}

//-----------------------------------------------------------------------------
int		RCKShaderCG::Begin( CKRenderContext* rc )
{
	const int rcIndex = m_ShaderManager->_GetRenderContextIndex(rc);
	int	NumPasses = 0;

	if(!m_CurrentTechnique[rcIndex]) {
		m_CurrentTechnique[rcIndex] = cgGetFirstTechnique(m_Effect[rcIndex]);
		m_CurrentTechniqueIndex[rcIndex] = 0;
	}
	
	passArray* pPassA = &m_CurrentActivePass[rcIndex];
	int pCount = pPassA->Size();
	CGpass pass = cgGetFirstPass(m_CurrentTechnique[rcIndex]);
	while(pass) {
#pragma todo ("Faire un check pour savoir si la pass est valide - de meme pour les techniques")

		if(pCount <= NumPasses) {
			pPassA->PushBack(pass);
			++NumPasses;
		}
		else {
			(*pPassA)[NumPasses] = pass;			
			++NumPasses;
		}
		pass = cgGetNextPass(pass);
	}

	XASSERT( NumPasses );
	m_CurrentPassIndex = 0;
	m_CurrentPassCount = NumPasses;

	return NumPasses;
}

// Defines a bool state that map directly to the state caching system in the rasterizer
#define DECLARE_RASTERIZER_STATE(Type, Name, RTState)  \
	void Name##_CB(CKRasterizerContext *rc, CachedRenderState<Type> &cachedState, const Type *value, bool reset) \
{ \
	rc->SetRenderState(RTState, (CKDWORD &) *value); \
}


/////////////////
// BOOL STATES //
/////////////////

DECLARE_RASTERIZER_STATE(CGbool, DepthMask, VXRENDERSTATE_ZWRITEENABLE)
DECLARE_RASTERIZER_STATE(CGbool, ZWriteEnable, VXRENDERSTATE_ZWRITEENABLE)
DECLARE_RASTERIZER_STATE(CGbool, LightingEnable, VXRENDERSTATE_LIGHTING)
DECLARE_RASTERIZER_STATE(CGbool, LocalViewer, VXRENDERSTATE_LOCALVIEWER)
DECLARE_RASTERIZER_STATE(CGbool, Clipping, VXRENDERSTATE_CLIPPING)
DECLARE_RASTERIZER_STATE(CGbool, AlphaTestEnable, VXRENDERSTATE_ALPHATESTENABLE)
DECLARE_RASTERIZER_STATE(CGbool, BlendEnable, VXRENDERSTATE_ALPHABLENDENABLE)
DECLARE_RASTERIZER_STATE(CGbool, DepthTestEnable, VXRENDERSTATE_ZENABLE)
DECLARE_RASTERIZER_STATE(CGbool, DitherEnable, VXRENDERSTATE_DITHERENABLE)
DECLARE_RASTERIZER_STATE(CGbool, FogEnable, VXRENDERSTATE_FOGENABLE)
DECLARE_RASTERIZER_STATE(CGbool, LineSmoothEnable, VXRENDERSTATE_ANTIALIAS)
DECLARE_RASTERIZER_STATE(CGbool, NormalizeEnable, VXRENDERSTATE_NORMALIZENORMALS)
DECLARE_RASTERIZER_STATE(CGbool, PointSpriteEnable, VXRENDERSTATE_POINTSPRITEENABLE)
DECLARE_RASTERIZER_STATE(CGbool, StencilTestEnable, VXRENDERSTATE_STENCILENABLE)
// DECLARE_GL_STATE_CALLBACK_BOOL(SpecularEnable, VXRENDERSTATE_SPECULARENABLE) check this one
//DECLARE_GL_STATE_CALLBACK_BOOL(LineStipple, VXRENDERSTATE_LINEPATTERN)

static void CullFaceEnable_CB(CKRasterizerContext *rc, CachedRenderState<CGbool> &cachedState, const CGbool *value, bool reset)
{
	GLCHECK();
	if (value[0])
	{
		glEnable(GL_CULL_FACE);
	}
	else
	{
		glDisable(GL_CULL_FACE);
	}
	GLCHECK();
}

static void LightEnable_CB(CKRasterizerContext *rc, CachedRenderState<CGbool> &cachedState, const CGbool *value, bool reset)
{
	GLCHECK();
	if (cachedState.ArrayIndex >= 0 && cachedState.ArrayIndex < 8)
	{
		if (*value)
		{
			glEnable(GL_LIGHT0 + cachedState.ArrayIndex);
		}
		else
		{
			glDisable(GL_LIGHT0 + cachedState.ArrayIndex);
		}
	}
	GLCHECK();
}

static void ClipPlaneEnable_CB(CKRasterizerContext *rc, CachedRenderState<CGbool> &cachedState, const CGbool *value, bool reset)
{	
	if (cachedState.ArrayIndex >= 0 && cachedState.ArrayIndex <= 5)
	{	
		GLCHECK();
		if (*value)
		{
			glEnable(GL_CLIP_PLANE0 + cachedState.ArrayIndex);
		}
		else
		{
			glDisable(GL_CLIP_PLANE0 + cachedState.ArrayIndex);
		}
		GLCHECK();
	}
}

static void MultisampleEnable_CB(CKRasterizerContext *rc, CachedRenderState<CGbool> &cachedState, const CGbool *value, bool reset)
{
	GLCHECK();
	if (*value)
	{
		glEnable(GL_MULTISAMPLE);
	}
	else
	{
		glDisable(GL_MULTISAMPLE);
	}
	GLCHECK();
}

static void Texture1DEnable_CB(CKRasterizerContext *rc, CachedRenderState<CGbool> &cachedState, const CGbool *value, bool reset)
{
	if (reset) return;
	GLCHECK();	
	if (cachedState.ArrayIndex >= 0 && cachedState.ArrayIndex < 32)
	{
		VCKGL15Rasterizer::CKGLRasterizerContext *ogRC = (VCKGL15Rasterizer::CKGLRasterizerContext *) rc;
		XASSERT(ogRC->m_glActiveTextureARB);
		ogRC->m_glActiveTextureARB(GL_TEXTURE0_ARB + cachedState.ArrayIndex);
		if (*value)
		{
			glEnable(GL_TEXTURE_1D);
		}
		else
		{
			glDisable(GL_TEXTURE_1D);
		}
	}
	GLCHECK();
}

static void Texture2DEnable_CB(CKRasterizerContext *rc, CachedRenderState<CGbool> &cachedState, const CGbool *value, bool reset)
{
	if (reset) return;
	GLCHECK();	
	if (cachedState.ArrayIndex >= 0 && cachedState.ArrayIndex < 32)
	{
		VCKGL15Rasterizer::CKGLRasterizerContext *ogRC = (VCKGL15Rasterizer::CKGLRasterizerContext *) rc;
		XASSERT(ogRC->m_glActiveTextureARB);
		ogRC->m_glActiveTextureARB(GL_TEXTURE0_ARB + cachedState.ArrayIndex);
		if (*value)
		{
			glEnable(GL_TEXTURE_2D);
		}
		else
		{
			glDisable(GL_TEXTURE_2D);
		}
	}
	GLCHECK();
}

static void Texture3DEnable_CB(CKRasterizerContext *rc, CachedRenderState<CGbool> &cachedState, const CGbool *value, bool reset)
{
	if (reset) return;
	GLCHECK();		
	if (cachedState.ArrayIndex >= 0 && cachedState.ArrayIndex < 32)
	{
		VCKGL15Rasterizer::CKGLRasterizerContext *ogRC = (VCKGL15Rasterizer::CKGLRasterizerContext *) rc;
		XASSERT(ogRC->m_glActiveTextureARB);
		ogRC->m_glActiveTextureARB(GL_TEXTURE0_ARB + cachedState.ArrayIndex);
		if (*value)
		{
			glEnable(GL_TEXTURE_3D);
		}
		else
		{
			glDisable(GL_TEXTURE_3D);
		}
	}
	GLCHECK();
}

static void TextureCubeMapEnable_CB(CKRasterizerContext *rc, CachedRenderState<CGbool> &cachedState, const CGbool *value, bool reset)
{
	if (reset) return;
	GLCHECK();	
	if (cachedState.ArrayIndex >= 0 && cachedState.ArrayIndex < 32)
	{
		VCKGL15Rasterizer::CKGLRasterizerContext *ogRC = (VCKGL15Rasterizer::CKGLRasterizerContext *) rc;
		XASSERT(ogRC->m_glActiveTextureARB);
		ogRC->m_glActiveTextureARB(GL_TEXTURE0_ARB + cachedState.ArrayIndex);
		if (*value)
		{
			glEnable(GL_TEXTURE_CUBE_MAP);
		}
		else
		{
			glDisable(GL_TEXTURE_CUBE_MAP);
		}
	}
	GLCHECK();
}

static void TextureRectangleEnable_CB(CKRasterizerContext *rc, CachedRenderState<CGbool> &cachedState, const CGbool *value, bool reset)
{
	if (reset) return;
	GLCHECK();	
	if (cachedState.ArrayIndex >= 0 && cachedState.ArrayIndex < 32)
	{
		VCKGL15Rasterizer::CKGLRasterizerContext *ogRC = (VCKGL15Rasterizer::CKGLRasterizerContext *) rc;
		XASSERT(ogRC->m_glActiveTextureARB);
		ogRC->m_glActiveTextureARB(GL_TEXTURE0_ARB + cachedState.ArrayIndex);
		if (*value)
		{
			glEnable(GL_TEXTURE_RECTANGLE_ARB);
		}
		else
		{
			glDisable(GL_TEXTURE_RECTANGLE_ARB);
		}
	}
	GLCHECK();
}

// Registration of states with their default (reset) value
static StateDescBool StateDescArrayBool[] = 
{	
	StateDescBool("CullFaceEnable", CullFaceEnable_CB, true),
	StateDescBool("ClipPlaneEnable", ClipPlaneEnable_CB, false),
	StateDescBool("DepthMask", DepthMask_CB, true),
	StateDescBool("ZWriteEnable", ZWriteEnable_CB, true),
	StateDescBool("LightEnable", LightEnable_CB, true),
	StateDescBool("LightingEnable", LightingEnable_CB, true),
	StateDescBool("LocalViewer", LocalViewer_CB, false),
	StateDescBool("Clipping", Clipping_CB, true),
	StateDescBool("AlphaTestEnable", AlphaTestEnable_CB, false),
	StateDescBool("AlphaBlendEnable", BlendEnable_CB, false),
	StateDescBool("BlendEnable", BlendEnable_CB, false),
	StateDescBool("ZEnable", DepthTestEnable_CB, true),
	StateDescBool("DepthTestEnable", DepthTestEnable_CB, true),
	StateDescBool("DitherEnable", DitherEnable_CB, false),
	StateDescBool("FogEnable", FogEnable_CB, false),
	StateDescBool("LineSmoothEnable", LineSmoothEnable_CB, false),
	StateDescBool("NormalizeEnable", NormalizeEnable_CB, false),
	StateDescBool("PointSpriteEnable", PointSpriteEnable_CB, false),
	StateDescBool("StencilTestEnable", StencilTestEnable_CB, false),
	StateDescBool("ClipPlaneEnable", ClipPlaneEnable_CB, false),
	StateDescBool("MultisampleEnable", MultisampleEnable_CB, false),
	StateDescBool("Texture1DEnable", Texture1DEnable_CB, false),
	StateDescBool("Texture2DEnable", Texture2DEnable_CB, false),
	StateDescBool("Texture3DEnable", Texture3DEnable_CB, false),
	StateDescBool("TextureRectangleEnable", TextureRectangleEnable_CB, false),
	StateDescBool("TextureCubeMapEnable", TextureRectangleEnable_CB, false),
};

////////////////
// INT STATES //
////////////////

DECLARE_RASTERIZER_STATE(int, StencilMask, VXRENDERSTATE_STENCILWRITEMASK)

// DECLARE_GL_STATE_CALLBACK_INT(DestBlend, VXRENDERSTATE_DESTBLEND) // CONERSION NEEDED !! possibly not always a win since the interface will call glBlendFunc twice ...
// DECLARE_GL_STATE_CALLBACK_INT(SrcBlend, VXRENDERSTATE_SRCBLEND) // CONVERSION NEEDED !! possibly not always a win since the interface will call glBlendFunc twice ...
// DECLARE_GL_STATE_CALLBACK_INT(DepthFunc, VXRENDERSTATE_ZFUNC)
// DECLARE_GL_STATE_CALLBACK_INT(ShadeModel, VXRENDERSTATE_SHADEMODE) // CONVERSION NEEDED !!

static void FrontFace_CB(CKRasterizerContext *rc, CachedRenderState<int> &cachedState, const int *value, bool reset)
{
	GLCHECK();
	glFrontFace((GLenum) *value);
	GLCHECK();
}

static void BlendFunc_CB(CKRasterizerContext *rc, CachedRenderState<int> &cachedState, const int *value, bool reset)
{	
	GLCHECK();
	glBlendFunc((GLenum) value[0], (GLenum) value[1]);
	GLCHECK();
}

static void BlendEquation_CB(CKRasterizerContext *rc, CachedRenderState<int> &cachedState, const int *value, bool reset)
{	
	GLCHECK();
	VCKGL15Rasterizer::CKGLRasterizerContext *ogRC = (VCKGL15Rasterizer::CKGLRasterizerContext *) rc;
	if (ogRC->m_glBlendEquation)
	{	
		ogRC->m_glBlendEquation((GLenum) value[0]);
	}	
	// NOT SUPPORTED FOR NOW
	GLCHECK();
}

static void FogMode_CB(CKRasterizerContext *rc, CachedRenderState<int> &cachedState, const int *value, bool reset)
{
	GLCHECK();
	glFogi(GL_FOG_MODE, *value);
	GLCHECK();
}

static void PolygonMode_CB(CKRasterizerContext *rc, CachedRenderState<int> &cachedState, const int *value, bool reset)
{
	// TMP TMP	
	GLCHECK();
	glPolygonMode((GLenum) value[0], (GLenum) value[1]);
	GLCHECK();	
}

static void ShadeModel_CB(CKRasterizerContext *rc, CachedRenderState<int> &cachedState, const int *value, bool reset)
{
	GLCHECK();
	glShadeModel((GLenum) value[0]);
	GLCHECK();
}

static void StencilFunc_CB(CKRasterizerContext *rc, CachedRenderState<int> &cachedState, const int *value, bool reset)
{
	GLCHECK();
	glStencilFunc((GLenum) value[0], value[1], value[2]);
	GLCHECK();
}

static void StencilOp_CB(CKRasterizerContext *rc, CachedRenderState<int> &cachedState, const int *value, bool reset)
{
	GLCHECK();
	glStencilOp((GLenum) value[0], (GLenum) value[1], (GLenum) value[2]);
	GLCHECK();
}

// Registration of states
static StateDescInt StateDescArrayInt[] = 
{
	StateDescInt("StencilMask", StencilMask_CB, 0xffffffff),
	StateDescInt("FrontFace", FrontFace_CB, GL_CW),
	StateDescInt("BlendFunc", BlendFunc_CB, GL_ONE, GL_ZERO),
	StateDescInt("BlendEquation", BlendEquation_CB, GL_FUNC_ADD),
	StateDescInt("FogMode", FogMode_CB, GL_LINEAR),
	StateDescInt("PolygonMode", PolygonMode_CB, GL_FRONT_AND_BACK, GL_FILL),
	StateDescInt("ShadeModel", ShadeModel_CB, GL_SMOOTH),
	StateDescInt("StencilFunc", StencilFunc_CB, GL_ALWAYS, 0, 0xFFFFFFFF),
	StateDescInt("StencilOp", StencilOp_CB, GL_KEEP, GL_KEEP, GL_KEEP)
};

//////////////////
// FLOAT STATES //
//////////////////

DECLARE_RASTERIZER_STATE(float, FogDensity, VXRENDERSTATE_FOGDENSITY)
DECLARE_RASTERIZER_STATE(float, FogStart, VXRENDERSTATE_FOGSTART)
DECLARE_RASTERIZER_STATE(float, FogEnd, VXRENDERSTATE_FOGEND)
DECLARE_RASTERIZER_STATE(float, PointSize, VXRENDERSTATE_POINTSIZE)
DECLARE_RASTERIZER_STATE(float, PointSizeMin, VXRENDERSTATE_POINTSIZE_MIN)
DECLARE_RASTERIZER_STATE(float, PointSizeMax, VXRENDERSTATE_POINTSIZE_MAX)

/*static void AlphaRef_CB(CKRasterizerContext *rc, CachedRenderState<float> &cachedState, const float *value, bool reset)
{
	rc->SetRenderState(VXRENDERSTATE_ALPHAREF, (CKDWORD) (*value * 255.f));
}*/

// Light callbacks
static void LightAmbient_CB(CKRasterizerContext *rc, CachedRenderState<float> &cachedState, const float *value, bool reset)
{
	GLCHECK();
	if (cachedState.ArrayIndex >= 0 && cachedState.ArrayIndex < 8)
	{
		glLightfv(GL_LIGHT0 + cachedState.ArrayIndex, GL_AMBIENT, value);		
	}	
	GLCHECK();
}
static void LightDiffuse_CB(CKRasterizerContext *rc, CachedRenderState<float> &cachedState, const float *value, bool reset)
{
	GLCHECK();
	if (cachedState.ArrayIndex >= 0 && cachedState.ArrayIndex < 8)
	{
		glLightfv(GL_LIGHT0 + cachedState.ArrayIndex, GL_DIFFUSE, value);		
	}	
	GLCHECK();
}
static void LightSpecular_CB(CKRasterizerContext *rc, CachedRenderState<float> &cachedState, const float *value, bool reset)
{
	GLCHECK();
	if (cachedState.ArrayIndex >= 0 && cachedState.ArrayIndex < 8)
	{
		glLightfv(GL_LIGHT0 + cachedState.ArrayIndex, GL_SPECULAR, value);		
	}
	GLCHECK();
}
static void LightPosition_CB(CKRasterizerContext *rc, CachedRenderState<float> &cachedState, const float *value, bool reset)
{
	GLCHECK();
	if (cachedState.ArrayIndex >= 0 && cachedState.ArrayIndex < 8)
	{
		glLightfv(GL_LIGHT0 + cachedState.ArrayIndex, GL_POSITION, value);		
	}
	GLCHECK();
}
static void LightSpotDirection_CB(CKRasterizerContext *rc, CachedRenderState<float> &cachedState, const float *value, bool reset)
{
	GLCHECK();
	if (cachedState.ArrayIndex >= 0 && cachedState.ArrayIndex < 8)
	{
		glLightfv(GL_LIGHT0 + cachedState.ArrayIndex, GL_SPOT_DIRECTION, value);		
	}
	GLCHECK();
}
static void LightSpotExponent_CB(CKRasterizerContext *rc, CachedRenderState<float> &cachedState, const float *value, bool reset)
{
	GLCHECK();
	if (cachedState.ArrayIndex >= 0 && cachedState.ArrayIndex < 8)
	{
		glLightfv(GL_LIGHT0 + cachedState.ArrayIndex, GL_SPOT_EXPONENT, value);		
	}
	GLCHECK();
}
static void LightSpotCutoff_CB(CKRasterizerContext *rc, CachedRenderState<float> &cachedState, const float *value, bool reset)
{
	GLCHECK();
	if (cachedState.ArrayIndex >= 0 && cachedState.ArrayIndex < 8)
	{
		glLightfv(GL_LIGHT0 + cachedState.ArrayIndex, GL_SPOT_CUTOFF, value);		
	}
	GLCHECK();
}

static void LightConstantAttenuation_CB(CKRasterizerContext *rc, CachedRenderState<float> &cachedState, const float *value, bool reset)
{
	GLCHECK();
	if (cachedState.ArrayIndex >= 0 && cachedState.ArrayIndex < 8)
	{
		glLightfv(GL_LIGHT0 + cachedState.ArrayIndex, GL_CONSTANT_ATTENUATION, value);		
	}
	GLCHECK();
}
static void LightLinearAttenuation_CB(CKRasterizerContext *rc, CachedRenderState<float> &cachedState, const float *value, bool reset)
{
	GLCHECK();
	if (cachedState.ArrayIndex >= 0 && cachedState.ArrayIndex < 8)
	{
		glLightfv(GL_LIGHT0 + cachedState.ArrayIndex, GL_LINEAR_ATTENUATION, value);		
	}
	GLCHECK();
}
static void LightQuadraticAttenuation_CB(CKRasterizerContext *rc, CachedRenderState<float> &cachedState, const float *value, bool reset)
{
	GLCHECK();
	if (cachedState.ArrayIndex >= 0 && cachedState.ArrayIndex < 8)
	{
		glLightfv(GL_LIGHT0 + cachedState.ArrayIndex, GL_QUADRATIC_ATTENUATION, value);		
	}
	GLCHECK();
}
// Material callbacks
static void MaterialAmbient_CB(CKRasterizerContext *rc, CachedRenderState<float> &cachedState, const float *value, bool reset)
{
	GLCHECK();
	glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, value);
	GLCHECK();
}
static void MaterialDiffuse_CB(CKRasterizerContext *rc, CachedRenderState<float> &cachedState, const float *value, bool reset)
{
	GLCHECK();
	glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, value);
	GLCHECK();
}
static void MaterialEmission_CB(CKRasterizerContext *rc, CachedRenderState<float> &cachedState, const float *value, bool reset)
{
	GLCHECK();
	glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, value);
	GLCHECK();
}
static void MaterialShininess_CB(CKRasterizerContext *rc, CachedRenderState<float> &cachedState, const float *value, bool reset)
{
	GLCHECK();
	glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, value);
	GLCHECK();
}
static void MaterialSpecular_CB(CKRasterizerContext *rc, CachedRenderState<float> &cachedState, const float *value, bool reset)
{
	GLCHECK();
	glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, value);
	GLCHECK();
}
//
static void FogColor_CB(CKRasterizerContext *rc, CachedRenderState<float> &cachedState, const float *value, bool reset)
{
	GLCHECK();
	glFogfv(GL_FOG_COLOR, value);
	GLCHECK();
}
static void LightModelAmbient_CB(CKRasterizerContext *rc, CachedRenderState<float> &cachedState, const float *value, bool reset)
{
	GLCHECK();
	glLightModelfv(GL_LIGHT_MODEL_AMBIENT, value);
	GLCHECK();
}
static void PointDistanceAttenuation_CB(CKRasterizerContext *rc, CachedRenderState<float> &cachedState, const float *value, bool reset)
{
	GLCHECK();
	VCKGL15Rasterizer::CKGLRasterizerContext *ogRC = (VCKGL15Rasterizer::CKGLRasterizerContext *) rc;
	if (ogRC->m_glPointParameterfvARB)
	{	
		ogRC->m_glPointParameterfvARB(GL_POINT_DISTANCE_ATTENUATION, value);
	}
	GLCHECK();
}
static void PolygonOffset_CB(CKRasterizerContext *rc, CachedRenderState<float> &cachedState, const float *value, bool reset)
{
	GLCHECK();
	glPolygonOffset(value[0], value[1]);
	GLCHECK();
}

static void AlphaFunc_CB(CKRasterizerContext *rc, CachedRenderState<float> &cachedState, const float *value, bool reset)
{
	GLCHECK();
	glAlphaFunc((GLenum) value[0], value[1]);
	GLCHECK();
}

static void AlphaRef_CB(CKRasterizerContext *rc, CachedRenderState<float> &cachedState, const float *value, bool reset)
{
	GLCHECK();
	GLint func;
	glGetIntegerv(GL_ALPHA_TEST_FUNC, &func);
	glAlphaFunc((GLenum) func, (GLclampf) value[1]);
	GLCHECK();
}

// Registration of states
static StateDescFloat StateDescArrayFloat[] = 
{
	//StateDescFloat("AlphaRef",  AlphaRef_CB, 0.f),
	StateDescFloat("FogDensity",  FogDensity_CB, 1.f),
	StateDescFloat("FogStart",  FogStart_CB, 0.f),
	StateDescFloat("FogEnd",  FogEnd_CB, 1.f),
	StateDescFloat("PointSize",  PointSize_CB, 1.f),
	StateDescFloat("PointSizeMin",  PointSizeMin_CB, 1.f),
	StateDescFloat("PointSizeMax",  PointSizeMax_CB, 64.f),
	//
	StateDescFloat("LightAmbient", LightAmbient_CB, 0.f, 0.f, 0.f, 0.f),
	StateDescFloat("LightDiffuse", LightDiffuse_CB, 0.f, 0.f, 0.f, 0.f),
	StateDescFloat("LightSpecular", LightSpecular_CB, 0.f, 0.f, 0.f, 0.f),
	StateDescFloat("LightPosition", LightPosition_CB, 0.f, 0.f, 0.f, 0.f),
	StateDescFloat("LightConstantAttenuation", LightConstantAttenuation_CB, 0.f),
	StateDescFloat("LightLinearAttenuation", LightLinearAttenuation_CB, 0.f),
	StateDescFloat("LightQuadraticAttenuation", LightQuadraticAttenuation_CB, 0.f),
	StateDescFloat("LightSpotDirection", LightSpotDirection_CB, 0.f, 0.f, 1.f, 0.f),
	StateDescFloat("LightSpotExponent", LightSpotExponent_CB, 0.f),
	StateDescFloat("LightSpotCutoff", LightSpotCutoff_CB, 180.f),
	//
	StateDescFloat("MaterialAmbient", MaterialAmbient_CB, 0.f, 0.f, 0.f, 0.f),
	StateDescFloat("MaterialDiffuse", MaterialDiffuse_CB, 0.f, 0.f, 0.f, 0.f),
	StateDescFloat("MaterialEmissive", MaterialEmission_CB, 0.f, 0.f, 0.f, 0.f),
	StateDescFloat("MaterialEmission", MaterialEmission_CB, 0.f, 0.f, 0.f, 0.f),
	StateDescFloat("MaterialShininess", MaterialShininess_CB, 0.f),
	StateDescFloat("MaterialSpecular", MaterialSpecular_CB, 0.f, 0.f, 0.f, 0.f),
	//
	StateDescFloat("FogColor", FogColor_CB, 0.f, 0.f, 0.f, 0.f),
	//
	StateDescFloat("LightModelAmbient", LightModelAmbient_CB, 0.f, 0.f, 0.f, 0.f),
	//
	StateDescFloat("PointDistanceAttenuation", PointDistanceAttenuation_CB, 1.f, 0.f, 0.f),
	//
	StateDescFloat("PolygonOffset", PolygonOffset_CB, 0.f, 0.f),
	//
	StateDescFloat("AlphaFunc", AlphaFunc_CB, GL_ALWAYS, 0.f),
	StateDescFloat("AlphaRef", AlphaRef_CB, 0.f),

};

////////////////////
// PROGRAM STATES //
////////////////////


//----------------------------------------------------------------------------------------
static void CGProgram_CB(CKRasterizerContext *rc, CachedRenderState<CGprogram> &cachedState, const CGprogram *value, bool reset)
{			
	GLCHECK();	
	CGprogram prog = *value;
	if (!prog) return;
	extern bool ProgramCacheEnabled;
	if (ProgramCacheEnabled)
	{
		if (!reset)
		{		
			cachedState.ShaderManager->EnableProgram(prog);			
		}
		// else no op ...		
	}
	else
	{	
		CGprofile profile = cgGetProgramProfile(prog);
		if (!reset)
		{	
			if (!cgGLIsProgramLoaded(prog))
			{		
				cgGLLoadProgram(prog);
				cgSetPassProgramParameters(prog);
			}			
			cgGLEnableProfile(profile);
			cgGLBindProgram(prog);
			if (profile == CG_PROFILE_FP20)
			{	
				cgSetPassProgramParameters(prog); // no local parameters for that profile 
				// (GeForce 3 pixel shaders via NV_TEXTURE_SHADER ... must set them up)
			}
			cachedState.DefaultValue[0] = prog; // replace default value for unbind time
		}
		else
		{												
			cgGLUnbindProgram(profile);		
			cgGLDisableProfile(profile);		
		}
	}
	GLCHECK();
}

//----------------------------------------------------------------------------------------
// Registration of states
static StateDescProgram StateDescArrayProgram[] = 
{
	StateDescProgram("VertexProgram",    CGProgram_CB, NULL),
	StateDescProgram("VertexShader",     CGProgram_CB, NULL),
	StateDescProgram("FragmentProgram",  CGProgram_CB, NULL),
	StateDescProgram("PixelShader",      CGProgram_CB, NULL)
};



//-----------------------------------------------------------------------------
// utility function : build state callback from a state assignement
template <class T>
bool BuildStateAssignmentCache(ShaderManagerCG *shaderManager,
							   CGstateassignment sa,
							   T &cachedState,
							   StateDesc<typename T::Type> stateDescArray[], 
							   int stateDescArraySize
							  )
{
	CGstate state = cgGetStateAssignmentState(sa);
	const char *stateName = cgGetStateName(state);
	//
	//OutputDebugString(stateName);
	/*if (strcmp(stateName, "ForceCGSetPassState") == 0)
	{
		// special pass to force an eval by cg
		return false;
	}*/	
	//
	for (int cbIndex = 0; cbIndex < stateDescArraySize; ++cbIndex)
	{
		if (strcmp(stateDescArray[cbIndex].m_StateName, stateName) == 0)
		{		
			/*OutputDebugString("Found state : ");
			OutputDebugString(stateName);
			OutputDebugString("\n");*/			
			cachedState.ShaderManager = shaderManager;
			cachedState.Callback = stateDescArray[cbIndex].m_Callback;
			XASSERT(sizeofarray(cachedState.DefaultValue) == sizeofarray(stateDescArray[cbIndex].m_DefaultValue));
			for (int i = 0; i < sizeofarray(cachedState.DefaultValue); ++i)
			{			
				cachedState.StaticValue[i] = cachedState.DefaultValue[i] = stateDescArray[cbIndex].m_DefaultValue[i];
			}
			cachedState.StateAssignment = sa;										
			cachedState.ArrayIndex = cgGetStateAssignmentIndex(sa);
			//
			cachedState.NeedReeval = true;
			// handle state with static (constant) value			
			/*
			if (cgGetNumDependentStateAssignmentParameters(sa) == 0)
			{
				//if (cgGetConnectedStateAssignmentParameter(sa) == 0)
				{				
					// it is a constant ... capture the value right now
					int numVals;
					const T *values = cgGetSAValues(sa, &numVals);
					if (numVals <= sizeofarray(cachedState.StaticValue))
					{
						for (int i = 0; i < numVals; ++i)
						{
							cachedState.StaticValue[i] = values[i];
						}
						cachedState.UseStaticValue = true;
					}
				}
			}
			else
			{
				//OutputDebugString("Dependency on effect parameters");
			}
			*/			
			return true;
		}
	}
	return false;
}

/*
static volatile bool DumpStateAssign = false;
//-----------------------------------------------------------------------------
template <class T> void ReplayStatesByType(CKRasterizerContext *rc,
										   XArray<T> &states,
										   const typename T::Type *(*cgGetSAValues)(CGstateassignment, int *),
										   bool doReset)
{	
	GLCHECK();
	for (XArray<T>::Iterator it = states.Begin(); it != states.End(); ++it)
	{		
		T &cachedState = *it;
		if (doReset)
		{
			GLCHECK();
			cachedState.Callback(rc, cachedState, cachedState.DefaultValue, true);
			GLCHECK();
		}
		else
		{
			if (!cachedState.NeedReeval)
			{
				GLCHECK();
				// value is static
				cachedState.Callback(rc, cachedState, cachedState.StaticValue, false);
				GLCHECK();
			}
			else
			{
				GLCHECK();
				// must ask cg to reevaluate value
				int valueCount;
				const T::Type *values = cgGetSAValues(cachedState.StateAssignment, &valueCount);
				if (numVals <= sizeofarray(cachedState.StaticValue))
				{
					for (int i = 0; i < numVals; ++i)
					{
						cachedState.StaticValue[i] = values[i];
					}
					cachedState.UseStaticValue = true;
				}
				cachedState.Callback(rc, cachedState, values, false);
				GLCHECK();
			}
		}
	}
	GLCHECK();
}
*/


static void DumpStates(CKRasterizerContext *rc)
{	
	static volatile bool dumpStates = false;
	if (dumpStates)
	{
		struct { char *Name; int Value; } stateNames[] =
		{
			{"VXRENDERSTATE_ANTIALIAS          ", 2},
			{"VXRENDERSTATE_TEXTUREPERSPECTIVE ", 4},    //Enable Perspective correction (TRUE/FALSE)
			{"VXRENDERSTATE_ZENABLE            ", 7},    //Enable z test (TRUE/FALSE)  
			{"VXRENDERSTATE_FILLMODE           ", 8},    //Fill mode  (VXFILL_MODE)
			{"VXRENDERSTATE_SHADEMODE          ", 9},    //Shade mode  (VXSHADE_MODE)
			{"VXRENDERSTATE_LINEPATTERN        ", 10},   //Line pattern (bit pattern in a DWORD)
			{"VXRENDERSTATE_ZWRITEENABLE       ", 14},   //Enable z writes (TRUE/FALSE)
			{"VXRENDERSTATE_ALPHATESTENABLE    ", 15},   //Enable alpha tests  (TRUE/FALSE)
			{"VXRENDERSTATE_SRCBLEND           ", 19},   //Blend factor for source (VXBLEND_MODE)
			{"VXRENDERSTATE_DESTBLEND          ", 20},   //Blend factor for destination (VXBLEND_MODE)
			{"VXRENDERSTATE_CULLMODE           ", 22},   //Back-face culling mode (VXCULL)
			{"VXRENDERSTATE_ZFUNC              ", 23},   //Z-comparison function  (VXCMPFUNC)
			{"VXRENDERSTATE_ALPHAREF           ", 24},   //Reference alpha value  (DWORD (0..255) )
			{"VXRENDERSTATE_ALPHAFUNC          ", 25},   //Alpha-comparison function (VXCMPFUNC)
			{"VXRENDERSTATE_DITHERENABLE       ", 26},   //Enable dithering (TRUE/FALSE)
			{"VXRENDERSTATE_ALPHABLENDENABLE   ", 27},   //Enable alpha blending  (TRUE/FALSE)
			{"VXRENDERSTATE_FOGENABLE          ", 28},   //Enable fog (TRUE/FALSE)
			{"VXRENDERSTATE_SPECULARENABLE     ", 29},   //Enable specular highlights (TRUE/FALSE)
			{"VXRENDERSTATE_FOGCOLOR           ", 34},   //Fog color (DWORD ARGB) 
			{"VXRENDERSTATE_FOGPIXELMODE       ", 35},	 //Fog mode for per pixel fog (VXFOG_MODE) 
			{"VXRENDERSTATE_FOGSTART           ", 36},   //Fog start (for both vertex and pixel fog) 
			{"VXRENDERSTATE_FOGEND             ", 37},   //Fog end (for both vertex and pixel fog)   
			{"VXRENDERSTATE_FOGDENSITY         ", 38},   //Fog density (for both vertex and pixel fog)
			{"VXRENDERSTATE_EDGEANTIALIAS      ", 40},   //Antialias edges (TRUE/FALSE)
			{"VXRENDERSTATE_ZBIAS              ", 47},   //Z-bias (DWORD 0..16)
			{"VXRENDERSTATE_RANGEFOGENABLE     ", 48},   //Enables range-based fog 
			{"VXRENDERSTATE_STENCILENABLE      ", 52},   //Enable or disable stenciling (TRUE/FALSE)
			{"VXRENDERSTATE_STENCILFAIL        ", 53},   //Stencil operation (VXSTENCILOP)
			{"VXRENDERSTATE_STENCILZFAIL       ", 54},   //Stencil operation (VXSTENCILOP)
			{"VXRENDERSTATE_STENCILPASS        ", 55},   //Stencil operation (VXSTENCILOP)
			{"VXRENDERSTATE_STENCILFUNC        ", 56},   //Stencil comparison function  (VXCMPFUNC)
			{"VXRENDERSTATE_STENCILREF         ", 57},   //Reference value for stencil test (DWORD (0..255))
			{"VXRENDERSTATE_STENCILMASK        ", 58},   //Mask value used in stencil test (DWORD (0..255))
			{"VXRENDERSTATE_STENCILWRITEMASK   ", 59},   //Stencil buffer write mask  
			{"VXRENDERSTATE_TEXTUREFACTOR      ", 60},   //Texture factor 
			{"VXRENDERSTATE_WRAP0              ", 128},  // Wrap flags for 1st texture coord set (VXWRAP_MODE)
			{"VXRENDERSTATE_WRAP1              ", 129},  // Wrap flags for 2nd texture coord set (VXWRAP_MODE)       
			{"VXRENDERSTATE_WRAP2              ", 130},  // Wrap flags for 3rd texture coord set (VXWRAP_MODE)  
			{"VXRENDERSTATE_WRAP3              ", 131},	 //	Wrap flags for 4th texture coord set (VXWRAP_MODE)  
			{"VXRENDERSTATE_WRAP4              ", 132},  // Wrap flags for 5th texture coord set (VXWRAP_MODE)  
			{"VXRENDERSTATE_WRAP5		         ", 133},  // Wrap flags for 6th texture coord set (VXWRAP_MODE)  
			{"VXRENDERSTATE_WRAP6              ", 134},  // Wrap flags for 7th texture coord set (VXWRAP_MODE)  
			{"VXRENDERSTATE_WRAP7              ", 135},  // Wrap flags for last texture coord set 
			{"VXRENDERSTATE_CLIPPING           ", 136}, //Enable or disable primitive clipping (TRUE/FALSE)
			{"VXRENDERSTATE_LIGHTING           ", 137}, //Enable or disable lighting (TRUE/FALSE)
			{"VXRENDERSTATE_AMBIENT            ", 139}, //Ambient color for scene (DWORD ARGB)
			{"VXRENDERSTATE_FOGVERTEXMODE      ", 140}, //Fog mode for per vertex fog (VXFOG_MODE) 
			{"VXRENDERSTATE_COLORVERTEX        ", 141}, //Enable or disable per-vertex color 
			{"VXRENDERSTATE_LOCALVIEWER        ", 142}, //Camera relative specular highlights (TRUE/FALSE)
			{"VXRENDERSTATE_NORMALIZENORMALS   ", 143}, //Enable automatic normalization of vertex normals 
			{"VXRENDERSTATE_DIFFUSEFROMVERTEX  ", 145}, //If VXRENDERSTATE_COLORVERTEX is TRUE this flags indicate whether diffuse color is taken from the vertex color (TRUE) or from the currently set material (FALSE)
			{"VXRENDERSTATE_SPECULARFROMVERTEX ", 146}, //If VXRENDERSTATE_COLORVERTEX is TRUE this flags indicate whether specular color is taken from the vertex color (2) or from the currently set material (0)
			{"VXRENDERSTATE_AMBIENTFROMVERTEX  ", 147}, //If VXRENDERSTATE_COLORVERTEX is TRUE this flags indicate whether ambient color is taken from the vertex color (TRUE) or from the currently set material (FALSE)
			{"VXRENDERSTATE_EMISSIVEFROMVERTEX ", 148}, //If VXRENDERSTATE_COLORVERTEX is TRUE this flags indicate whether emissive color is taken from the vertex color (TRUE) or from the currently set material (FALSE)
			{"VXRENDERSTATE_VERTEXBLEND		 ", 151}, //Enable vertex blending and set the number of matrices to use (VXVERTEXBLENDFLAGS)
			{"VXRENDERSTATE_SOFTWAREVPROCESSING", 153}, //When using a T&L driver in mixed mode}, for the usage of software processing 
			{"VXRENDERSTATE_POINTSIZE          ", 154}, //Size of point when drawing point sprites. This value is in screen space units if VXRENDERSTATE_POINTSCALEENABLE is FALSE; otherwise this value is in world space units.
			{"VXRENDERSTATE_POINTSIZE_MIN      ", 155}, //Specifies the minimum size of point primitives. If below 1 the points drawn will disappear when smaller than a pixel 
			{"VXRENDERSTATE_POINTSIZE_MAX      ", 166},	//Specifies the maximum size of point primitives. If below 1 the points drawn will disappear when smaller than a pixel 
			{"VXRENDERSTATE_POINTSPRITEENABLE  ", 156}, // 
			{"VXRENDERSTATE_POINTSCALEENABLE   ", 157},	//If true the size of point will be attenuated according to distance:
			//Size , pointSize * sqrt(1/ (a + b*dist + c * dist*dist)) where dist
			//is the distance from viewpoint to point.
			{"VXRENDERSTATE_POINTSCALE_A       ", 158}, // constant attenuation factor for point size computation (see VXRENDERSTATE_POINTSCALEENABLE)
			{"VXRENDERSTATE_POINTSCALE_B       ", 159}, // linear attenuation factor for point size computation (see VXRENDERSTATE_POINTSCALEENABLE)
			{"VXRENDERSTATE_POINTSCALE_C       ", 160},	// quadratic attenuation factor for point size computation (see VXRENDERSTATE_POINTSCALEENABLE)
			{"VXRENDERSTATE_CLIPPLANEENABLE    ", 152}, //Enable one or more user-defined clipping planes ( DWORD mask of planes)
			{"VXRENDERSTATE_INDEXVBLENDENABLE  ", 167}, //Enable indexed vertex blending (to use with VXRENDERSTATE_VERTEXBLEND)
			{"VXRENDERSTATE_BLENDOP			 ", 171}, //Set blending operation VXBLENDOP			
			{"VXRENDERSTATE_LOCKMATERIALSTATES	", 252},	// if Enabled}, subsequent calls to CKRasterizerContext::SetMaterial are ignored	
			{"VXRENDERSTATE_TEXTURETARGET			", 253},	// Hint: context is used to render on a texture	
			{"VXRENDERSTATE_INVERSEWINDING		", 254},	// Invert Cull CW and cull CCW (TRUE/FALSE)
		};
		OutputDebugString("==================================================================\n");
		for (int k = 0; k < sizeofarray(stateNames); ++k)
		{
			rc->InvalidateStateCache((VXRENDERSTATETYPE) stateNames[k].Value);
			CKDWORD value;
			if (rc->GetRenderState((VXRENDERSTATETYPE) stateNames[k].Value, &value))
			{
				char buf[512];
				sprintf(buf, "%s = 0x%x\n", stateNames[k].Name, value);
				OutputDebugString(buf);				
			}
		}
		OutputDebugString("==================================================================\n");
	}	
}

//-----------------------------------------------------------------------------
static volatile bool UseStateCache = true;
static volatile bool DumpAssgt = false;
//-----------------------------------------------------------------------------
void	RCKShaderCG::ReplayStates(int rcIndex, CKRasterizerContext *rc, PassStateCache &passStateCache, bool doReset)
{	
	GLCHECK();	
	if (passStateCache.m_CallCGSetPassState || (!UseStateCache))
	{
		if (doReset)
		{
			GLCHECK();
			cgResetPassState(m_CurrentActivePass[rcIndex][m_CurrentPassIndex]);
			GLCHECK();
		}
		else
		{
			GLCHECK();
			// clean the program cache, because we don't catch what programs are setup by the call
			for (int domain = CG_FIRST_DOMAIN; domain < CG_NUMBER_OF_DOMAINS; ++domain)
			{				
				m_ShaderManager->DeactivateProgram((CGdomain) domain);			
			}
			GLCHECK();
			//cgGLSetManageTextureParameters(cgGetEffectContext(cgGetTechniqueEffect(cgGetPassTechnique((m_CurrentActivePass[rcIndex][m_CurrentPassIndex])))), CG_FALSE);
			cgSetPassState(m_CurrentActivePass[rcIndex][m_CurrentPassIndex]);			
			// NB Nico V :
			// Silently discard any gl error from cg here ... 
			// In some cases (setup of a 3D texture after a 2D texture), the cg runtime fails here ...
			// (though we deactivated the sampler handling by cg through cgGLSetManageTextureParameters , it seem that is calls the GL texture function
			//  anyway ...)
			glGetError();
			/*
			GLenum err = glGetError();
			if (err != GL_NO_ERROR)
			{					
				char buf[512];
				sprintf(buf, "err = %x", err);
				OutputDebugString(buf);

				XASSERT(0);
			}
			*/
			GLCHECK();
		}
	}
	else
	{	
		GLCHECK();
		for (int domain = CG_FIRST_DOMAIN; domain < CG_NUMBER_OF_DOMAINS; ++domain)
		{
			if (!passStateCache.ProgramEnabled[domain])
			{				
				m_ShaderManager->DeactivateProgram((CGdomain) domain);
			}
		}
		
		for (XClassArray<CachedRenderStateBase *>::Iterator it = passStateCache.m_RenderStateCacheArray.Begin(); it != passStateCache.m_RenderStateCacheArray.End(); ++it)
		{						
			if (DumpAssgt)
			{									
				CGstate state = cgGetStateAssignmentState((*it)->StateAssignment);
				OutputDebugString(cgGetStateName(state));
				OutputDebugString(":");
				CGtype type = cgGetStateType(state);
				CGtype baseType = cgGetTypeBase(type);							
				switch(baseType)
				{
				case CG_BOOL:
				{					
					int valueCount;
					const CGbool *values = cgGetBoolStateAssignmentValues((*it)->StateAssignment, &valueCount);
					for (int v = 0; v < valueCount; ++v)
					{
						OutputDebugString(values[v] ? "true" : "false");
					}
				}
				break;
				case CG_FLOAT:
					{
						int valueCount;
						const float *values = cgGetFloatStateAssignmentValues((*it)->StateAssignment, &valueCount);
						for (int v = 0; v < valueCount; ++v)
						{
							char buf[128];
							sprintf(buf, "%f", values[v]);
							OutputDebugString(buf);
						}
					}
					break;
				case CG_INT:
				{					
					int valueCount;
					const int *values = cgGetIntStateAssignmentValues((*it)->StateAssignment, &valueCount);
					for (int v = 0; v < valueCount; ++v)
					{
						char buf[128];
						sprintf(buf, "%d", values[v]);
						OutputDebugString(buf);
				
					}
				}
				break;
				default:
					break;
				}
				OutputDebugString(" ");
				
				OutputDebugString("\n");								
			}			
			(*it)->Apply(rc, doReset);
		}
		m_ShaderManager->ClearModifiedRenderStates(); // We applied all render state already so, clear the state that were marked as 'dirty'
													  // TODO : better design for this ...		

		DumpStates(rc);
	}	
	GLCHECK();
}


//-----------------------------------------------------------------------------
void	RCKShaderCG::RecordEffectStates(CGeffect effect, ShaderDescriptorCG::ShaderCG *shaderCG, EffectStateCache &effectStateCache)
{	
	XASSERT(!effectStateCache.m_StateCacheRecorded);
	// update state cache	
	//
	for (CGtechnique tech = cgGetFirstTechnique(effect); tech; tech = cgGetNextTechnique(tech))
	{
		TechniqueStateCache tsc;		
		for (CGpass pass = cgGetFirstPass(tech); pass; pass = cgGetNextPass(pass))
		{
			PassStateCache psc;			
			for (int domainIndex = 0; domainIndex < CG_NUMBER_OF_DOMAINS; ++domainIndex)
			{
				psc.ProgramEnabled[domainIndex] = false;
			}
			psc.m_CallCGSetPassState = false;			
			psc.m_TextureStageBits = 0;			
			psc.m_LightPositionRenderState = NULL;
			psc.m_LightSpotDirectionRenderState = NULL;
			bool fragmentProgramFound = false;
			//
			XArray<CachedRenderStateBase *> cachedRenderStates;
			//
			for (CGstateassignment sa = cgGetFirstStateAssignment(pass); sa; sa = cgGetNextStateAssignment(sa))
			{				
				bool found = false;				
				CGstate state = cgGetStateAssignmentState(sa);				
				//
				CGtype type = cgGetStateType(state);
				CGtype baseType = cgGetTypeBase(type);
				int nrows, ncols;
				cgGetTypeSizes(type, &nrows, &ncols);				
				if (nrows <= 1) // 0 for programs ...
				{					
					switch(baseType)
					{
						//----------------------------------------------------------------------
						case CG_BOOL:
						{
							CachedRenderStateBool *sc = new CachedRenderStateBool;
							found = BuildStateAssignmentCache(m_ShaderManager,
															  sa,
															  *sc,
															  StateDescArrayBool,
															  sizeofarray(StateDescArrayBool)
															 );
							if (found)
							{
								psc.m_RenderStateCacheArray.PushBack(sc);
								cachedRenderStates.PushBack(sc);

								// If this is texture enabled, mark the corresponding texture stage as 'used' 
								// we don't record the texture assignemnent state, because they 
								// are handled explicitly elsewhere (by ParamMeaning_Sampler)
								if (sc->Callback == Texture1DEnable_CB ||
									sc->Callback == Texture2DEnable_CB ||
									sc->Callback == Texture3DEnable_CB ||
									sc->Callback == TextureCubeMapEnable_CB ||
									sc->Callback == TextureRectangleEnable_CB
								   )
								{																	
									psc.m_TextureStageBits |= (1 << cgGetStateAssignmentIndex(sa));
								}
							}
							else
							{
								delete sc;
							}
						}
						break;
						//----------------------------------------------------------------------
						case CG_INT:
						{
							CachedRenderStateInt *sc = new CachedRenderStateInt;
							found = BuildStateAssignmentCache(m_ShaderManager,
								                              sa,
								                              *sc,
								                              StateDescArrayInt,
								                              sizeofarray(StateDescArrayInt)								
								                             );
							if (found)
							{
								psc.m_RenderStateCacheArray.PushBack(sc);
								cachedRenderStates.PushBack(sc);								
							}
							else
							{
								delete sc;
							}
						}
						break;
						//----------------------------------------------------------------------
						case CG_FLOAT:
						{
							CachedRenderStateFloat *sc = new CachedRenderStateFloat;
							found = BuildStateAssignmentCache(m_ShaderManager,
								                              sa,
								                              *sc,
								                              StateDescArrayFloat,
								                              sizeofarray(StateDescArrayFloat)	
								                             );
							if (found)
							{
								psc.m_RenderStateCacheArray.PushBack(sc);
								cachedRenderStates.PushBack(sc);
								if (sc->Callback == LightPosition_CB)
								{
									psc.m_LightPositionRenderState = sc;
								}
								if (sc->Callback == LightSpotDirection_CB)
								{
									psc.m_LightSpotDirectionRenderState = sc;
								}

							}
							else
							{
								delete sc;
							}							
						}
						break;
						//----------------------------------------------------------------------
						case CG_PROGRAM_TYPE:
						{
							CGprogram prog = cgGetProgramStateAssignmentValue(sa);
							if (prog)
							{			
								CachedRenderStateProgram *sc = new CachedRenderStateProgram;
								found = BuildStateAssignmentCache(m_ShaderManager,
									                              sa,
									                              *sc,
									                              StateDescArrayProgram,
									                              sizeofarray(StateDescArrayProgram)
									                             );
								XASSERT(found);
								psc.m_RenderStateCacheArray.PushBack(sc);
								cachedRenderStates.PushBack(sc);
								psc.ProgramEnabled[cgGetProfileDomain(cgGetProgramProfile(prog))] = true;								
								if (cgGetProfileDomain(cgGetProgramProfile(prog)) == CG_FRAGMENT_DOMAIN)
								{									
									fragmentProgramFound = true;
								}								
							}
							else
							{
								cachedRenderStates.PushBack(NULL);
								found = true; // null assignment is valid, don't cancel the build of other states
							}
						}
						break;
						case CG_SAMPLER1D:
						case CG_SAMPLER2D:
						case CG_SAMPLER3D:
						case CG_SAMPLERRECT:
						case CG_SAMPLERCUBE:
						{							
							found = true;
							psc.m_TextureStageBits |= (1 << cgGetStateAssignmentIndex(sa));
							cachedRenderStates.PushBack(NULL);
						}
						break;
						default:
							//OutputDebugString(cgGetTypeString(baseType));
						break;
					}
				}				
				if (!found)
				{
					/*
					OutputDebugString("Unknown state : ");
					OutputDebugString(cgGetStateName(state));
					OutputDebugString("\n");
					OutputDebugString(cgGetTypeString(cgGetStateType(state)));
					OutputDebugString("\n");
					*/

					// Don't know this state ... we can't call CG default callback, so must 
					// do a full cgSetPassState as a callback
					psc.m_CallCGSetPassState = true;
				}						
			}			
			if (!fragmentProgramFound)
			{					
				/*
				if (this != m_ShaderManager->m_DefaultShader)
				{				
					// Fallback on cg runtime when no fragment program is found (don't no why, but incorrect 
					// material parameters on first frame else ... most of the time this won't be used, so a fallback is ok)
					psc.m_CallCGSetPassState = true;					
				}
				*/
			}			
			if (psc.m_CallCGSetPassState)
			{
				psc.m_LightPositionRenderState = NULL;
				psc.m_LightSpotDirectionRenderState = NULL;
				// We don't know all render states ... must fallback to cgSetPassState
				psc.Clear();
			}
			else
			{			
				// For each render states, see which parameters are needed to compute them				
				CGpass currPass = cgGetFirstPass(tech);
				int cachedRenderStateIndex = 0;				
				CGstateassignment sa = cgGetFirstStateAssignment(pass);
				while (sa)
				{
					if (cachedRenderStates[cachedRenderStateIndex])
					{					
						int numDependentParameters = cgGetNumDependentStateAssignmentParameters(sa);
						for (int paramIndex = 0; paramIndex < numDependentParameters; ++paramIndex)
						{
							CGparameter param = cgGetDependentStateAssignmentParameter(sa, paramIndex);
							ShaderDescriptorCG::ShaderCG::CGParamToMeaningMap::Iterator it = shaderCG->m_CGParamToMeaning.Find(param);
							if (it != shaderCG->m_CGParamToMeaning.End())
							{
								(*it)->m_DependentRenderStates.PushBack(cachedRenderStates[cachedRenderStateIndex]);
							}
						}												
					}
					sa = cgGetNextStateAssignment(sa);
					++cachedRenderStateIndex;
				}
				XASSERT(cachedRenderStateIndex == cachedRenderStates.Size());				
			}
			tsc.PushBack(psc);
		}
		effectStateCache.m_TechniquesStateCache.PushBack(tsc);
	}	
	//
	shaderCG->m_CGParamToMeaning.Clear(); // the hash map was only necessary for the build, get rid of it.
	//
	effectStateCache.m_StateCacheRecorded = true;
}


//-----------------------------------------------------------------------------
void	RCKShaderCG::BeginPass( CKDWORD Num, CKRenderContext* rc )
{
	GLCHECK();
	const int rcIndex = m_ShaderManager->_GetRenderContextIndex(rc);

	EffectStateCache &efsc = m_EffectStateCachePerContext[rcIndex];
	if (!efsc.m_StateCacheRecorded)
	{		
		RecordEffectStates(m_Effect[rcIndex], m_ShaderDescriptor[rcIndex], efsc);
	}	
	m_CurrentPassIndex = Num;
	int currentTechniqueIndex = m_CurrentTechniqueIndex[rcIndex];
	PassStateCache &psc = efsc.m_TechniquesStateCache[currentTechniqueIndex][m_CurrentPassIndex];
	ReplayStates(rcIndex, rc->GetRasterizerContext(), psc, false /* doReset */);
	// if this is a fixed fragment program, then unbound all unused texture stages
	if (!psc.ProgramEnabled[CG_FRAGMENT_DOMAIN])
	{
		m_ShaderManager->DisableTextureStages(rc->GetRasterizerContext(), psc.m_TextureStageBits);
	}
	GLCHECK();
}

//-----------------------------------------------------------------------------
void	RCKShaderCG::EndPass( CKRenderContext* rc )
{	
	GLCHECK();
	const int rcIndex = m_ShaderManager->_GetRenderContextIndex(rc);
	//
	EffectStateCache &efsc = m_EffectStateCachePerContext[rcIndex];
	XASSERT(efsc.m_StateCacheRecorded);
	//
	int currentTechniqueIndex = m_CurrentTechniqueIndex[rcIndex];
	PassStateCache &psc = efsc.m_TechniquesStateCache[currentTechniqueIndex][m_CurrentPassIndex];
	ReplayStates(rcIndex, rc->GetRasterizerContext(), psc, true /* doReset */);
	
	++ m_CurrentPassIndex; // Necessary to increase the pass index because some meaning setup
						   // happen before the call to BeginPass, and require the current pass
	if (m_CurrentPassIndex == m_CurrentPassCount)
	{
		m_CurrentPassIndex = 0; // reset for next shader invocation
	}
	m_ShaderManager->ClearModifiedRenderStates(); // for safety
	GLCHECK();
}


//-----------------------------------------------------------------------------
void	RCKShaderCG::CommitChanges( CKRenderContext* rc )
{	
	const int rcIndex = m_ShaderManager->_GetRenderContextIndex(rc);
	EffectStateCache &efsc = m_EffectStateCachePerContext[rcIndex];
	XASSERT(efsc.m_StateCacheRecorded);
	//
	int currentTechniqueIndex = m_CurrentTechniqueIndex[rcIndex];
	PassStateCache &psc = efsc.m_TechniquesStateCache[currentTechniqueIndex][m_CurrentPassIndex];
	if (psc.m_CallCGSetPassState || (!UseStateCache))
	{	
		// fallback when some render state are unknown (should use the optimized path instead of this most of the time)		
		cgSetPassState(m_CurrentActivePass[rcIndex][m_CurrentPassIndex]);
	}	
	else
	{	
		m_ShaderManager->FlushModifiedRenderStates(m_CurrentPassIndex, rc->GetRasterizerContext());		
		// if this is a fixed fragment program, then unbound all unused texture stages
		if (!psc.ProgramEnabled[CG_FRAGMENT_DOMAIN])
		{
			m_ShaderManager->DisableTextureStages(rc->GetRasterizerContext(), psc.m_TextureStageBits);
		}
	}
	GLCHECK();
}

//-----------------------------------------------------------------------------
void	RCKShaderCG::End( CKRenderContext* rc )
{
	GLCHECK();
}

//-----------------------------------------------------------------------------
void	RCKShaderCG::SetTechnique( const XString& iTechName )
{
	const int rcCount = m_Effect.Size();
	for( int rcIndex=0 ; rcIndex<rcCount ; ++rcIndex ) 
	{
		m_CurrentTechnique[rcIndex] = cgGetNamedTechnique( m_Effect[rcIndex], iTechName.CStr() );
		int techIndex = 0;
		CGtechnique currTech = cgGetFirstTechnique(m_Effect[rcIndex]);
		while (currTech != m_CurrentTechnique[rcIndex])
		{
			++ techIndex;
			currTech = cgGetNextTechnique(currTech);
			assert(currTech != NULL); // should find the technique inside the list ...
		}
		m_CurrentTechniqueIndex[rcIndex] = techIndex;
	}
//	int techIndex = -1;
//	if( !GetTechIndexByName( iTechName, techIndex ) ) return;
//
//	SetTechnique( techIndex );
}

//-----------------------------------------------------------------------------
void	RCKShaderCG::SetTechnique( int iTechIndex )
{
	//	if(m_CurrTechniqueIndex == iTechIndex)
	//		return; 
#pragma todo ("RCKShaderCG::SetTechnique : optimiser la selection de la technique -> remplir le tab de technique a la compilation ou le recup avec le shader descriptor si possible")
	m_CurrTechniqueIndex = iTechIndex;

	const int rcCount = m_Effect.Size();
	for( int rcIndex=0 ; rcIndex<rcCount ; ++rcIndex ){

		CGtechnique tech = cgGetFirstTechnique(m_Effect[rcIndex]);
		int techCount = 0;
		while (techCount < iTechIndex) {
			tech = cgGetNextTechnique(tech);
			if(!tech) break;
			++techCount;
		}
		assert(tech);
		m_CurrentTechnique[rcIndex] = tech;
		m_CurrentTechniqueIndex[rcIndex] = iTechIndex;
	}
}

//-----------------------------------------------------------------------------
int 
RCKShaderCG::GetTechniquesCount()	const
{
	//--- Same count for all render context
	if( !m_ShaderDescriptor.Size() ) return 0;
	return m_ShaderDescriptor[0]->GetTechMeanings().Size();
}

//-----------------------------------------------------------------------------
bool	
RCKShaderCG::GetTechIndexByName( const XString& iTechName, int& oPos ) const
{
	//--- Tech Name Should be the same for all Render Contexts
	if( !m_ShaderDescriptor.Size() ) return false;
	oPos = m_ShaderDescriptor[0]->GetTechIndexByName( iTechName );
	if( oPos == -1 ) return false;
	return true;
}

//-----------------------------------------------------------------------------
void 
RCKShaderCG::GetTechniqueInfo( int iTechIndex, TechniqueInfo& oTechInfo )	const
{
	if( !m_ShaderDescriptor.Size() ) return;
	XArray<ShaderDescriptorCG::TechMeaning*>& techMeanings = m_ShaderDescriptor[0]->GetTechMeanings();
	ShaderDescriptorCG::TechMeaning& techMeaning = *techMeanings[ iTechIndex ];
	oTechInfo.name =	XString(cgGetTechniqueName(techMeaning.m_TechDesc));
	oTechInfo.desc =	techMeaning.m_DescStr;
	oTechInfo.isValid =	techMeaning.m_Validated;
}

//-----------------------------------------------------------------------------
bool	RCKShaderCG::FindNextValidTechnique( int& ioTechIndex, XString* oTechName ) const
{
	if( !m_ShaderDescriptor.Size() ) return false;

	//--- Use Shader Descriptor of Render Context 0 (validation should be the same for all RC)
	ShaderDescriptorCG::ShaderCG& shaderDescriptor = *m_ShaderDescriptor[0];

	//--- Parse all technique from the given one
	TechniqueInfo techInfo;

	int techIndex = ioTechIndex;
	if( techIndex == -1 ) techIndex = 0;

	const int techCount = GetTechniquesCount();
	for( ; techIndex<techCount ; ++techIndex ){

		GetTechniqueInfo( techIndex, techInfo );
		if( techInfo.isValid ){

			ioTechIndex = techIndex;

			if( oTechName != NULL ) *oTechName = techInfo.name;

			return true;
		}
	}
	return false;
}

//-----------------------------------------------------------------------------
int				
RCKShaderCG::GetTechniqueEnumValue( const XString& iTechName ) const
{
	int techIndex = -1;
	if( !GetTechIndexByName( iTechName, techIndex ) ) return 0;
	return techIndex;
}

//-----------------------------------------------------------------------------
void
RCKShaderCG::GetTechniqueEnumString( int num, XString& oName ) const
{
	TechniqueInfo techInfo;
	GetTechniqueInfo( num, techInfo );

	oName = techInfo.name;
}

//-----------------------------------------------------------------------------
int		
RCKShaderCG::GetPassCount( int iTechIndex ) const
{
	if( (CKShader*)this == m_ShaderManager->GetDefaultShader() ) return 1;

	if( !m_ShaderDescriptor.Size() ) return 0;

	XArray<ShaderDescriptorCG::TechMeaning*>& techMeanings = m_ShaderDescriptor[0]->GetTechMeanings();
	ShaderDescriptorCG::TechMeaning& techMeaning = *techMeanings[ iTechIndex ];

	return techMeaning.m_Passes.Size();
}

//-----------------------------------------------------------------------------
void	
RCKShaderCG::GetPassInfo( int iTechIndex, int iPassIndex, PassInfo& oPassInfo ) const
{
	if( !m_ShaderDescriptor.Size() ) return;

	//--- Should be the same for RC0 than for other RC
	XArray<ShaderDescriptorCG::TechMeaning*>& techMeanings = m_ShaderDescriptor[0]->GetTechMeanings();
	ShaderDescriptorCG::TechMeaning& techMeaning = *techMeanings[ iTechIndex ];

	ShaderDescriptorCG::PassMeaning& passMeaning = *techMeaning.m_Passes[ iPassIndex ];
	oPassInfo.name = XString(cgGetPassName(passMeaning.m_PassDesc));
	oPassInfo.desc = passMeaning.m_DescStr;
}

//-----------------------------------------------------------------------------
bool	
RCKShaderCG::GetPassIndexByName( int iTechIndex, const char* iPassName, int& oPos ) const
{
	if( !m_ShaderDescriptor.Size() ) return false;

	//--- Should be the same for RC0 than for other RC
	XArray<ShaderDescriptorCG::TechMeaning*>& techMeanings = m_ShaderDescriptor[0]->GetTechMeanings();
	ShaderDescriptorCG::TechMeaning& techMeaning = *techMeanings[ iTechIndex ];

	//--- Find index of given technique
	int passIndex = techMeaning.GetPassIndexByName( iPassName );

	//--- Cannot find the given pass
	if( passIndex == -1 ) return false;

	oPos = passIndex;

	return true;
}

//-----------------------------------------------------------------------------
// Effect parameters feature
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// Execute Exposed Params Meanings 
void	RCKShaderCG::SetParameters(const XArray<CKParameterLocal*>& params)
{
	GLCHECK();
	CKRenderManager* rm = m_ShaderManager->m_Context->GetRenderManager();

	const int rcCount = m_Effect.Size();
	for( int rcIndex=0 ; rcIndex<rcCount ; ++rcIndex ){

		CKRenderContext* rc = m_ShaderManager->m_rcList[rcIndex];

		ShaderDescriptorCG::MeaningProcessingInfo 
			MPI( NULL, NULL, m_Effect[rcIndex], rc, m_ShaderDescriptor[rcIndex], NULL, m_CurrentTechniqueIndex[rcIndex], false /* per pass meaning */);

		for (int i = 0; i < params.Size(); ++i)
		{
			GLCHECK();
			CKParameterLocal*	param = params[i];

			ShaderDescriptorCG::ExposedParamMeaning* exposedParamMeaning = 
				m_ShaderManager->_GetRegisteredParamMeaning( param, rcIndex );

			if( !exposedParamMeaning ) continue;

			MPI.param = param;
			exposedParamMeaning->ProcessCallBack( MPI );
			GLCHECK();
		}
	}
	GLCHECK();
}

//-----------------------------------------------------------------------------
// Execute Params Meanings (non-exposed)
// called by SetValuesOfUsedAutomatics()
//
void RCKShaderCG::ExecuteMeanings( CK3dEntity* iEnt, CKMaterial* iMat, CKRenderContext* iRC )
{
	const int rcIndex = m_ShaderManager->_GetRenderContextIndex( iRC );
	ShaderDescriptorCG::MeaningProcessingInfo mpi( iEnt, iMat, m_Effect[rcIndex], iRC, m_ShaderDescriptor[rcIndex], NULL, m_CurrentTechniqueIndex[rcIndex], false /* per pass meaning */);
	m_ShaderDescriptor[rcIndex]->ExecuteMeanings( mpi );

	int currentTechniqueIndex = m_CurrentTechniqueIndex[rcIndex];
	EffectStateCache &efsc = m_EffectStateCachePerContext[rcIndex];
	if (efsc.m_TechniquesStateCache.Size() != 0)
	{	
		PassStateCache &psc = efsc.m_TechniquesStateCache[currentTechniqueIndex][m_CurrentPassIndex];

		if ((!psc.m_CallCGSetPassState) && UseStateCache)
		{	
			// the matrix of the object is setup prior to the call of that method by SetValueOfUsedAutomatics -> force to update light position & direction here at the next CommitChanges
			// (OpenGL stores light position & direction in eye space so the matrix of the object needs to be set before a
			//  call to glLight)
			// -> done twice with beginPass, but at least it works in all cases, because "ExecuteMeanings' is sometimes called
			//  before beginPass, sometime after ... maybe is it the real problem ...??
			if (psc.m_LightPositionRenderState)
			{
				m_ShaderManager->AddPassModifiedRenderState(m_CurrentPassIndex, psc.m_LightPositionRenderState);
			}
			if (psc.m_LightSpotDirectionRenderState)
			{
				m_ShaderManager->AddPassModifiedRenderState(m_CurrentPassIndex, psc.m_LightSpotDirectionRenderState);
			}
		}
	}
}

//-----------------------------------------------------------------------------
void RCKShaderCG::ExecutePerPassMeanings( CK3dEntity* iEnt, CKMaterial* iMat, CKRenderContext* iRC )
{
	const int rcIndex = m_ShaderManager->_GetRenderContextIndex( iRC );
	ShaderDescriptorCG::MeaningProcessingInfo mpi( iEnt, iMat, m_Effect[rcIndex], iRC, m_ShaderDescriptor[rcIndex], NULL, m_CurrentTechniqueIndex[rcIndex], true /* per pass meaning */ );
	m_ShaderDescriptor[rcIndex]->ExecutePerPassMeanings( mpi );
}

//-----------------------------------------------------------------------------
int RCKShaderCG::GetAutoParameterCount( CKRenderContext* rc )
{
	const int rcIndex = m_ShaderManager->_GetRenderContextIndex(rc);
	if( !m_ShaderDescriptor[rcIndex] ) return 0;

	return m_ShaderDescriptor[rcIndex]->GetParamMeanings().Size();
}

//-----------------------------------------------------------------------------
int RCKShaderCG::GetExposedParameterCount( CKRenderContext* rc )
{
	const int rcIndex = m_ShaderManager->_GetRenderContextIndex(rc);
	if( !m_ShaderDescriptor[rcIndex] ) return 0;

	return m_ShaderDescriptor[rcIndex]->GetExposedParamMeanings().Size();
}

//-----------------------------------------------------------------------------
void RCKShaderCG::GetAutoParameterInfo( int paramIndex, ParamInfo& paramInfo, CKRenderContext* rc )
{
	const int rcIndex = m_ShaderManager->_GetRenderContextIndex(rc);
	if( !m_ShaderDescriptor[rcIndex] ) return;

	XArray<ShaderDescriptorCG::ParamMeaning*>& paramMeanings 
		= m_ShaderDescriptor[rcIndex]->GetParamMeanings();
	paramInfo.name = XString(cgGetParameterName(paramMeanings[paramIndex]->m_ParamDesc));
}

//-----------------------------------------------------------------------------
void RCKShaderCG::GetExposedParameterInfo( int paramIndex, ParamInfo& paramInfo, CKRenderContext* rc )
{
	const int rcIndex = m_ShaderManager->_GetRenderContextIndex(rc);
	if( !m_ShaderDescriptor[rcIndex] ) return;

	XArray<ShaderDescriptorCG::ExposedParamMeaning*>& exposedParamMeanings 
		= m_ShaderDescriptor[rcIndex]->GetExposedParamMeanings();
	paramInfo.name = XString(cgGetParameterName(exposedParamMeanings[paramIndex]->m_ParamDesc));
	paramInfo.guid = exposedParamMeanings[paramIndex]->m_Guid;
}

//-----------------------------------------------------------------------------
bool RCKShaderCG::LinkParameters(int& CompID, XArray<CKParameterLocal*>& params, CKBOOL cleanup)
{
	//--- If comes from the same compilation, nothing to do.
	if( CompID == m_CompID ) return false;

	//--- Updates the compilation id.
	CompID = m_CompID;

	CKRenderManager* rm = m_ShaderManager->m_Context->GetRenderManager();

	const int rcCount = m_Effect.Size();
	for( int rcIndex=0 ; rcIndex<rcCount ; ++rcIndex ){

		if( !m_Effect[rcIndex] ) return false;

		//--- Set index of the CKParam* to the corresponding ExposedParamMeaning*,
		///// and remove CKParam* that doesn't appear anymore in the shader code.
		ParamInfo pInfo;
		int ckParamCount = params.Size();
		for( int ip=0; ip<ckParamCount ; ++ip )
		{
			CKParameterLocal* p = params[ip];
			if( !p ) continue;

			const char* name = params[ip]->GetName();

			ShaderDescriptorCG::ExposedParamMeaning* paramMeaning
				= m_ShaderDescriptor[rcIndex]->GetParamMeaningByName( name );

			//--- If parameter is found...
			if( paramMeaning ){

				CKGUID prevGUID = p->GetGUID();

				//--- If its guid has changed (for example because its annotation has changed)
				///// then change its type
				if( !paramMeaning->m_Guid.IsValid() || 
					prevGUID != paramMeaning->m_Guid )
				{
					p->SetGUID( paramMeaning->m_Guid );
				}
				//--- Kindly update UI for FLOATSLIDER because update UIMin and UIMax 
				///// may have changed in the shader code
				if( paramMeaning->m_Guid == CKPGUID_FLOATSLIDER ){

					float valueToKeep = *(float*)p->GetWriteDataPtr();

					ShaderDescriptorCG::MeaningProcessingInfo 
						mpi( NULL, NULL, m_Effect[rcIndex], NULL, NULL, p, m_CurrentTechniqueIndex[rcIndex], false /* per pass meanings */ );
					paramMeaning->CopyDefaultValueFromShaderToParamCB( mpi );

					//--- UIMin and UIMax have been change, but we don't want the Value 
					///// to change so restore the previous one
					*(float*)p->GetWriteDataPtr() = valueToKeep;
				}

				//--- Link the ExposedMeaning* this name-matching CKParam*
				m_ShaderManager->_RegisterExposedParameterMeaning( params[ip], paramMeaning, rcIndex );

			} else {

				//--- Destroy params which name does not match 
				///// any Exposed Meaning, and remove them from input list
				m_ShaderManager->m_Context->DestroyObject( p, CK_DESTROY_NONOTIFY );
				m_ShaderManager->_UnregisterExposedParameter( p );
				params.RemoveAt(ip);
				--ip;
				--ckParamCount;
			}
		}

		//--- Now parse all ExposedMeaning* and create new CKParam* 
		///// if there wasn't any CKParam* associated with the ExposedMeaning*
		XArray<ShaderDescriptorCG::ExposedParamMeaning*>& exposedMeanings = 
			m_ShaderDescriptor[rcIndex]->GetExposedParamMeanings();

		const int exposedMeaningCount = exposedMeanings.Size();
		for( int exposedMeaningIndex=0 ; exposedMeaningIndex<exposedMeaningCount ; ++exposedMeaningIndex ){

			ShaderDescriptorCG::ExposedParamMeaning* exposedMeaning 
				= exposedMeanings[exposedMeaningIndex];

			//--- Find one of the CKParam* that is already linked to this ExposedMeaning*
			bool found = false;
			ckParamCount = params.Size();
			for( int paramIndex=0 ; paramIndex<ckParamCount ; ++paramIndex )
			{
				CKParameterLocal* p = params[paramIndex];

				if( m_ShaderManager->_GetRegisteredParamMeaning( p, rcIndex ) == exposedMeaning )
				{ 
					found=true; 

					//--- Ensure parameter is located at the natural position
					if( paramIndex != exposedMeaningIndex ){

						//--- And if not, then move it to the desired position
						params.Move( &params[exposedMeaningIndex], &params[paramIndex] );
					}

					break; 
				}
			}

			//--- No CKParam* linked to the ExposedMeaning*, so create one
			if( !found ){

				//--- So let's create a new CKParameter
				CKParameterLocal* p = 
					m_ShaderManager->m_Context->CreateCKParameterLocal(
					(char*)cgGetParameterName(exposedMeaning->m_ParamDesc), exposedMeaning->m_Guid );

				//--- Insert it in the CKParameter array at the natural position if possible
				if( params.Size() > exposedMeaningIndex ){
					params.Insert( exposedMeaningIndex, p );
				} else {
					params.PushBack(p);
				}

				m_ShaderManager->_RegisterExposedParameterMeaning( p, exposedMeaning, rcIndex );

				//--- We must register the parameter for the others handles
				///// of all other render context, to make sure no other local param
				///// will be created (as we must have only 1 ckparam for all RCs)
				for( int otherRCIndex=0 ; otherRCIndex<rcCount ; ++otherRCIndex ){

					if( otherRCIndex==rcIndex ) continue;

					XArray<ShaderDescriptorCG::ExposedParamMeaning*>& exposedMeaningsOfOtherRC = 
						m_ShaderDescriptor[otherRCIndex]->GetExposedParamMeanings();

					ShaderDescriptorCG::ExposedParamMeaning* meaningOfOtherRC = 
						exposedMeaningsOfOtherRC[ exposedMeaningIndex ];

					m_ShaderManager->_RegisterExposedParameterMeaning( p, meaningOfOtherRC, otherRCIndex );
				}

				//--- While we are at it, tries to give the brand new parameter
				///// the same value as the one in the shader.
				///// Note: In principle, for the CopyDefaultValue callback we only need 
				///// to provide the FX and the CKParam
				ShaderDescriptorCG::MeaningProcessingInfo 
					mpi( NULL, NULL, m_Effect[rcIndex], NULL, NULL, p, m_CurrentTechniqueIndex[rcIndex], false/* per pass meanings */);

				exposedMeaning->CopyDefaultValueFromShaderToParamCB( mpi );
			}

		}
	}
	return true;
}

//-----------------------------------------------------------------------------
bool	
RCKShaderCG::LinkTechnique( int& CompID, const XString& iTechName, BOOL iFNVT, int& oTechIndex )
{
	//--- If comes from the same compilation, nothing to do.
	if( CompID == m_CompID ) return false;

	//--- Updates the compilation id.
	CompID = m_CompID;

	//--- Retrieves Technique index From Name
	if( !GetTechIndexByName( iTechName, oTechIndex ) ) return false;

	//--- Finds the next valid technique.
	if( iFNVT ){
		return FindNextValidTechnique( oTechIndex );
	}
	return true;
}


//-----------------------------------------------------------------------------
void RCKShaderCG::ClearStateCache()
{
	int contextCount = m_EffectStateCachePerContext.Size();
	for (int contextIndex = 0; contextIndex < contextCount; ++contextIndex)
	{
		EffectStateCache &esc = m_EffectStateCachePerContext[contextIndex];
		esc.m_StateCacheRecorded = false;		
		for (int techIndex = 0; techIndex < esc.m_TechniquesStateCache.Size(); ++techIndex)
		{
			TechniqueStateCache &tech = esc.m_TechniquesStateCache[techIndex];
			for (int passIndex = 0; passIndex < tech.Size(); ++passIndex)
			{
				PassStateCache &psc = tech[passIndex];
				for (int stateIndex = 0; stateIndex < psc.m_RenderStateCacheArray.Size(); ++stateIndex)
				{
					delete psc.m_RenderStateCacheArray[stateIndex];
				}
			}
		}
		esc.m_TechniquesStateCache.Clear();
	}
}

//-----------------------------------------------------------------------------
// Compiling
//-----------------------------------------------------------------------------
void	RCKShaderCG::Compile(CKContext* Context)
{
	XClassArray<XString>	output;
	m_ShaderManager->CompileShader(this, output);	
	ClearStateCache();
}

//-----------------------------------------------------------------------------
void RCKShaderCG::_AddRenderContextSlot()
{
	//--- Add a Effect slot
	m_Effect.PushBack( NULL );
	m_CurrentTechnique.PushBack( NULL );
	m_CurrentTechniqueIndex.PushBack(0);
	m_EffectStateCachePerContext.PushBack(EffectStateCache());
	passArray p;
	m_CurrentActivePass.PushBack(p);

	///// Also add a ShaderDescriptorCG slot
	ShaderDescriptorCG::ShaderCG* shaderDescriptorForThisRenderContext = new ShaderDescriptorCG::ShaderCG;
	m_ShaderDescriptor.PushBack( shaderDescriptorForThisRenderContext );
}

//-----------------------------------------------------------------------------
void RCKShaderCG::_RemoveRenderContextSlot( int iRCIndex )
{
	//--- Remove dxEffect for this rcIndex
	XArray<CGeffect>& dxEffectArray = m_Effect;
	dxEffectArray.RemoveAt( iRCIndex );

	//--- Remove also the ShaderDescriptorCG
	delete m_ShaderDescriptor[iRCIndex];
	m_ShaderDescriptor.RemoveAt( iRCIndex );
}

//-----------------------------------------------------------------------------
// Registering
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
CKSTRING	RCKShaderCG::GetClassName()
{
	return "Shader";
}

//-----------------------------------------------------------------------------
// Render state caches
//-----------------------------------------------------------------------------

template <class T> void ApplyState(CKRasterizerContext *rc,
								   XArray<T> &states,
								   const typename T::Type *(*cgGetSAValues)(CGstateassignment, int *),
								   bool doReset)
{	
	GLCHECK();
	for (XArray<T>::Iterator it = states.Begin(); it != states.End(); ++it)
	{		
		T &cachedState = *it;
		if (doReset)
		{
			GLCHECK();
			cachedState.Callback(rc, cachedState, cachedState.DefaultValue, true);
			GLCHECK();
		}
		else
		{
			if (!cachedState.NeedReeval)
			{
				GLCHECK();
				// value is static
				cachedState.Callback(rc, cachedState, cachedState.StaticValue, false);
				GLCHECK();
			}
			else
			{
				GLCHECK();
				// must ask cg to reevaluate value
				int valueCount;
				const T::Type *values = cgGetSAValues(cachedState.StateAssignment, &valueCount);
				if (numVals <= sizeofarray(cachedState.StaticValue))
				{
					for (int i = 0; i < numVals; ++i)
					{
						cachedState.StaticValue[i] = values[i];
					}
					cachedState.UseStaticValue = true;
				}
				cachedState.Callback(rc, cachedState, values, false);
				GLCHECK();
			}
		}
	}
	GLCHECK();
}

//-----------------------------------------------------------------------------------
void CachedRenderStateBool::Apply(CKRasterizerContext *rc, bool doReset) 
{ 
	if (doReset)
	{
		Callback(rc, *this, &DefaultValue[0], true);
	}
	else
	{	
		if (NeedReeval)
		{
			int valueCount;
			const CGbool *values = cgGetBoolStateAssignmentValues(StateAssignment, &valueCount);
			if (valueCount <= sizeofarray(StaticValue))
			{
				for (int i = 0; i < valueCount; ++i)
				{
					StaticValue[i] = values[i];
				}
				NeedReeval = false;			
			}
			else
			{
				// can't store value ... just pass through
				Callback(rc, *this, values, false);
				return;
			}
		}
		// callback for that state
		Callback(rc, *this, &StaticValue[0], false);
	}
}

//-----------------------------------------------------------------------------------
void CachedRenderStateInt::Apply(CKRasterizerContext *rc, bool doReset) 
{ 
	if (doReset)
	{
		Callback(rc, *this, &DefaultValue[0], true);
	}
	else
	{	
		if (NeedReeval)
		{
			int valueCount;
			const int *values = cgGetIntStateAssignmentValues(StateAssignment, &valueCount);
			if (valueCount <= sizeofarray(StaticValue))
			{
				for (int i = 0; i < valueCount; ++i)
				{
					StaticValue[i] = values[i];
				}
				NeedReeval = false;			
			}
			else
			{
				// can't store value ... just pass through
				Callback(rc, *this, values, false);
				return;
			}
		}
		// callback for that state
		Callback(rc, *this, &StaticValue[0], false);
	}
}

//-----------------------------------------------------------------------------------
void CachedRenderStateFloat::Apply(CKRasterizerContext *rc, bool doReset) 
{ 
	if (doReset)
	{
		Callback(rc, *this, &DefaultValue[0], true);
	}
	else
	{	
		if (NeedReeval)
		{
			int valueCount;
			const float *values = cgGetFloatStateAssignmentValues(StateAssignment, &valueCount);
			if (valueCount <= sizeofarray(StaticValue))
			{
				for (int i = 0; i < valueCount; ++i)
				{
					StaticValue[i] = values[i];
				}
				NeedReeval = false;			
			}
			else
			{
				// can't store value ... just pass through
				Callback(rc, *this, values, false);
				return;
			}
		}
		// callback for that state
		Callback(rc, *this, &StaticValue[0], false);
	}
}

//-----------------------------------------------------------------------------------
void CachedRenderStateProgram::Apply(CKRasterizerContext *rc, bool doReset) 
{ 
	if (doReset)
	{
		Callback(rc, *this, &DefaultValue[0], true);
	}
	else
	{	
		if (NeedReeval)
		{			
			CGprogram prog = cgGetProgramStateAssignmentValue(StateAssignment);
			StaticValue[0] = prog;			
		}
		// callback for that state
		Callback(rc, *this, &StaticValue[0], false);
	}
}
