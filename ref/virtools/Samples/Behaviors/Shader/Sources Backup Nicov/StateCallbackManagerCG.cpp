#include "stdafx.h"
#include "StateCallbackManagerCG.h"
#include "CKGL15Rasterizer.h"

/*
bool CGNoRenderState = false;

//-----------------------------------------------------------------------------
CKRenderContext* StateCallbackManagerCG::GetRenderContextFromCGContext(CGcontext cgContext)
{
	for (int contextIndex = 0; contextIndex < m_ContextArray.Size(); ++contextIndex)
	{
		if (m_ContextArray[contextIndex].m_CGContext == cgContext)
		{
			return m_ContextArray[contextIndex].m_RenderContext;
		}
	}
	return NULL;
}

//-----------------------------------------------------------------------------
void StateCallbackManagerCG::RegisterRenderContext(CKRenderContext* rc, CGcontext cgContext)
{
	XASSERT(rc);
	for (int contextIndex = 0; contextIndex < m_ContextArray.Size(); ++contextIndex)
	{
		XASSERT(m_ContextArray[contextIndex].m_RenderContext != rc); // registered twice !!
		XASSERT(m_ContextArray[contextIndex].m_CGContext != cgContext); // registered twice !!
	}
	ContextInfo ci;
	ci.m_CGContext = cgContext;
	ci.m_RenderContext = rc;
	m_ContextArray.PushBack(ci);
}

//-----------------------------------------------------------------------------
void StateCallbackManagerCG::UnregisterRenderContext(CKRenderContext* rc)
{
	for (int contextIndex = 0; contextIndex < m_ContextArray.Size(); ++contextIndex)
	{
		if (m_ContextArray[contextIndex].m_RenderContext == rc)
		{
			m_ContextArray.EraseAt(contextIndex);
			return;
		}
	}
	XASSERT(0); // this context was not registered !
}

//-----------------------------------------------------------------------------
void StateCallbackManagerCG::DeclareStateCallback(const char *stateName, CGstatecallback setCallback, CGstatecallback resetCallback)
{
	XASSERT(setCallback);
	XASSERT(resetCallback);
	XASSERT(!GetStateSetCallback(stateName)); // registered twice
	CallbackInfo cbi;	
	cbi.m_StateName = stateName;
	cbi.m_SetCallback = setCallback;
	cbi.m_ResetCallback = resetCallback;
	//
	m_CallbackArray.PushBack(cbi);
}

//-----------------------------------------------------------------------------
CGstatecallback StateCallbackManagerCG::GetStateSetCallback(const char *stateName)
{
	for (int cbIndex = 0; cbIndex < m_CallbackArray.Size(); ++ cbIndex)
	{
		if (strcmp(m_CallbackArray[cbIndex].m_StateName.CStr(), stateName) == 0)
		{
			return m_CallbackArray[cbIndex].m_SetCallback;
		}
	}
	return NULL;
}

//-----------------------------------------------------------------------------
CGstatecallback StateCallbackManagerCG::GetStateResetCallback(const char *stateName)
{
	for (int cbIndex = 0; cbIndex < m_CallbackArray.Size(); ++ cbIndex)
	{
		if (strcmp(m_CallbackArray[cbIndex].m_StateName.CStr(), stateName) == 0)
		{
			return m_CallbackArray[cbIndex].m_ResetCallback;
		}
	}
	return NULL;
}

//-----------------------------------------------------------------------------
void StateCallbackManagerCG::RegisterStateCallbacks(CGcontext context)
{	
	for (int cbIndex = 0; cbIndex < m_CallbackArray.Size(); ++ cbIndex)
	{
		//OutputDebugString(m_CallbackArray[cbIndex].m_StateName.CStr());
		CGstate state = cgGetNamedState(context, m_CallbackArray[cbIndex].m_StateName.CStr());
		XASSERT(state); // unknown state 
		cgSetStateCallbacks(state, m_CallbackArray[cbIndex].m_SetCallback, m_CallbackArray[cbIndex].m_ResetCallback, NULL);
	}
}

//-----------------------------------------------------------------------------
void StateCallbackManagerCG::UnregisterStateCallbacks(CGcontext context)
{	
	for (int cbIndex = 0; cbIndex < m_CallbackArray.Size(); ++ cbIndex)
	{
		OutputDebugString(m_CallbackArray[cbIndex].m_StateName.CStr());
		CGstate state = cgGetNamedState(context, m_CallbackArray[cbIndex].m_StateName.CStr());
		XASSERT(state); // unknown state 
		cgSetStateCallbacks(state, NULL, NULL, NULL);
	}
}



//-----------------------------------------------------------------------------
////////////////////////
// STATE REGISTRATION //
////////////////////////



DECLARE_GL_STATE_CALLBACK_FLOAT(FogDensity, VXRENDERSTATE_FOGDENSITY, 1.f)
DECLARE_GL_STATE_CALLBACK_FLOAT(FogStart, VXRENDERSTATE_FOGSTART, 0.f)
DECLARE_GL_STATE_CALLBACK_FLOAT(FogEnd, VXRENDERSTATE_FOGEND, 1.f)
DECLARE_GL_STATE_CALLBACK_FLOAT(PointSize, VXRENDERSTATE_POINTSIZE, 1.f)
DECLARE_GL_STATE_CALLBACK_FLOAT(PointSizeMin, VXRENDERSTATE_POINTSIZE_MIN, 1.f)
DECLARE_GL_STATE_CALLBACK_FLOAT(PointSizeMax, VXRENDERSTATE_POINTSIZE_MAX, 64.f)





Unknown state : LightEnable
Unknown state : LightAmbient
Unknown state : LightConstantAttenuation
Unknown state : LightLinearAttenuation
Unknown state : LightQuadraticAttenuation
Unknown state : LightDiffuse
Unknown state : LightSpecular
Unknown state : LightPosition
Unknown state : LightSpotDirection
Unknown state : MaterialAmbient
Unknown state : MaterialDiffuse
Unknown state : MaterialEmission
Unknown state : MaterialShininess
Unknown state : MaterialSpecular
Unknown state : LightModelAmbient
Unknown state : CullFaceEnable
Unknown state : FrontFace
Unknown state : FogMode
Unknown state : FogColor
Unknown state : MultisampleEnable
Unknown state : PointDistanceAttenuation
Unknown state : BlendFunc
Unknown state : BlendEquation
Unknown state : AlphaFunc
Unknown state : PolygonMode
Unknown state : PolygonOffset
Unknown state : ShadeModel
Unknown state : StencilFunc
Unknown state : StencilOp
Unknown state : FrontFace
Unknown state : AlphaRef
Unknown state : CullFaceEnable
Unknown state : BlendFunc
Unknown state : FrontFace
Unknown state : AlphaRef
Unknown state : CullFaceEnable
Unknown state : BlendFunc


//----------------------------------------------------------------------------------------
static CGbool SetProgramCB(CGstateassignment sa)
{
	static volatile bool noPrg = false;
	if (noPrg) return CG_TRUE;
	GLCHECK()
	CGprogram prog = cgGetProgramStateAssignmentValue(sa);
	if (prog)
	{	
		if (!cgGLIsProgramLoaded(prog))
		{		
			cgGLLoadProgram(prog);
		}
		static volatile bool setProgParams = false;
		if (setProgParams)
		{	
			cgSetPassProgramParameters(prog); // should be necessary for fp2 where parameters are not local to the shader
		}
		cgGLEnableProfile(cgGetProgramProfile(prog));
		cgGLBindProgram(prog);

		
	}
	GLCHECK()
	return CG_TRUE;
}
static CGbool ResetProgramCB(CGstateassignment sa)
{
	GLCHECK()
	static volatile bool resetProgParams = true;
	if (resetProgParams)
	{
		CGprogram prog = cgGetProgramStateAssignmentValue(sa);
		if (prog)
		{					
			cgGLUnbindProgram(cgGetProgramProfile(prog));		
			cgGLDisableProfile(cgGetProgramProfile(prog));
		}
	}
	GLCHECK()
	return CG_TRUE;
}
REGISTER_GL_STATE_CALLBACK(VertexProgram, SetProgramCB, ResetProgramCB)
REGISTER_GL_STATE_CALLBACK(FragmentProgram, SetProgramCB, ResetProgramCB)





/////////////////////////////////////////////////////////////////////////////////////////
// THE FOLLOWING CG STATE ARE NOT HANDLED YET / HAVE NO EQUIVALENT IN THE CACHE SYSTEM //
/////////////////////////////////////////////////////////////////////////////////////////

//AlphaFunc float2 // TODO : can't map directly to D3D (
//FogColor float4  // TODO : bind this state somehow, and other color states (encoded as a DWORD for D3D)
//AlphaRef float
//BlendOp int
//BlendEquation int
//BlendFunc int2
//BlendFuncSeparate int4
//BlendEquationSeparate int2
//BlendColor float4
//ClearColor float4
//ClearStencil int
//ClearDepth float
//ClipPlane float4
//ColorWriteEnable bool4
//ColorMask bool4
//ColorVertex bool
//ColorMaterial int2
//ColorMatrix float4x4
//ColorTransform float4x4
//CullFace int
//CullMode int
//DepthBounds float2
//DepthBias float
//DepthFunc int
//ZFunc int
//DepthRange float2
//FogDistanceMode int
//FogMode int
//FogTableMode int
//IndexedVertexBlendEnable bool
//FragmentEnvParameter float4
//FragmentLocalParameter float4
//FogCoordSrc int
//FogVertexMode int
//FrontFace int
//LightModelAmbient float4
//Ambient float4
//LightEnable bool // array
//LightAmbient float4
//LightConstantAttenuation float
//LightAttenuation0 float
//LightDiffuse float4
//LightLinearAttenuation float
//LightAttenuation1 float
//LightPosition float4
//LightQuadraticAttenuation float
//LightAttenuation2 float
//LightSpecular float4
//LightSpotCutoff float
//LightFalloff float
//LightSpotDirection float4
//LightDirection float4
//LightSpotExponent float
//LightPhi float
//LightRange float
//LightTheta float
//LightType int
//MultiSampleAntialias bool
//MultiSampleMask int
//PatchSegments float
//PointScale_A float
//PointScale_B float
//PointScale_C float
//PointScaleEnable bool
//RangeFogEnable bool
//TweenFactor float
//VertexBlend int
//AmbientMaterialSource int
//DiffuseMaterialSource int
//EmissiveMaterialSource int
//SpecularMaterialSource int
//LightModelColorControl int
//LineStipple int2 // can't use, first parameter is a repetition factor not found in D3D
//LineWidth float
//LogicOp int
//MaterialAmbient float4
//MaterialDiffuse float4
//MaterialEmission float4
//MaterialEmissive float4
//MaterialShininess float
//MaterialPower float
//MaterialSpecular float4
//ModelViewMatrix float4x4
//ModelViewTransform float4x4
//ViewTransform float4x4
//WorldTransform float4x4
//PointDistanceAttenuation float3 // NOT IMPLEMENTED (todo ...)
//PointFadeThresholdSize float
//PointSpriteCoordOrigin int
//PointSpriteCoordReplace bool
//PointSpriteRMode int
//PolygonMode int2
//FillMode int2
//LastPixel bool
//PolygonOffset float2
//ProjectionMatrix float4x4
//ProjectionTransform float4x4
//Scissor int4
//ShadeMode int
//SlopScaleDepthBias float
//StencilFunc int3
//StencilPass int
//StencilRef int // bind this somehow 
//StencilWriteMask int
//StencilZFail int
//TFactor int
//StencilOp int3 // TODO : bind this somehow..
//StencilFuncSeparate int4
//StencilMaskSeparate int2
//StencilOpSeparate int4
//TexGenSMode int
//TexGenSObjectPlane float4
//TexGenSEyePlane float4
//TexGenTMode int
//TexGenTObjectPlane float4
//TexGenTEyePlane float4
//TexGenRMode int
//TexGenRObjectPlane float4
//TexGenREyePlane float4
//TexGenQMode int
//TexGenQObjectPlane float4
//TexGenQEyePlane float4
//TextureEnvColor float4
//TextureEnvMode int
//Texture1D sampler1D
//Texture2D sampler2D
//Texture3D sampler3D
//TextureRectangle samplerRECT
//TextureCubeMap samplerCUBE
//Texture1DEnable bool
//Texture2DEnable bool
//Texture3DEnable bool
//TextureRectangleEnable bool
//TextureCubeMapEnable bool
//TextureTransform float4x4
//TextureMatrix float4x4
//VertexEnvParameter float4
//VertexLocalParameter float4
//AlphaTestEnable bool
//AutoNormalEnable bool
//ColorLogicOpEnable bool
//CullFaceEnable bool
//DepthBoundsEnable bool
//DepthClampEnable bool
//DepthTestEnable bool
//ZEnable bool
//DitherEnable bool
//FogEnable bool
//LightModelLocalViewerEnable bool
//LightModelTwoSideEnable bool
//LineStippleEnable bool
//LogicOpEnable bool
//MultisampleEnable bool
//PointSmoothEnable bool
//PointSpriteEnable bool
//PolygonOffsetFillEnable bool
//PolygonOffsetLineEnable bool
//PolygonOffsetPointEnable bool
//PolygonSmoothEnable bool
//PolygonStippleEnable bool
//RescaleNormalEnable bool
//SampleAlphaToCoverageEnable bool
//SampleAlphaToOneEnable bool
//SampleCoverageEnable bool
//ScissorTestEnable bool
//StencilTestEnable bool
//StencilEnable bool
//StencilTestTwoSideEnable bool
//StencilFail int
//TexGenSEnable bool
//TexGenTEnable bool
//TexGenREnable bool
//TexGenQEnable bool
//Wrap0 int
//Wrap1 int
//Wrap2 int
//Wrap3 int
//Wrap4 int
//Wrap5 int
//Wrap6 int
//Wrap7 int
//Wrap8 int
//Wrap9 int
//Wrap10 int
//Wrap11 int
//Wrap12 int
//Wrap13 int
//Wrap14 int
//Wrap15 int
//VertexProgram program
//FragmentProgram program
//VertexShader program
//PixelShader program
//AlphaOp int
//AlphaArg0 int
//AlphaArg1 int
//AlphaArg2 int
//ColorArg0 int
//ColorArg1 int
//ColorArg2 int
//ColorOp int
//BumpEnvLScale float
//BumpEnvLOffset float
//BumpEnvMat00 float
//BumpEnvMat01 float
//BumpEnvMat10 float
//BumpEnvMat11 float
//ResultArg int
//TexCoordIndex int
//TextureTransformFlags int

*/