/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//              ShadowMapCaster & ShadowMapProjector, based on ShadowCaster code
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"
#include "CKRasterizer.h"
#include "RCKRenderManager.h"
#include <float.h>

#ifndef NO_SHADER

// Input parameters
enum
{	
	InParamLight = 0,
	InParamShadowMapFormat,
	InParamShadowMapSize,
	InParamTapCount,
	InParamAttenuationMode,
	InParamDirectionalAttenuationStart,
	InParamDirectionalAttenuationEnd,
	InParamDepthBias,	
	InParamNearPlaneClipDist,
	InParamPerTriangleSelection,
	InParamRenderBackface,
	InParamShadowColor,
	InParamLitShadows,
	InParamShadowLightingFactor,
	InParamFallbackPolicy	
};

// Settings
enum
{
	// parameter 0 is the ShadowMapCasterStruct object		
	SettingShadowMapRenderTechniqueOverride = 1,
	SettingShadowMapReceiveTechniqueOverride,	
	SettingDisplayShadowCasterRenderFrustum,
	SettingShadowCasterRenderFrustumColor,
	SettingDisplayShadowCasterClippingFrustum,
	SettingShadowCasterClippingFrustumColor,
	SettingMaxPerspectiveFOV
};


struct ShadowMapCasterStruct
{
	CKCamera*		       m_Camera;					// The camera gives the viewpoint from which geometry is rendered into the shadow map
	CKTexture*	           m_ShadowMap;					// The shadow map, or possibly a projected texture
	CKTexture*	           m_ShadowMapFetch4;			// Additionnal texture to fetch 4 fragment at once (for fast filtering in the shader)
	//
	CKMaterial*	           m_RenderShadowMapMaterial;   // Overriding material used when rendering a projected texture (object silhouette)
	//
	CKMaterial*	           m_ShadowReceiveMaterial;     // Material applied to shadow receiver (as an additionnal channel)	
	CKMaterial*	           m_LitShadowReceiveMaterial;  // The same with 'lit' shadows 	
	//
	int			           m_ReceiverAttribute;        // "Shadow Caster Receiver" attribute
	VXSHADOWMAP_FORMAT     m_ShadowMapFormat;          // Format of shadow map
	VxMatrix		       m_ProjectionMatrix;
	VxMatrix		       m_ViewMatrix;
	//
	XArray<CKBOOL>		   m_ComputedVertices;         // Vertices that have been already computed when filling vertex colors using the CPU	
	//
	VxVector4			   m_WBufferScaleBias;
	//		
	XArray<CKBOOL>		   m_UsedChannels;
	XArray<CKVINDEX>	   m_ChannelIndices;          //Temp array to compute receiving triangle, keep here to avoid realloc
	//
	XString				   m_ShadowReceiveTechOverride;
};

struct ShadowTechnique
{
	VXSHADOWMAP_FORMAT   m_ShadowFormat;
	int                  m_TapCount;
	bool			     m_Filtered;
};





CKObjectDeclaration		*FillBehaviorShadowMapCasterDecl();
static CKERROR					CreateShadowMapCasterProto(CKBehaviorPrototype **);
static CKERROR					CreateShadowMapProjectorProto(CKBehaviorPrototype **);
static int						ShadowMapCaster(const CKBehaviorContext& behcontext);
static int						ShadowMapProjector(const CKBehaviorContext& behcontext);
static CKERROR					ShadowMapCallBackObject(const CKBehaviorContext& behcontext);
static void                     GetBBWantedShadowTechnique(CKBehavior& beh, ShadowTechnique &shTech);
static CKBOOL                   GetShadowTechnique(CKRasterizerDriver         &driver, 
									   const ShadowTechnique      &wantedTechnique,
									   ShadowTechnique            &actualTechnique,
									   VX_PIXELFORMAT             &actualPixelFormat,
									   VXSHADOWMAP_FALLBACKPOLICY fbPolicy);
static CKTexture               *CreateShadowTexture(const CKBehaviorContext& behcontext, 
													VXSHADOWMAP_FORMAT &shActualFormat);
static void UpdateShadowChannelCoverage(ShadowMapCasterStruct* tss, 
										 CKMesh* mesh,
										 const VxMatrix& worldMatrix,
										 int matIndex, 
										 int channel,
										 CKBOOL perTriangleSelection,							     
										 const CKDWORD* VtxFlags);
							

CKObjectDeclaration *FillBehaviorShadowMapCasterDecl()
{
	CKObjectDeclaration *od = CreateCKObjectDeclaration("ShadowMapCaster"); 
	od->SetDescription("Projects a shadow of the target object using shadow map for self shadowing."); 
	od->SetType( CKDLL_BEHAVIORPROTOTYPE);
	od->SetGuid(CKGUID(0x5ed3630a, 0x1bc37a2c));
	od->SetAuthorGuid(VIRTOOLS_GUID);
	od->SetAuthorName("Virtools");
	od->SetVersion(0x00010000);
	od->SetCreationFunction(CreateShadowMapCasterProto);
	od->SetCompatibleClassId(CKCID_3DENTITY);
	od->SetCategory("Visuals/Shadows");
	return od;
}

CKObjectDeclaration *FillBehaviorShadowMapProjectorDecl()
{
	CKObjectDeclaration *od = CreateCKObjectDeclaration("ShadowMapProjector");
	od->SetDescription("Compute the shadow map as seen by the target parallel or point light and project onto objects tagged as 'shadow receivers'"); 
	od->SetType( CKDLL_BEHAVIORPROTOTYPE);
	od->SetGuid(CKGUID(0x7b865592, 0x7cc375e4));
	od->SetAuthorGuid(VIRTOOLS_GUID);
	od->SetAuthorName("Virtools");
	od->SetVersion(0x00010000);
	od->SetCreationFunction(CreateShadowMapProjectorProto);
	od->SetCompatibleClassId(CKCID_LIGHT);
	od->SetCategory("Visuals/Shadows");
	return od;
}

static void CreateShadowMapBBPins(CKBehaviorPrototype *proto, CKBOOL isProjector)
{
	proto->DeclareInput("On");
	proto->DeclareInput("Off");  
	proto->DeclareOutput("Exit On");
	proto->DeclareOutput("Exit Off");
	proto->DeclareOutput("Unsupported Format");
	// Input parameters
	proto->DeclareInParameter("Light", CKPGUID_LIGHT);  
	//	
	proto->DeclareInParameter("Shadow Map Format", CKPGUID_SHADOWMAPFORMAT, "24 bits Hardware Shadow Map" );  
	proto->DeclareInParameter("Shadow Map Size", CKPGUID_INT,"256");
	proto->DeclareInParameter("Tap Count", CKPGUID_SHADOWMAPTAPCOUNT,"1 Tap");
	proto->DeclareInParameter("Attenuation Mode", CKPGUID_SHADOWMAPATTENUATIONMODE,"Light Factors");
	proto->DeclareInParameter("Directional Attenuation Start", CKPGUID_FLOAT,"0");
	proto->DeclareInParameter("Directional Attenuation End", CKPGUID_FLOAT,"100");  
	proto->DeclareInParameter("Depth Bias", CKPGUID_FLOAT, "0.001");	
	proto->DeclareInParameter("Near Plane Clip Dist", CKPGUID_FLOAT, "1"); // same dist than default camera here
	proto->DeclareInParameter("Per Triangle Selection", CKPGUID_BOOL, "TRUE");
	proto->DeclareInParameter("Render Backface", CKPGUID_BOOL, "FALSE");
	proto->DeclareInParameter("Shadow Color", CKPGUID_COLOR, "0,0,0,255");
	proto->DeclareInParameter("Lit Shadows", CKPGUID_BOOL, "TRUE");
	proto->DeclareInParameter("Shadow Lighting Factor", CKPGUID_FLOAT, "1.0f");
	proto->DeclareInParameter("Fallback Policy", CKPGUID_SHADOWMAPFALLBACKPOLICY, "Prefer Filtering");
	proto->DeclareOutParameter("Shadow Map", CKPGUID_TEXTURE);
	proto->DeclareOutParameter("Fetch4 Shadow Map", CKPGUID_TEXTURE);
	proto->DeclareLocalParameter(NULL, CKPGUID_VOIDBUF );
	proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);  
	proto->SetBehaviorFlags(CKBEHAVIOR_TARGETABLE);
	// Settings
	proto->DeclareSetting("Display Shadow Receiving Geometry With Debug Material", CKPGUID_BOOL, "FALSE");					
	proto->DeclareSetting("Shadow Map Render Technique Override", CKPGUID_STRING, "ShadowMapRender");
	proto->DeclareSetting("Shadow Map Receive Technique Override", CKPGUID_STRING, "ShadowMapReceive");
	proto->DeclareSetting("Display Shadow Caster Render Frustum", CKPGUID_BOOL, "FALSE");
	proto->DeclareSetting("Shadow Caster Render Frustum Color", CKPGUID_COLOR, "255,255,255,255");
	proto->DeclareSetting("Display Shadow Caster Clipping Frustum", CKPGUID_BOOL, "FALSE");
	proto->DeclareSetting("Shadow Caster Clipping Frustum Color", CKPGUID_COLOR, "255,0,0,255");
	if (!isProjector)
	{
		proto->DeclareSetting("Max Perspective FOV", CKPGUID_FLOAT, "120");
	}
}

CKERROR CreateShadowMapCasterProto(CKBehaviorPrototype **pproto)
{
  CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("ShadowMapCaster");
  if(!proto) return CKERR_OUTOFMEMORY;
  //
  CreateShadowMapBBPins(proto, FALSE /* isProjector */);
  proto->SetFunction(ShadowMapCaster);
  proto->SetBehaviorCallbackFct(ShadowMapCallBackObject);
  //
  *pproto = proto;
  return CK_OK;  
}

CKERROR CreateShadowMapProjectorProto(CKBehaviorPrototype **pproto)
{
	CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("ShadowMapProjector");
	if(!proto) return CKERR_OUTOFMEMORY;
	//
	CreateShadowMapBBPins(proto, TRUE /* isProjector */);
	proto->SetFunction(ShadowMapProjector);
	proto->SetBehaviorCallbackFct(ShadowMapCallBackObject);
	//
	*pproto = proto;
	return CK_OK;  
}

static CKDWORD GetTapCount(CKBehavior& beh)
{
	CKDWORD tapCountEnum = VXSHADOWMAP_1TAP;
	CKDWORD tapCount = 1;
	beh.GetInputParameterValue(InParamTapCount, &tapCountEnum);
	switch (tapCountEnum)
	{
		case VXSHADOWMAP_1TAP: tapCount = 1; break;
		case VXSHADOWMAP_5TAPS: tapCount = 5; break;
		case VXSHADOWMAP_9TAPS: tapCount = 9; break;
		case VXSHADOWMAP_13TAPS: tapCount = 13; break;
	};
	return tapCount;
}


static void RemoveMeshShadowChannels(ShadowMapCasterStruct* tss, CKMesh* mesh)
{
	mesh->RemoveChannel(tss->m_ShadowReceiveMaterial->GetMaterialShader());	
	mesh->RemoveChannel(tss->m_LitShadowReceiveMaterial->GetMaterialShader());
}		

static void RemoveReceiverShadowChannels(ShadowMapCasterStruct* tss, CKContext* ctx)
{
	CKAttributeManager* attman = ctx->GetAttributeManager();
	const XObjectPointerArray oArray = attman->GetAttributeListPtr(tss->m_ReceiverAttribute);
	for (CKObject** it = oArray.Begin(); it != oArray.End(); ++it) 
	{
		CK3dEntity* o = (CK3dEntity*)*it;
		if(!o) continue;			
		CKMesh* mesh = o->GetCurrentMesh();
		if(!mesh) continue;			
		RemoveMeshShadowChannels(tss, mesh);
	}
}

static void HierarchicalRendering(CK3dEntity* ent, CKRenderContext* dev, ShadowMapCasterStruct* tss)
{	
	if (ent->IsHierarchicallyHide()) return;	
  	if (ent->IsVisible()) 
	{										
		CKMesh* mesh = ent->GetCurrentMesh();
		if( mesh && mesh->IsVisible() )
		{			
			const int matCount = mesh->GetMaterialCount();
			CKBOOL transparent = FALSE;
			for(int matIndex = 0 ; matIndex < matCount ; ++matIndex)
			{
				if (mesh->GetMaterial(matIndex)->AlphaBlendEnabled())
				{
					transparent = TRUE;
					break;
				}									
			}
			if (!transparent)
			{
				ent->Render(dev,0);
			}
		}		
	}
	// rendering the children
	for (int i=0; i<ent->GetChildrenCount(); ++i) 
	{
		HierarchicalRendering(ent->GetChild(i),dev,tss);
	} 
}


// 
static CKBOOL EncompassShadowCasterInCam(CKCamera* cam,
									   const CKBehaviorContext& behcontext,									   
									   CK3dEntity* ent,									   
									   CKLight* light,
									   float &rightExtent,
									   float &topExtent
									  )
{	
	// not a projector -> we setup the camera ourselves from the light to fit the shadow caster extent
	const VxBbox& entBox = ent->GetHierarchicalBox();
	VxVector boxCenter = entBox.GetCenter();		
	VxVector lightpos;
	if (lightpos == boxCenter) return FALSE;
	light->GetPosition(&lightpos);
	if (!light->IsActiveInCurrentScene()) return FALSE;
	// Out of range ?
	if (light->GetType() != VX_LIGHTDIREC)
	{	
		float distance = Magnitude(lightpos - boxCenter);
		// If out of light influence ...
		if (distance >= (light->GetRange() + Magnitude(entBox.GetHalfSize())) )
		{			
			rightExtent = topExtent = 0.f;
			return FALSE;
		}
	}
	
	// Translate or rotate cam so that it sees the shadow caster bbox center at its own center
	if (light->GetType() == VX_LIGHTDIREC)
	{					
		VxVector boxCenterInCam;
		cam->SetWorldMatrix(light->GetWorldMatrix());
		Vx3DMultiplyMatrixVector(&boxCenterInCam, cam->GetInverseWorldMatrix(), &boxCenter);
		cam->Translate(boxCenterInCam.x, boxCenterInCam.y, 0.f, cam);		
	}
	else
	{
		// Look at shadow caster center
		cam->SetPosition(&lightpos);
		cam->LookAt(&boxCenter);
	}


	const VxMatrix& invcam = cam->GetInverseWorldMatrix();
	VxVector pts[8];
	entBox.TransformTo(pts,invcam);

	VxVector tcenter;
	Vx3DMultiplyMatrixVector(&tcenter, invcam, &boxCenter);


	// we find the maxima of the transformed points
	float minx=pts[0].x,maxx=pts[0].x,miny=pts[0].y,maxy=pts[0].y,maxz=pts[0].z;
	float minz=pts[0].z;
	for(int i=1;i<8;i++) {
		if(pts[i].x < minx) minx = pts[i].x;
		else if(pts[i].x > maxx) maxx = pts[i].x;
		if(pts[i].y < miny) miny = pts[i].y;
		else if(pts[i].y > maxy) maxy = pts[i].y;
		if(pts[i].z < minz) minz = pts[i].z;
		else if(pts[i].z > maxz) maxz = pts[i].z;
	}

	rightExtent = XMax(fabsf(minx), fabsf(maxx));
	topExtent = XMax(fabsf(miny), fabsf(maxy));

	float nearPlane = 1.f;	
	behcontext.Behavior->GetInputParameterValue(InParamNearPlaneClipDist, &nearPlane);

	float extent = XMax(rightExtent, topExtent);	


	cam->SetAspectRatio(1, 1);

	float frontPlaneEpsilon = 0.001f;

	float deltaZ = 0.f;
	if ((minz - frontPlaneEpsilon) < nearPlane)
	{
		deltaZ = (minz - frontPlaneEpsilon) - nearPlane;
		cam->Translate(0, 0, deltaZ, cam);
		maxz -= deltaZ;
		minz -= deltaZ;
	}

	if (light->GetType() == VX_LIGHTDIREC)
	{			
		cam->SetProjectionType(CK_ORTHOGRAPHICPROJECTION);
		cam->SetOrthographicZoom(extent != 0.f ? 1.f / extent : 0.01f);					
		//						
		/*
		if (minz < 0.01f) minz = 0.01f;
		if (maxz > 10000.0f) maxz = 10000.0f;
		*/
		cam->SetFrontPlane(minz - frontPlaneEpsilon);
		cam->SetBackPlane(maxz);
	}
	else
	{
		

		// perspective case
		cam->SetProjectionType(CK_PERSPECTIVEPROJECTION);		
		// 		
		float maxFov = 120.f;
		behcontext.Behavior->GetLocalParameterValue(SettingMaxPerspectiveFOV, &maxFov);
		XThreshold(maxFov, 5.f, 175.f);
		float maxFovTan = tanf(0.5f * PI * maxFov / 180.f);
		
		// Note : to compute the needed fov, must compute the 2D extent by projecting points (at this point we are sure the object
		// is in front of the camera)
		float actualFovTan = 0.f;		
		//
		for (int i = 0; i < 8; ++i)
		{
			pts[i].z -= deltaZ;
			actualFovTan = XMax(fabsf(pts[i].x / pts[i].z), actualFovTan);
			actualFovTan = XMax(fabsf(pts[i].y / pts[i].z), actualFovTan);
		}
		//
		
		if (actualFovTan > maxFovTan)
		{			
			deltaZ = 0.f;
			for (int i = 0; i < 8; ++i)
			{
				deltaZ = XMax(fabsf(pts[i].x / maxFovTan) - pts[i].z, deltaZ);
				deltaZ = XMax(fabsf(pts[i].y / maxFovTan) - pts[i].z, deltaZ);				
			}			
			cam->Translate(0, 0, - deltaZ, cam);
			maxz += deltaZ;
			minz += deltaZ;
			actualFovTan = maxFovTan;
		}

		cam->SetFov(2.f * atanf(actualFovTan));

		// Setup the front & back plane to match the box 
		// of the object we are rendering (for best precision)
		cam->SetFrontPlane(minz);
		cam->SetBackPlane(maxz);		
	}
	return TRUE;
}



static void DisplayCamFru(CKRenderManager* rm, CKCamera *cam, const VxColor &fruColor)
{	
	if (cam->GetFrontPlane() > cam->GetBackPlane()) return;
	int aw, ah;
	cam->GetAspectRatio(aw, ah);
	float aspectRatio = ah != 0 ? (float) aw / ah : 0.f;
	if (cam->GetProjectionType() == CK_PERSPECTIVEPROJECTION)
	{	
		
		VxFrustum fru(VxVector::axis0(),VxVector::axisX(),VxVector::axisY(),VxVector::axisZ(), cam->GetFrontPlane(), cam->GetBackPlane(), cam->GetFov(), aspectRatio);		
		rm->RegisterFrustum(fru, fruColor.GetRGBA(), 0.f, &cam->GetWorldMatrix());
	}
	else
	{
		float zoom = cam->GetOrthographicZoom();		
		float extent = zoom != 0.f ? 1.f / zoom : 0.f;
		float invAR = aspectRatio != 0.f ? 1.f / aspectRatio : 0.f;		
		VxBbox bb;
		bb.SetCorners(VxVector(-extent, -extent * invAR, cam->GetFrontPlane()),
			          VxVector(extent, extent * invAR, cam->GetBackPlane()));
		rm->RegisterAABB(bb, fruColor.GetRGBA(), 0.f, &cam->GetWorldMatrix());
	}
}


static void FillQuadUVVertex( VxDrawPrimitiveData& dpdata, float x, float y, float u, float v)	
{	
	*dpdata.Positions++	= VxVector4(x, y, 0.5f, 1);
	*dpdata.TexCoord++	= VxUV(u, v);	
}


static void DrawUVQuad(CKRenderContext* rc, float offsetU, float offsetV)
{
	const DWORD	DPF = CKRST_DP_TRANSFORM | CKRST_DP_STAGES0;
	VxDrawPrimitiveData* dpdata = rc->GetDrawPrimitiveStructure((CKRST_DPFLAGS)DPF, 4);
	VxDrawPrimitiveData dpdataTmp;
	memcpy( &dpdataTmp, dpdata, sizeof(VxDrawPrimitiveData) );
	FillQuadUVVertex(dpdataTmp, -1.f, -1.f, offsetU, 1.f + offsetV);
	FillQuadUVVertex(dpdataTmp, -1.f, 1.f, offsetU, offsetV);
	FillQuadUVVertex(dpdataTmp, 1.f, -1.f, 1.f + offsetU, 1.f + offsetV);
	FillQuadUVVertex(dpdataTmp, 1.f, 1.f, 1.f + offsetU, offsetV);		
	rc->DrawPrimitive( VX_TRIANGLESTRIP, (WORD*)NULL, 0, dpdata );
}

static CKBOOL RenderObjectsToTexture(ShadowMapCasterStruct* tss,
									 const CKBehaviorContext& behcontext,
									 CKBOOL isProjector,									
									 CK3dEntity* ent,
									 CKRenderContext* rc,
									 CKLight* light,
									 float &rightExtent,
									 float &topExtent
									)									
{	
	CKContext* ctx	= behcontext.Context;
	CKShaderManager* shaderManager = (CKShaderManager*) ctx->GetManagerByGuid(ShaderManagerGUID);
	CKShader* shShader = shaderManager ? shaderManager->GetShadowShader() : NULL;
	if (!shShader) return FALSE;
	
	CKTexture* tex = tss->m_ShadowMap;	
	CKCamera* cam= tss->m_Camera;

	
	// Backup old background values
	CKMaterial *BackgroundMat	 = rc->GetBackgroundMaterial();
	CKCamera* oldcam             = rc->GetAttachedCamera(); // we store the old camera
	CKTexture *oldtex            = BackgroundMat->GetTexture(); //we store the old texture
	VxColor oldcol               = BackgroundMat->GetDiffuse();

	CKBOOL render = TRUE;

	// We set the background color (black here, because we modulate with inv src color ...)	
	BackgroundMat->SetTexture(NULL);	
		

	if (!isProjector)
	{	
		render = EncompassShadowCasterInCam(cam, behcontext, ent, light, rightExtent, topExtent);
		CKBOOL	displayFru = FALSE;
		behcontext.Behavior->GetLocalParameterValue(SettingDisplayShadowCasterRenderFrustum, &displayFru);
		if (render && displayFru)
		{
			VxColor fruColor(1.f, 1.f, 1.f, 1.f);
			behcontext.Behavior->GetLocalParameterValue(SettingShadowCasterRenderFrustumColor, &fruColor);
			DisplayCamFru(ctx->GetRenderManager(), cam, fruColor);
		}
	}
	else
	{
		float extent = cam->GetOrthographicZoom();
		rightExtent = topExtent = (extent != 0.f ? 1.f / extent : 0.f); 
	}

	if (tss->m_ShadowMapFormat == VXSHADOWMAP_FLOAT32WBUFFER || tss->m_ShadowMapFormat == VXSHADOWMAP_FLOAT16WBUFFER)
	{
		float scale = (cam->GetFrontPlane() != cam->GetBackPlane()) ? 1.f / (cam->GetBackPlane() - cam->GetFrontPlane())  : 0.f;
		float bias = - scale * cam->GetFrontPlane();
		tss->m_WBufferScaleBias.Set(scale, bias, 0.f, 0.f);
	}
	

 	rc->AttachViewpointToCamera(cam);
	if (tex && !tex->IsInVideoMemory())
	{
		// nicov : Force to create render target with the good format (SetRenderTarget only support backbuffer format if 
		// texture does not exist in the rasterizer yet ... should extend CKRasterizerContext::SetTextureTarget
		// to either have the format as a param, or operate directly on a CKTexture object to get the desired format)
		tex->SystemToVideoMemory(rc);
	}
	BOOL srt = tex ? rc->SetRenderTarget(tex) : FALSE;
  	if (srt) 
	{
		behcontext.Behavior->SetOutputParameterObject(0, tex);
		// We prepare the cameras
		DWORD RenderOptions = CK_RENDER_SKIPTRANSPARENT;
		/*rc->GetCurrentRenderOptions();
		RenderOptions &= ~(CK_RENDER_USECAMERARATIO|CK_RENDER_DOBACKTOFRONT);	
		RenderOptions |= CK_RENDER_SKIPTRANSPARENT;*/
		
		bool hwShadowMap = (tss->m_ShadowMapFormat == VXSHADOWMAP_HWSHADOWMAP24S8 || tss->m_ShadowMapFormat == VXSHADOWMAP_HWSHADOWMAP16);		 		
		if (hwShadowMap)
		{						
			// do not clear color part for hw shadow map (we disable color writes anyway ...)
			rc->Clear((CK_RENDER_FLAGS)(CK_RENDER_CLEARZ|
				                        (tss->m_ShadowMapFormat == VXSHADOWMAP_HWSHADOWMAP24S8 ? CK_RENDER_CLEARSTENCIL : 0)|
				                        CK_RENDER_CLEARVIEWPORT));
		}
		else
		{						
			// this is a float buffer -> set the z-buffer value to 1.f for back plane			
			BackgroundMat->SetDiffuse(VxColor(1.f, 1.f, 1.f, 1.f));
			// we Clear the back buffer
			rc->Clear((CK_RENDER_FLAGS)(CK_RENDER_CLEARBACK|CK_RENDER_CLEARZ|CK_RENDER_CLEARSTENCIL|CK_RENDER_CLEARVIEWPORT));
		}
				

		// Saving Matrix
		VxMatrix oldViewMat		= rc->GetViewTransformationMatrix();
		VxMatrix oldProjMat		= rc->GetProjectionTransformationMatrix();
		VxMatrix oldWordMatrix	= rc->GetWorldTransformationMatrix();

		if (render) 
		{
			rc->SetState(VXRENDERSTATE_SCISSORTESTENABLE, 1);
			CKRECT sr;			
			sr.left = 1;
			sr.top = 1;
			sr.right = tex->GetWidth() - 1;
			sr.bottom = tex->GetHeight() - 1;
			CKBOOL scissorSet = rc->GetRasterizerContext()->SetScissorRect(&sr); // Don't render border to avoid unwanted propagation
			                                                                     // of values because of uv clamping
			XASSERT(scissorSet);
			// Here Comes the rendering						
			rc->SetViewTransformationMatrix(cam ->GetInverseWorldMatrix());
			VxMatrix projmat;
			cam->ComputeProjectionMatrix(projmat);
			rc->SetProjectionTransformationMatrix(projmat);			
			tss->m_ProjectionMatrix = rc->GetRasterizerContext()->m_ProjectionMatrix;
			tss->m_ViewMatrix = rc->GetRasterizerContext()->m_ViewMatrix;
			
			// the hierarchical rendering
			// Setup a white material that will be used by all the 
			// underlying objects			
			switch(tss->m_ShadowMapFormat)
			{													
				case VXSHADOWMAP_HWSHADOWMAP24S8:
				case VXSHADOWMAP_HWSHADOWMAP16:
				{					
					//#pragma todo("Optimisation : setup de constantes inutilisées pour rien ici ... faire un shader séparé pour le rendu des ombres ?")
					tss->m_RenderShadowMapMaterial->GetMaterialShader()->SetTechniqueByName("RenderHWShadowMap");
				}
				break;
				case VXSHADOWMAP_FLOAT32WBUFFER:
				case VXSHADOWMAP_FLOAT16WBUFFER:
				{					
					//#pragma todo("Optimisation : setup de constantes inutilisées pour rien ici ... faire un shader séparé pour le rendu des ombres ?")					
					tss->m_RenderShadowMapMaterial->GetMaterialShader()->SetTechniqueByName("RenderWBuffer");					
					tss->m_RenderShadowMapMaterial->SetShaderParamValue("WScaleBias", (void *) &tss->m_WBufferScaleBias);															
				}
				break;
				default:
					XASSERT(0);
				break;
			}
			//
			CKSTRING techName = (CKSTRING)behcontext.Behavior->GetLocalParameterReadDataPtr(SettingShadowMapRenderTechniqueOverride);
			rc->SetOverriddenRendering(CK_OVERRIDE_TECHNIQUE, tss->m_RenderShadowMapMaterial, techName);
			//
			if (hwShadowMap)
			{
				// Disable color writes in the case of hw shadow maps				
				rc->SetState(VXRENDERSTATE_COLORWRITEENABLE, 0);
			}

			

			CKBOOL renderBackface = FALSE;
			behcontext.Behavior->GetInputParameterValue(InParamRenderBackface, &renderBackface);
			CKDWORD InverseWinding;
			if (renderBackface)
			{
				XASSERT(0); // do not work yet
				InverseWinding = rc->GetState(VXRENDERSTATE_INVERSEWINDING);
				rc->SetState(VXRENDERSTATE_INVERSEWINDING, !InverseWinding);
				rc->SetState(VXRENDERSTATE_CULLMODE, VXCULL_CW);
			}			

			// And lock the material states to force 
			// so that material can not change the diffuse/emissive,settings
			// TMP TMP
			//rc->SetState(VXRENDERSTATE_LOCKMATERIALSTATES, true);

			if (isProjector)
			{
				CKDWORD oldOptions = rc->GetCurrentRenderOptions();
				rc->SetCurrentRenderOptions(RenderOptions | (oldOptions & ~CK_RENDER_OPTIONSMASK));
				// render scene from current camera
				rc->Render(CK_RENDER_USECURRENTSETTINGS);
				rc->SetCurrentRenderOptions(oldOptions);				
			}
			else
			{			
				rc->PrepareCameras((CK_RENDER_FLAGS) RenderOptions);
				HierarchicalRendering(ent,rc,tss);
			}
	
			//rc->SetState(VXRENDERSTATE_LOCKMATERIALSTATES, false);
			//
			if (hwShadowMap)
			{
				// Re-enable color writes
				rc->SetState(VXRENDERSTATE_COLORWRITEENABLE, 0xf);
			}
			if (renderBackface)
			{
				rc->SetState(VXRENDERSTATE_INVERSEWINDING, InverseWinding);				
			}
			// Nicov : to solve mantis bug 0000830
			// In the case when an object is both a shadow caster and shadow receiver the following scenario may happen :			
			// Object is rendered in texture by Shadow caster BB -> its update timestamps is now n due to rendering (n is the last scene timestamp, this
			// BB is invoked *after* the render)
			// Object is added a channel as (a receiver) by BB with modification time stamp set to n.
			// Object shadow receiving channel is rendered at next frame, but not updated (time stamp is ok because of precedent rendering) 
			// -> The channel is not updated (vertex format is not ok) -> crash at next render time
			// Just incrementing the context time stamp will guarantee that its channel get updated
			ctx->m_TimeStamp++;
			
			

 			rc->SetOverriddenRendering(CK_OVERRIDE_NONE);
						
			
			

		}

		// Some rasterizer will skip this phase as they directly
		// render to the texture but others (OpenGl) may need
		// to update the content of the texture at this moment
		rc->BackToFront((CK_RENDER_FLAGS)RenderOptions);

		if (srt)
		{
			rc->SetRenderTarget(NULL);
		}
		
		rc->GetRasterizerContext()->SetScissorRect(NULL);
		rc->SetState(VXRENDERSTATE_SCISSORTESTENABLE, 0);

							
		// render the 'fetch4' texture to enable shadowmap filtering on hardware that do not have hardware shadow maps
		if (tss->m_ShadowMapFormat == VXSHADOWMAP_FLOAT32WBUFFER || tss->m_ShadowMapFormat == VXSHADOWMAP_FLOAT16WBUFFER)
		{
			if (!tss->m_ShadowMapFetch4->IsInVideoMemory())
			{			
				tss->m_ShadowMapFetch4->SystemToVideoMemory(rc);
			}						
			BOOL srt = rc->SetRenderTarget(tss->m_ShadowMapFetch4);
			if (srt) 
			{
				behcontext.Behavior->SetOutputParameterObject(1, tss->m_ShadowMapFetch4);
				if (!render)
				{
					//#pragma todo("ne pas clearer a chaque frame, de même pour la texture avant, tenir compte des buffer lost...")
					// clean the texture					
					BackgroundMat->SetDiffuse(VxColor(1.f, 1.f, 1.f, 1.f));
					// we Clear the back buffer
					rc->Clear((CK_RENDER_FLAGS)CK_RENDER_CLEARBACK);
				}
				else
				{					
					CKRasterizerContext* rstc = rc->GetRasterizerContext();					
					//#pragma todo("Factoriser ce code avec celui de RT view ...")
					VxMatrix txMatrix;
					txMatrix.SetIdentity();					
					rstc->SetTransformMatrix(VXMATRIX_WORLD, txMatrix);
					rstc->SetTransformMatrix(VXMATRIX_VIEW, txMatrix);
					rstc->SetTransformMatrix(VXMATRIX_PROJECTION, txMatrix);
					shaderManager->BeginShaders(rc);
					rc->SetState( VXRENDERSTATE_ZWRITEENABLE, FALSE );
					rc->SetState( VXRENDERSTATE_ZENABLE, FALSE );
					// 
					int techIndex;
					if (shShader->GetTechIndexByName("RenderFetch4", techIndex)	)
					{						
						shShader->SetTechnique(techIndex);
						int w = tss->m_ShadowMap->GetWidth();
						int h = tss->m_ShadowMap->GetHeight();
						VxVector4 deltaUV(w ? 1.f / w : 0.f, h ? 1.f / h : 0.f, 0.f, 0.f);
						tss->m_RenderShadowMapMaterial->SetShaderParamValue("DeltaUV", &deltaUV);
						tss->m_RenderShadowMapMaterial->SetShaderParamObject("ShadowMapTex", tss->m_ShadowMap);
						shShader->Begin(rc);						
						rc->SetValuesOfUsedAutomatics(*shShader, tss->m_RenderShadowMapMaterial, tss->m_RenderShadowMapMaterial->GetMaterialShader(), NULL);
						shShader->BeginPass(0, rc);
						//
						float offsetU = 0.f;
						float offsetV = 0.f;
						//
						/*
						CKRST_RSTFAMILY driverFamily = rc->GetRasterizerContext()->m_Driver->m_2DCaps.Family;
						if (driverFamily == CKRST_DIRECTX)
						{
							offsetU = 0.5f * deltaUV.x;
							offsetV = 0.5f * deltaUV.y;
						}
						*/
						// No need to offset the texture for D3D (no bilinear used)
						DrawUVQuad(rc, 0.f, 0.f);

						shShader->EndPass(rc);
						//
						shShader->End(rc);
					}
					shaderManager->EndShaders(rc);										
					rc->SetRenderTarget(NULL);
				}
				behcontext.Behavior->SetOutputParameterObject(1, tss->m_ShadowMapFetch4);
			}
		}
		

		if (render)
		{		
			// Restore transfo matrixes
			rc->SetWorldTransformationMatrix(oldWordMatrix);
			rc->SetProjectionTransformationMatrix(oldProjMat);
			rc->SetViewTransformationMatrix(oldViewMat);
			rc->SetState(VXRENDERSTATE_ZENABLE ,TRUE);
		}
	}

	
			

	// we restore the old render context values
	rc->AttachViewpointToCamera(oldcam);
	// We need to reprepare the cameras...
	DWORD RenderOptions = rc->GetCurrentRenderOptions();
	rc->PrepareCameras((CK_RENDER_FLAGS)RenderOptions);
	BackgroundMat->SetTexture(oldtex);
	BackgroundMat->SetDiffuse(oldcol);	

	return render;
}

static inline float PlaneDist(const VxVector4 &plane, const VxVector &pos)
{
	return plane.x * pos.x + plane.y * pos.y + plane.z * pos.z + plane.w;
}

static inline CKDWORD ClassifyVertex(const VxVector4 localFruPlane[6], const VxVector &pos)
{
	CKDWORD result = 0;
	if (PlaneDist(localFruPlane[0], pos) > 0.f) result |= (1 << 0);
	if (PlaneDist(localFruPlane[1], pos) > 0.f) result |= (1 << 1);
	if (PlaneDist(localFruPlane[2], pos) > 0.f) result |= (1 << 2);
	if (PlaneDist(localFruPlane[3], pos) > 0.f) result |= (1 << 3);
	if (PlaneDist(localFruPlane[4], pos) > 0.f) result |= (1 << 4);
	if (PlaneDist(localFruPlane[5], pos) > 0.f) result |= (1 << 5);
	return result;
}

// compute candidate faces for shadow receiving
static void ComputeReceivingFaces(const VxVector4 localFruPlane[6],
								  const VxVector* vertexArray,
								  CKDWORD* vtxFlags,								  
								  int verticesCount,
								  int stride
								 )
{	
	// Classify each vertex prior to clipping
	// Coarse clipping here : we know for sure that a triangle is out of frustum if all its vertices are
	// in front of one or more frustum plane (just testing if all vertices are out is not sufficient, the triangle
	// may nevertheless intersect the frustum in this case)	
	for (int i=0; i<verticesCount; i++, vertexArray = (VxVector*)( (BYTE*)vertexArray + stride))
	{				
		vtxFlags[i] = ClassifyVertex(localFruPlane, *vertexArray);
	} 
}

// create fetch4 texture to handle fast filtering
static CKTexture *CreateFetch4Texture(const CKBehaviorContext& behcontext)
{
	CKTexture* tex = (CKTexture*)behcontext.Context->CreateObject(CKCID_TEXTURE,"ShadowMapCaster Texture", behcontext.Behavior->IsDynamic()?CK_OBJECTCREATION_DYNAMIC:CK_OBJECTCREATION_NONAMECHECK);
	if (tex)
	{
		tex->SetDesiredVideoFormat(_64_ABGR16F);
		tex->UseMipmap(FALSE);	
		XASSERT(0); // TODO : make sur that EnsureVideoMemory is called
		//tex->SetRenderTarget(TRUE);
		tex->SetSystemCaching(CKBITMAP_DISCARD); // don't want the system memory to be kept once the render target is created		
		tex->ModifyObjectFlags(CK_OBJECT_NOTTOBELISTEDANDSAVED, 0);
	}
	return tex;
}

static void HandleShadowMapFormatAndSizeModification(const CKBehaviorContext& behcontext, CKBOOL &supported)
{
	CKBehavior* beh = behcontext.Behavior;
	CKContext* ctx	= behcontext.Context;
	ShadowMapCasterStruct *tss = (ShadowMapCasterStruct*) beh->GetLocalParameterWriteDataPtr(0);

	// Recreate shadow texture, if shadowmap format has changed

	ShadowTechnique shTech;
	ShadowTechnique actualSHTech;
	GetBBWantedShadowTechnique(*behcontext.Behavior, shTech);
	VX_PIXELFORMAT   newShadowMapFormat;  
	CKRenderContext *rc = behcontext.Context->GetRenderManager()->GetRenderContext(0);
	CKRasterizerContext *rstc = rc->GetRasterizerContext();
	//
	int size = 256;
	beh->GetInputParameterValue(InParamShadowMapSize, &size);
	size = (Near2Power(size));
	//
	supported = GetShadowTechnique(*(rstc->m_Driver), shTech, actualSHTech, newShadowMapFormat, VXSHADOWMAP_NOFALLBACK);
	if (supported && newShadowMapFormat != UNKNOWN_PF)		 	   
	{
		if (!tss->m_ShadowMap || (tss->m_ShadowMap->GetDesiredVideoFormat() != newShadowMapFormat) ||
			size != tss->m_ShadowMap->GetWidth()
		   )
		{
			// can't do the technique, remove previous texture
			CKDestroyObject(tss->m_ShadowMap);
			CKDestroyObject(tss->m_ShadowMapFetch4);
			tss->m_ShadowMap = NULL;
			tss->m_ShadowMapFetch4 = NULL;
			tss->m_ShadowMap = CreateShadowTexture(behcontext, tss->m_ShadowMapFormat);
			tss->m_ShadowMap->Create(size,size);
			tss->m_ShadowReceiveMaterial->SetTexture(tss->m_ShadowMap);
			if (tss->m_ShadowMapFormat == VXSHADOWMAP_FLOAT32WBUFFER || tss->m_ShadowMapFormat == VXSHADOWMAP_FLOAT16WBUFFER)
			{
				tss->m_ShadowMapFetch4 = CreateFetch4Texture(behcontext);				
				tss->m_ShadowMapFetch4->Create(size,size);
			}
		}
		return;
	}
	else
	{
		tss->m_ShadowMapFormat = VXSHADOWMAP_DEBUGMATERIAL;
	}
	
	// can't do the technique, or no shadow map needed, simply remove previous texture	
	CKDestroyObject(tss->m_ShadowMap);
	tss->m_ShadowMap = NULL;
	CKDestroyObject(tss->m_ShadowMapFetch4);
	tss->m_ShadowMapFetch4 = NULL;		
	
}

// Tells how shadows should be 'lit' (for subtractive shadow, because their are applied after lit
//  scene has been rendered)
class ShadowLightingInfo
{
public:
	// following var are set from the BB
	int		  m_AttenMode;
	VxVector  m_SpotFactors;
	CKBOOL    m_UseFactors;
	VxVector4 m_DirectionalAttenGrad;	
	float	  m_ShadowLightingFactor;
	VxColor   m_ShadowColor;
	// 
	CKBOOL    m_LitShadows;
	CKBOOL    m_Perspective;
	VxVector4 m_LightFactors;
	VxVector  m_WorldLightPos;
	VxVector  m_WorldLightDir;

	ShadowLightingInfo() : 		
	    m_AttenMode(0), // no attenuation
		m_SpotFactors(0.f, 0.f, 1.f),
		m_UseFactors(FALSE),
		m_DirectionalAttenGrad(0.f, 0.f, 0.f, 1.f),				
		m_ShadowLightingFactor(1.f),
		m_ShadowColor(0.f, 0.f, 0.f, 1.f)
	{}
};



static void ComputeShadowMappingMatrix(const ShadowMapCasterStruct* tss, VxMatrix& dest, float zBias)
{
	// following matrix from nVidia technical paper : "Hardware Shadow Mapping"
	int texw = tss->m_ShadowMap->GetWidth();
	int texh = tss->m_ShadowMap->GetHeight();
	float uvBias = 0.5f;
	if (tss->m_ShadowMapFormat == VXSHADOWMAP_FLOAT32WBUFFER || tss->m_ShadowMapFormat == VXSHADOWMAP_FLOAT16WBUFFER)
	{
		// uvBias = 1.f; // filtering done in shader, 4 fetchs at once
		uvBias = 0.f;
	}
	float fOffsetX = 0.5f + (uvBias / (texw ? texw : 1.f));
	float fOffsetY = 0.5f + (uvBias / (texh ? texh : 1.f));		
	// else
	float matDatas[4][4] = 
	{ { 0.5f, 0.f, 0.f, 0.f },
	  { 0.f,  -0.5f, 0.f, 0.f },
	  { 0.f,  0.f, 1.f, 0.f },
	  { fOffsetX,  fOffsetY, -zBias, 1.f }
	};
	VxMatrix scaleBiasMat(matDatas);
	VxMatrix viewProj;		
	Vx3DMultiplyMatrix4(viewProj, tss->m_ProjectionMatrix, tss->m_ViewMatrix);
	Vx3DMultiplyMatrix4(dest, scaleBiasMat, viewProj);		
}



static CKBOOL SetupShadowShaderMaterial(const ShadowMapCasterStruct* tss, const CKBehaviorContext& behcontext, CKMaterial *currMat, const ShadowLightingInfo &sli, const VxMatrix &adjustedViewProj, CKLight *light)
{	
	CKMaterialShader *msh = currMat->GetMaterialShader(TRUE);
	if (!msh) return FALSE;

	if (tss->m_ShadowMapFormat == VXSHADOWMAP_DEBUGMATERIAL)
	{
		// uniform material -> just set the technique here
		msh->SetTechniqueByName("DebugMaterial");
		return TRUE;
	}
		
	msh->m_ShadowViewProj = adjustedViewProj; 		
	// Shadow 'lighting'
	const char* lightingModeStr = "Unlit";						
	//						
	currMat->SetShaderParamValue("ShadowColor", (void *) &sli.m_ShadowColor);
	currMat->SetShaderParamValue("WorldProjectDir", (void *) &sli.m_WorldLightDir);
	currMat->SetShaderParamValue("WorldProjectCenter", (void *) &sli.m_WorldLightPos);

	// Lighting part
	if (sli.m_LitShadows)						
	{							
		currMat->SetShaderParamValue("ShadowLightingFactor", (void *) &sli.m_ShadowLightingFactor);
		lightingModeStr = (light->GetType() == VX_LIGHTDIREC) ? "DirLit" : "PerspLit";							
	}

	// wbuffer setup
	if (tss->m_ShadowMapFormat == VXSHADOWMAP_FLOAT32WBUFFER || tss->m_ShadowMapFormat == VXSHADOWMAP_FLOAT16WBUFFER)
	{
		currMat->SetShaderParamValue("WScaleBias", (void *) &tss->m_WBufferScaleBias);
		VxVector4 smSize((float) tss->m_ShadowMap->GetWidth(), (float) tss->m_ShadowMap->GetHeight(), 0.f, 0.f);
		currMat->SetShaderParamValue("ShadowMapSize", (void *) &smSize);
	}

	// Attenuation part
	currMat->SetShaderParamValue("DirectionalAttenWorldGrad", (void *) &sli.m_DirectionalAttenGrad);
	currMat->SetShaderParamValue("LightFactors", (void *) &sli.m_LightFactors);
	currMat->SetShaderParamValue("SpotFactors", (void *) &sli.m_SpotFactors);						

	// Tap count		
	CKDWORD tapCount = GetTapCount(*behcontext.Behavior);	
	//
	float du = 1.f / tss->m_ShadowMap->GetWidth();
	float dv = 1.f / tss->m_ShadowMap->GetHeight();
	// sampling locations
	static const float tapDeltas[] = 
	{
		1.f, 0.f,
		0.f, 1.f,
		-1.f, 0.f,
		0.f, -1.f,
		1.f, 1.f,
		1.f, -1.f,
		-1.f, -1.f,
		-1.f, 1.f,
		2.f, 0.f,
		0.f, -2.f,
		-2.f, 0.f,
		0.f, 2.f
	};						
	//
	static char *tapName[] =
	{
		"TapDelta0",
		"TapDelta1",
		"TapDelta2",
		"TapDelta3",
		"TapDelta4",
		"TapDelta5",
		"TapDelta6",
		"TapDelta7",
		"TapDelta8",
		"TapDelta9",
		"TapDelta10",
		"TapDelta11"							
	};
	//	
	VxVector4 tapDelta;
	for (CKDWORD k = 0; k < tapCount - 1; ++k)
	{
		tapDelta.Set(du * tapDeltas[2 * k],
			         dv * tapDeltas[2 * k + 1],
			         0.f,
			         0.f);
		//#pragma todo("Potentiellement en n^2 ci dessous avec la recherche de chaine ...")
		currMat->SetShaderParamValue(tapName[k], &tapDelta);
	}

	//						
	// NB : tap 0 is ignored (always at 0, 0)						
	// Choose the technique
	//#pragma todo("optim : s'arranger pour travailler par index de technique ici...")
	char techName[512];
	sprintf(techName, "SM_%uTap_%s_%s_%s", tapCount, lightingModeStr, sli.m_UseFactors ? "UseLightFactors" : "NoLightFactors", tss->m_ShadowMapFormat == VXSHADOWMAP_HWSHADOWMAP16 || tss->m_ShadowMapFormat == VXSHADOWMAP_HWSHADOWMAP24S8 ? "HW" : "FLT");
	msh->SetTechniqueByName(techName);		
	currMat->SetShaderParamObject("ShadowMapTex", tss->m_ShadowMapFetch4 ? tss->m_ShadowMapFetch4 : tss->m_ShadowMap);

	
	return TRUE;
}

static inline void PlaneToVect(const VxPlane &src, VxVector4 &dest)
{
	dest.x = src.m_Normal.x;
	dest.y = src.m_Normal.y;
	dest.z = src.m_Normal.z;
	dest.w = src.m_D;
}


static void ComputeShadowLightingInfo(const CKBehaviorContext& behcontext,
									  CKBOOL litShadows,
									  CKLight *light,
									  ShadowLightingInfo &sli)
{
	CKBehavior* beh = behcontext.Behavior;
	CKContext* ctx	= behcontext.Context;
	
	beh->GetInputParameterValue(InParamShadowColor, &sli.m_ShadowColor);			
	sli.m_WorldLightDir = (VxVector &) light->GetWorldMatrix()[2];
	sli.m_WorldLightPos = (VxVector &) light->GetWorldMatrix()[3];						
	sli.m_LitShadows = litShadows;
	if (litShadows)
	{				
		behcontext.Behavior->GetInputParameterValue(InParamShadowLightingFactor, &sli.m_ShadowLightingFactor);											
	}

	// Shadow attenuation
	sli.m_UseFactors = FALSE;		
	switch (sli.m_AttenMode)
	{
		case VXSHADOWMAP_LIGHTFACTORS:
		{				
			if (light->GetType() == VX_LIGHTDIREC)
			{
				sli.m_UseFactors = FALSE;
			}
			else
			{
				sli.m_UseFactors = TRUE;
				sli.m_LightFactors.Set(light->GetConstantAttenuation(), light->GetLinearAttenuation(), light->GetQuadraticAttenuation(), light->GetRange());
				if (((RCKRenderManager *)ctx->GetRenderManager())->m_VarDX5LightingModel)
				{
					ConvertAttenuationModelFromDX5(sli.m_LightFactors.x, sli.m_LightFactors.y, sli.m_LightFactors.z, sli.m_LightFactors.w);
				}										
				if (light->GetType() == VX_LIGHTSPOT)
				{

					float cosHalfPhi = cosf(0.5f * light->GetHotSpot());
					float cosHalfTheta = cosf(0.5f * light->GetFallOff());
					sli.m_SpotFactors.y = - cosHalfPhi;
					sli.m_SpotFactors.x = cosHalfTheta != cosHalfPhi ? 1.f / (cosHalfTheta - cosHalfPhi) : -FLT_MAX;
					sli.m_SpotFactors.z = light->GetFallOffShape();
				}
				else
				{	
					sli.m_SpotFactors.Set(0.f, 0.f, 1.f); // not a spot
				}
			}
		}
		break;
		case VXSHADOWMAP_DIRECTIONALATTENUATION:
		{					
			float dirAttenStart = 0.f;
			float dirAttenEnd = 100.f;
			behcontext.Behavior->GetInputParameterValue(InParamDirectionalAttenuationStart, &dirAttenStart);
			behcontext.Behavior->GetInputParameterValue(InParamDirectionalAttenuationEnd, &dirAttenEnd);
			if (dirAttenEnd != dirAttenStart)
			{								
				float invDeltaDist = 1.f / (dirAttenEnd - dirAttenStart);
				sli.m_DirectionalAttenGrad.Set(-invDeltaDist * sli.m_WorldLightDir.x,
					-invDeltaDist * sli.m_WorldLightDir.y,
					-invDeltaDist * sli.m_WorldLightDir.z,
					1.f +  invDeltaDist * (sli.m_WorldLightDir.Dot(sli.m_WorldLightPos) + dirAttenStart));
			}
			else
			{
				sli.m_DirectionalAttenGrad.Set(0.f, 0.f, 0.f, 1.f);
			}

		}
		break;
		default:
			sli.m_DirectionalAttenGrad.Set(0.f, 0.f, 0.f, 1.f);					
		break;
	}
}


void ComputeLocalFruPlanes(const CKBehaviorContext& behcontext,
						   ShadowMapCasterStruct* tss,
						   const ShadowLightingInfo& sli,
						   CKBOOL isProjector,
						   CKLight *light,
						   float rightExtent,
						   float topExtent,
						   VxVector4 localFruPlane[6])
{
	if (tss->m_Camera->GetProjectionType() == CK_PERSPECTIVEPROJECTION)
	{
		// if not a projector, then restore camera back plane at proper values for the clipping part : this should be done *after* the shadow 
		// mapping projection matrix has been computed !!!
		if (!isProjector)
		{				
			XASSERT(light->GetType() != VX_LIGHTDIREC);			
			// NB : the camera position may have been moved back virtually in order to encompass the shadow caster, so must adjust back plane for the clipping part
			VxVector localLightPos;
			Vx3DMultiplyMatrixVector(&localLightPos, tss->m_Camera->GetInverseWorldMatrix(), &(const VxVector &) light->GetWorldMatrix()[3]);
			tss->m_Camera->SetBackPlane(XMax(light->GetRange(), localLightPos.z + light->GetRange()));
		}
#ifdef _DEBUG
		int aw, ah;
		tss->m_Camera->GetAspectRatio(aw, ah);
		XASSERT(aw == 1 && ah == 1);
#endif
		VxFrustum fru(VxVector::axis0(),VxVector::axisX(),VxVector::axisY(),VxVector::axisZ(), tss->m_Camera->GetFrontPlane(), tss->m_Camera->GetBackPlane(), tss->m_Camera->GetFov(), 1.0f);
		PlaneToVect(fru.GetNearPlane(), localFruPlane[0]);
		PlaneToVect(fru.GetFarPlane(), localFruPlane[1]);
		PlaneToVect(fru.GetLeftPlane(), localFruPlane[2]);
		PlaneToVect(fru.GetRightPlane(), localFruPlane[3]);
		PlaneToVect(fru.GetUpPlane(), localFruPlane[4]);
		PlaneToVect(fru.GetBottomPlane(), localFruPlane[5]);				
	}
	else
	{		
		// orthogonal projection
		localFruPlane[0].Set(0.f, 0.f, -1.f, tss->m_Camera->GetFrontPlane()); // near

		XASSERT(light->GetType() == VX_LIGHTDIREC);
		if (!isProjector)
		{
			// if there's attenuation is used then limit the range
			if (sli.m_AttenMode == VXSHADOWMAP_DIRECTIONALATTENUATION)
			{


				float dirAttenEnd = 100.f;				
				behcontext.Behavior->GetInputParameterValue(InParamDirectionalAttenuationEnd, &dirAttenEnd);

				VxVector localLightPos;
				Vx3DMultiplyMatrixVector(&localLightPos, tss->m_Camera->GetInverseWorldMatrix(), &(const VxVector &) light->GetWorldMatrix()[3]);
				tss->m_Camera->SetBackPlane(XMax(dirAttenEnd, localLightPos.z + dirAttenEnd));
				localFruPlane[1].Set(0.f, 0.f, 1.f, -tss->m_Camera->GetBackPlane()); // back
			}
			else
			{
				// move back plane very far ... (for debug display)
				tss->m_Camera->SetBackPlane(1000000.f);
				localFruPlane[1].Set(0.f, 0.f, 0.f, -1.f); // discard back plane for clipping
			}
		}
		else
		{
			localFruPlane[1].Set(0.f, 0.f, 1.f, -tss->m_Camera->GetBackPlane()); // back
		}

		localFruPlane[2].Set(1.f, 0.f, 0.f, -rightExtent); // right
		localFruPlane[3].Set(-1.f, 0.f, 0.f, -rightExtent); // left
		localFruPlane[4].Set(0.f, -1.f, 0.f, -topExtent); // bottom
		localFruPlane[5].Set(0.f, 1.f, 0.f, -topExtent); // top
	}
}

int ShadowMapCommon(const CKBehaviorContext& behcontext, CKBOOL isProjector)
{
	CKBOOL supported;
	HandleShadowMapFormatAndSizeModification(behcontext, supported);

 	CKBehavior* beh = behcontext.Behavior;
	CKContext* ctx	= behcontext.Context;

	beh->SetOutputParameterObject(0, NULL);
	beh->SetOutputParameterObject(1, NULL);

	CK3dEntity *ent = NULL;	
	CKLight *projector = NULL;
	
	if (isProjector)
	{	
		projector = (CKLight*) beh->GetTarget(); // for projectors only
		if(!projector) return CKBR_OWNERERROR;
		if (projector->GetType() != VX_LIGHTSPOT)
		{
			beh->GetCKContext()->OutputToConsole("The Shadow Map Projector only works with spotlights.");
			return CKBR_PARAMETERERROR;
		}
	}
	else
	{
		ent = (CK3dEntity*) beh->GetTarget();
		if(!ent) return CKBR_OWNERERROR;
	}

	ShadowMapCasterStruct* tss = (ShadowMapCasterStruct*) beh->GetLocalParameterReadDataPtr(0);

	bool displayDebugMat = tss->m_ShadowMapFormat == VXSHADOWMAP_DEBUGMATERIAL;

	//if (!tss->m_ShadowMap || tss->m_ShadowMap->GetWidth() == 0 || tss->m_ShadowMap->GetHeight() == 0) return CKBR_ACTIVATENEXTFRAME; // current shadow map technique not supported, exit


	CKRenderContext *rcontext = behcontext.CurrentRenderContext;			

	CKAttributeManager* attman = behcontext.AttributeManager;
	const XObjectPointerArray& oArray = attman->GetAttributeListPtr(tss->m_ReceiverAttribute);

	if (beh->IsInputActive(1)) 
	{ 
		// We enter by off
		beh->ActivateInput(1, FALSE);
		beh->ActivateOutput(1, TRUE);

		//#pragma todo("Pour l-instant, opère sur tous les objets de la scene -> maintenir la liste des objets concernés ??")

		// we remove the channels
		for (CKObject** it = oArray.Begin(); it != oArray.End(); ++it) 
		{
			CK3dEntity *o = (CK3dEntity*)*it;
			if(!o) continue;
			
			CKMesh *mesh = (CKMesh*) o->GetCurrentMesh();
			if(!mesh) continue;

			RemoveMeshShadowChannels(tss, mesh);
		}
		return CKBR_OK;
	}

	if(beh->IsInputActive(0)) 
	{	// We enter by on
		beh->ActivateInput(0, FALSE);
		if (!supported)
		{
			beh->ActivateOutput(2, TRUE);
			return CKBR_OK;
		}
		beh->ActivateOutput(0, TRUE);
	}
 	// No receivers, we skip the whole thing
	if (!oArray.Size()) return CKBR_ACTIVATENEXTFRAME;
	
	
	if (isProjector)
	{		
		XASSERT(projector->GetType() == VX_LIGHTSPOT);
		float nearPlaneDist = 1.f;
		beh->GetInputParameterValue(InParamNearPlaneClipDist, &nearPlaneDist);		
		tss->m_Camera->SetFrontPlane(nearPlaneDist);		
		tss->m_Camera->SetBackPlane(projector->GetRange());
		tss->m_Camera->SetLocalMatrix(projector->GetWorldMatrix());
		tss->m_Camera->SetFov(projector->GetFallOff());
		tss->m_Camera->SetAspectRatio(1, 1);
	}		
	
	

	// READING INPUTS
	// we get the input texture id
	CKLight* light = NULL;
	if (isProjector)
	{
		light = projector;
		//#pragma todo("Enlever tous les channels si ça foire ? couteux ")
		if (!light) return CKBR_ACTIVATENEXTFRAME;
	}
	else
	{	
		light = (CKLight*)beh->GetInputParameterObject(InParamLight);
		//#pragma todo("Enlever tous les channels si ça foire ? couteux ")
		if (!light) return CKBR_ACTIVATENEXTFRAME;
	}
	
	
	// Rendering objects to shadow texture	
	// IMPORTANT: the render object to texture call will update 'clip flags' of objects (inside frustum, totally inside etc.)
	// in the case of a projector, because a full scene render is done !
	float rightExtent;
	float topExtent;
	

	CKBOOL inRange = RenderObjectsToTexture(tss, behcontext, isProjector, ent, rcontext, light, rightExtent, topExtent);	
	
	
	VxMatrix ReceiverToFruMat;					
	
	VxMatrix adjustedViewProj; 
	bool usesShadowMap = tss->m_ShadowMapFormat != VXSHADOWMAP_DEBUGMATERIAL;

	if (!displayDebugMat)
	{
		float depthBias = 0.001f;		
		beh->GetInputParameterValue(InParamDepthBias, &depthBias);	
		ComputeShadowMappingMatrix(tss, adjustedViewProj, depthBias);
	}	

	VxDriverDesc* drDesc = NULL;
	CKRenderContext* rdCtx = behcontext.CurrentRenderContext;
	if (rdCtx) 
	{
		int currentdriver;
		currentdriver = rdCtx->GetDriverIndex();
		drDesc = behcontext.Context->GetRenderManager()->GetRenderDriverDescription(currentdriver);
	}

	ShadowLightingInfo sli;	
	beh->GetInputParameterValue(InParamAttenuationMode, &sli.m_AttenMode);

	
	//#pragma todo("Le code suivant gere à la fois le mode perspective et le mode orthogonal pour clipper les triangles ... optim : multiplication de matrice plus rapide que de transformer le frustum dans ce cas ")

	VxVector4 bboxCorners[8];	
	VxVector4 worldFruPlane[6]; // Frustum planes in world
	VxVector4 localFruPlane[6]; // Frustum plane in object space fro per triangle selection
	ComputeLocalFruPlanes(behcontext, tss, sli, isProjector, light, rightExtent, topExtent, localFruPlane);
	
	if (!isProjector)
	{
		CKBOOL	displayFru = FALSE;
		behcontext.Behavior->GetLocalParameterValue(SettingDisplayShadowCasterClippingFrustum, &displayFru);
		if (displayFru && inRange)
		{
			VxColor fruColor(1.f, 1.f, 1.f, 1.f);
			behcontext.Behavior->GetLocalParameterValue(SettingShadowCasterClippingFrustumColor, &fruColor);
			DisplayCamFru(ctx->GetRenderManager(), tss->m_Camera, fruColor);
		}
	}
	

	VxMatrix itWorld;

	// put frustum planes in world (same than with normal : must multiply plane implicit form by the tranpose of the inevrse of the transfo matrix)
	Vx3DTransposeMatrix(itWorld, tss->m_Camera->GetInverseWorldMatrix());
	for (int k = 0; k < 6; ++k)
	{
		Vx3DMultiplyMatrixVector4(&worldFruPlane[k], itWorld, &localFruPlane[k]);
	}
		

	for (CKObject** it = oArray.Begin(); it != oArray.End(); ++it) 
	{
		CK3dEntity *o = (CK3dEntity*)*it;
		if(!o) continue;
		
		CKMesh *mesh = (CKMesh*) o->GetCurrentMesh();
		if(!mesh) continue;
		
		/*#pragma todo("Dans ce code, le channel des ombres est ajouté meme si l'objet n'est pas visible, seul ")
		#pragma todo("le frustum de la light est teste -> ombre consistante si on fait des rendus depuis different point de vue")
		#pragma todo("Est-t-il utile de proposer une option qui teste par rapport à la main cam ??? ça gagne juste de la memoire au final ")
		*/

		// We do test the inRange flag for each object instead of bailing out directly -> this way we are sure 
		// that their channel is removed when they go out (too far actually) of the light frustum
		if(!inRange ||	!o->IsVisible())		   
		{
			// remove channel here ! otherwise a moving light could possibly create channels on many object of the scene
			// and they would never be removed
			RemoveMeshShadowChannels(tss, mesh);
			continue;
		}		

		CKBOOL perTriangleSelection = TRUE;		
		

		if (isProjector)
		{
			// A full scene render was done just before because it is a projector 
			// -> we can know if object is outside of the *light* frustum (else we simply know it is was seen by the *last* camera that rendered it ...)
			if (o->IsAllOutsideFrustrum())
			{
				RemoveMeshShadowChannels(tss, mesh);
				continue;
			}
		}		
		else
		{				
			// shadow map caster case ...			
			Vx3DTransposeMatrix(itWorld, o->GetWorldMatrix());				
			for (int k = 0; k < 6; ++k)
			{
				Vx3DMultiplyMatrixVector4(&localFruPlane[k], itWorld, &worldFruPlane[k]);				
			}

			ent->GetHierarchicalBox().GetCorners(bboxCorners);

			if (o == ent)
			{
				perTriangleSelection = FALSE; // shadow caster case
			}
			else
			{			
				// COARSE CLIPPING			
				CKBOOL outside;
				CKBOOL totallyInside = TRUE;
				for (int plane = 0; plane < 6; ++ plane)
				{	
					outside = TRUE;
					for (int corner = 0; corner < 8; ++corner)
					{
						if (PlaneDist(localFruPlane[plane], bboxCorners[corner]) < 0.f)
						{
							outside = FALSE;
						}
						else
						{
							totallyInside = FALSE;
						}						
					}
					if (outside) break;
				}
				if (outside)
				{
					RemoveMeshShadowChannels(tss, mesh);
					continue; 
				}
				if (totallyInside)
				{
					perTriangleSelection = FALSE;
				}
			}
		}

		

		// Is selection per mesh or per triangle ?
		
		if (o == ent)
		{
			XASSERT(!isProjector);
			// shadow map caster case : all shadow caster triangles will be potential shadow receiver so don't bother to traverse them
			perTriangleSelection = FALSE;
		}
		else
		{		
			if (perTriangleSelection)
			{			
				behcontext.Behavior->GetInputParameterValue(InParamPerTriangleSelection, &perTriangleSelection);
			}
		}


		// Lit shadow mode to avoid harsh transitions
		CKBOOL litShadows = usesShadowMap && isProjector || (o == ent); // lit shadowing is only applied on caster itself	
		if (mesh->GetFlags() & VXMESH_PRELITMODE)
		{
			litShadows = FALSE; // prelit mesh don't include normals so we can't do the lighting
		}
		if (litShadows)
		{						
			behcontext.Behavior->GetInputParameterValue(InParamLitShadows, &litShadows);
		}

		ComputeShadowLightingInfo(behcontext, litShadows, light, sli);

		// If mesh is all inside then select all faces directly
		if (perTriangleSelection)
		{
			//Vx3DMultiplyMatrix(ReceiverToFruMat, InvWorldMat, o->GetWorldMatrix());

			// move the frustum planes into object space (require 6x4 = 24 dp4 versus 8x3 = 24 dp4 if we transform bbox
			// vertices into the camera space, so roughly the same, but save some time when testing each vertices in the perspective case)
			//#pragma todo("gagne dans le cas d'une projection perspective, mais pas pour cam ortho -> multiplication de matrice plus rapide dans ce cas ...")
												
			if (isProjector)
			{			
				// the object flags were updated during the 'RenderToTexture' call from that light point of view
				if (o->IsAllInsideFrustrum())
				{					
					perTriangleSelection = FALSE;
				}
				else
				{
					Vx3DTransposeMatrix(itWorld, o->GetWorldMatrix());			
					for (int k = 0; k < 6; ++k)
					{
						Vx3DMultiplyMatrixVector4(&localFruPlane[k], itWorld, &worldFruPlane[k]);				
					}
					// must do clipping ...
				}
			}
			// else perTriangleSelection was updated earlier during clipping
											
		}
		
		//
		CKMaterial *currMat =   litShadows ? tss->m_LitShadowReceiveMaterial : tss->m_ShadowReceiveMaterial;
		CKMaterial *otherMat =  litShadows ? tss->m_ShadowReceiveMaterial : tss->m_LitShadowReceiveMaterial;		

		
		CKDWORD channelFlags = VXCHANNEL_SAMENORMAL|VXCHANNEL_KEEPFOG|VXCHANNEL_SAMEUV|VXCHANNEL_HINT_USEORIGINALMESHVB;
		if (!displayDebugMat)
		{
			channelFlags |= VXCHANNEL_NOTLIT;
		}				

		CKDWORD Stride;
		VxVector*	VertexArray;

		VertexArray = (VxVector*) mesh->GetPositionsPtr( &Stride );
		int verticescount	= mesh->GetVertexCount();

		VxScratch tmp(verticescount*sizeof(float));
		CKDWORD* VtxFlags		= (CKDWORD *)tmp.Mem();

		


		
		//#pragma todo("deplacer le code de setup des constantes à l'exterieur de la boucle ...")
		// if there's support for shadow map, there must be some support for shaders, so use the built-in shadow shader			
		if (!SetupShadowShaderMaterial(tss, behcontext, currMat, sli, adjustedViewProj, light))
		{
			RemoveMeshShadowChannels(tss, mesh);
			continue;
		}											
					

		if (perTriangleSelection)
		{
			ComputeReceivingFaces(localFruPlane, VertexArray, VtxFlags, verticescount, Stride);
		}

		////////////////////////
		// Per material setup //
		////////////////////////
		
		int matCount = mesh->GetMaterialCount();				
		tss->m_UsedChannels.Resize(matCount);
		tss->m_UsedChannels.Fill(FALSE);

		for (int matIndex = 0; matIndex < matCount; ++matIndex)
		{
			CKMaterial *mat = mesh->GetMaterial(matIndex);
			if (mat->AlphaBlendEnabled()) continue; // transparent parts don't receive shadows
			// 
			int channel = mesh->GetOverridenChannelByMaterial(mat, currMat->GetMaterialShader());
			if (channel == -1)
			{
				// no matching channel
				// -> must create the channel
				channel = mesh->AddChannel(mat, 0);
				mesh->SetChannelMaterial(channel, mat); // replicate original material (we override it for rendering)				
			}

			int techIndex = -1;
			if (mat->GetMaterialShader()) mat->GetMaterialShader()->m_Shader->GetTechIndexByName(tss->m_ShadowReceiveTechOverride, techIndex);
			mesh->OverrideChannelTechnique(channel, techIndex, currMat->GetMaterialShader());

			tss->m_UsedChannels[channel] = TRUE;
			mesh->SetChannelFlags(channel, channelFlags);			
			//
			UpdateShadowChannelCoverage(tss,
                                        mesh,
									    o->GetWorldMatrix(),
									    matIndex,
									    channel,
									    perTriangleSelection,
									    VtxFlags);

		}		
		// For this object, remove all channels that are not in use anymore for this caster/projector
		for (int chan = 0; chan < mesh->GetChannelCount();)
		{
			if (!tss->m_UsedChannels[chan] &&
				mesh->GetChannelShaderOverride(chan) == currMat->GetMaterialShader() ||				
				mesh->GetChannelShaderOverride(chan) == otherMat->GetMaterialShader()				
				)
			{
				mesh->RemoveChannel(chan);
			}
			else
			{
				++chan;
			}
		}
	} // for each object

	return CKBR_ACTIVATENEXTFRAME;
}



//#pragma todo("Essayer de regrouper toute les parties opaques pour optimiser -> passer un array de materiau plutot qu'un simple indice")

static void UpdateShadowChannelCoverage(ShadowMapCasterStruct* tss, 
							     CKMesh* mesh,
							     const VxMatrix& worldMatrix,
							     int matIndex, 
							     int channel,
							     CKBOOL perTriangleSelection,							     
							     const CKDWORD* VtxFlags)
{	
	// for any shadow mapping technique, don't reject based on facingness, because of self-shadowing	
	if (perTriangleSelection)
	{			
		int matFaceCount;
		XArray<CKVINDEX>& channelIndices = tss->m_ChannelIndices;
		channelIndices.Resize(0);
		const CKVINDEX* meshIndices		= mesh->GetFacesIndices();		
		if (mesh->GetMaterialCount() == 1)
		{
			XASSERT(matIndex == 0);
			// there's a single material, can work directly with mesh indices to avoid an indirection
			matFaceCount = mesh->GetFaceCount();
			// don't reject back faces
			const CKVINDEX* indices = meshIndices;
			for (int i = 0; i < matFaceCount; ++i, indices+=3) 
			{		
				if (!(VtxFlags[indices[0]] & VtxFlags[indices[1]] & VtxFlags[indices[2]]))
				{
					channelIndices.PushBack(indices[0]);
					channelIndices.PushBack(indices[1]);
					channelIndices.PushBack(indices[2]);
				}
			}
		}
		else
		{		
			//			
			const CKDWORD* matFaces = mesh->GetMaterialFaces(matIndex, matFaceCount);			
			// don't reject back faces
			for (int i = 0; i < matFaceCount; ++i) 
			{		
				const CKVINDEX* indices = meshIndices + 3 * matFaces[i];
				if (!(VtxFlags[indices[0]] & VtxFlags[indices[1]] & VtxFlags[indices[2]]))
				{
					channelIndices.PushBack(indices[0]);
					channelIndices.PushBack(indices[1]);
					channelIndices.PushBack(indices[2]);
				}
			}
		}
		if (channelIndices.IsEmpty())
		{
			mesh->ActivateChannel(channel, FALSE);
		}
		else
		{
			if ( 3 * channelIndices.Size() == matFaceCount)
			{				
				mesh->SetChannelFaceIndicesByMeshMaterials(channel, &matIndex, 1);
			}
			else
			{
				mesh->SetChannelFaceIndices(channel, channelIndices.Size(), channelIndices.Begin());
			}				
			mesh->ActivateChannel(channel, TRUE);
		}
	}
	else
	{		
		// use the whole material as a selection
		mesh->SetChannelFaceIndicesByMeshMaterials(channel, &matIndex, 1);
		mesh->ActivateChannel(channel, TRUE);
	}	
}


int ShadowMapCaster(const CKBehaviorContext& behcontext)
{
	return ShadowMapCommon(behcontext, FALSE /* is projector */);
}

int ShadowMapProjector(const CKBehaviorContext& behcontext)
{
	return ShadowMapCommon(behcontext, TRUE /* is projector */);
}


static CKBOOL GetShadowTechnique(CKRasterizerDriver         &driver, 
						         const ShadowTechnique      &wantedTechnique,
						         ShadowTechnique            &actualTechnique,
						         VX_PIXELFORMAT             &actualPixelFormat,
						         VXSHADOWMAP_FALLBACKPOLICY fbPolicy)
{	
	actualTechnique = wantedTechnique;
	// TMP TMP : no fallback for now
	switch(wantedTechnique.m_ShadowFormat)
	{
		case VXSHADOWMAP_HWSHADOWMAP24S8:
			if (driver.FindTextureFormat(_32_D24_S8))
			{			
				actualPixelFormat = _32_D24_S8;
				return TRUE;
			}
		break;
		case VXSHADOWMAP_HWSHADOWMAP16:
			if (driver.FindTextureFormat(_16_D16))
			{			
				actualPixelFormat = _16_D16;
				return TRUE;
			}
		break;
		case VXSHADOWMAP_FLOAT16WBUFFER:
			if (driver.FindTextureFormat(_16_R16F))
			{			
				actualPixelFormat = _16_R16F;
				return TRUE;
			}
			// Small footprint wanted : sort by size, then by precision
			if (driver.FindTextureFormat(_32_R32F))
			{			
				actualPixelFormat = _32_R32F;
				return TRUE;
			}
			if (driver.FindTextureFormat(_32_GR16F))
			{			
				actualPixelFormat = _32_R32F;
				return TRUE;
			}
			if (driver.FindTextureFormat(_64_GR32F))
			{
				actualPixelFormat = _32_R32F;
				return TRUE;
			}
			if (driver.FindTextureFormat(_64_ABGR16F))
			{
				actualPixelFormat = _64_ABGR16F;
				return TRUE;
			}
			if (driver.FindTextureFormat(_128_ABGR32F))
			{
				actualPixelFormat = _128_ABGR32F;
				return TRUE;
			}			
		break;
		case VXSHADOWMAP_FLOAT32WBUFFER:
			if (driver.FindTextureFormat(_32_R32F))
			{			
				actualPixelFormat = _32_R32F;
				return TRUE;
			}
			// 32 bit precision wanted : sort by precision, then by size
			if (driver.FindTextureFormat(_64_GR32F))
			{
				actualPixelFormat = _32_R32F;
				return TRUE;
			}
			if (driver.FindTextureFormat(_128_ABGR32F))
			{
				actualPixelFormat = _128_ABGR32F;
				return TRUE;
			}
			if (driver.FindTextureFormat(_16_R16F))
			{			
				actualPixelFormat = _16_R16F;
				return TRUE;
			}			
			if (driver.FindTextureFormat(_32_GR16F))
			{			
				actualPixelFormat = _32_R32F;
				return TRUE;
			}
			
			if (driver.FindTextureFormat(_64_ABGR16F))
			{
				actualPixelFormat = _64_ABGR16F;
				return TRUE;
			}			
		break;
		case VXSHADOWMAP_DEBUGMATERIAL:
			actualPixelFormat = UNKNOWN_PF;
			return TRUE;
		break;
	}		
	return FALSE;
}


void GetBBWantedShadowTechnique(CKBehavior& beh, ShadowTechnique &shTech)
{
	CKDWORD shFormat;	
	beh.GetInputParameterValue(InParamShadowMapFormat, &shFormat);		
	shTech.m_ShadowFormat = (VXSHADOWMAP_FORMAT) shFormat;
	shTech.m_Filtered = true;
	shTech.m_TapCount = GetTapCount(beh);
}

static CKTexture *CreateShadowTexture(const CKBehaviorContext& behcontext, VXSHADOWMAP_FORMAT &shActualFormat)
{
	ShadowTechnique shTech;
	ShadowTechnique actualSHTech;
	GetBBWantedShadowTechnique(*behcontext.Behavior, shTech);
	VX_PIXELFORMAT   actualPixelFormat;
	CKRenderContext* rc = behcontext.Context->GetRenderManager()->GetRenderContext(0);
	if (GetShadowTechnique(*rc->GetRasterizerContext()->m_Driver, shTech, actualSHTech, actualPixelFormat, VXSHADOWMAP_NOFALLBACK))
	{
		shActualFormat = actualSHTech.m_ShadowFormat;
		CKTexture* tex = (CKTexture*)behcontext.Context->CreateObject(CKCID_TEXTURE,"ShadowMapCaster Texture", behcontext.Behavior->IsDynamic()?CK_OBJECTCREATION_DYNAMIC:CK_OBJECTCREATION_NONAMECHECK);
		tex->SetDesiredVideoFormat(actualPixelFormat);			
		tex->UseMipmap(FALSE);		
		XASSERT(0); // TODO : make sur that EnsureVideoMemory is called
		//tex->SetRenderTarget(TRUE);
		tex->SetSystemCaching(CKBITMAP_DISCARD); // don't want the system memory to be kept once the render target is created		
		tex->ModifyObjectFlags(CK_OBJECT_NOTTOBELISTEDANDSAVED,0);		
		return tex;
	}
	shActualFormat = VXSHADOWMAP_UNKNOWNFORMAT;	
	return NULL;

	
}

//////////////////////////////////////////////////
//            CALLBACK
//////////////////////////////////////////////////
CKERROR ShadowMapCallBackObject(const CKBehaviorContext& behcontext)
{
	CKBehavior* beh = behcontext.Behavior;
	CKContext* ctx	= behcontext.Context;

	switch(behcontext.CallbackMessage)
	{
		case CKM_BEHAVIORCREATE:	
		case CKM_BEHAVIORLOAD:	
		{		
			// creation of a CKCamera
			CKCamera* cam = (CKCamera*)ctx->CreateObject(CKCID_TARGETCAMERA,"ShadowMapCaster Camera",beh->IsDynamic()?CK_OBJECTCREATION_DYNAMIC:CK_OBJECTCREATION_NONAMECHECK);
			cam->ModifyObjectFlags(CK_OBJECT_NOTTOBELISTEDANDSAVED,0);
			// creation of a CKTexture
			VXSHADOWMAP_FORMAT shFormat;
			CKTexture* tex = CreateShadowTexture(behcontext, shFormat);
			CKTexture* fetch4Tex = NULL;
			if (shFormat == VXSHADOWMAP_FLOAT32WBUFFER || shFormat == VXSHADOWMAP_FLOAT16WBUFFER)
			{
				fetch4Tex = CreateFetch4Texture(behcontext);
			}
			//
			beh->SetLocalParameterValue(0, NULL, sizeof(ShadowMapCasterStruct)); // make room for the object		
			// create the object in place
			ShadowMapCasterStruct* tss = new (beh->GetLocalParameterWriteDataPtr(0)) ShadowMapCasterStruct;
			//
			CKAttributeManager* attman = ctx->GetAttributeManager();
			int att = attman->RegisterNewAttributeType("Shadow Caster Receiver",CKPGUID_NONE,CKCID_3DOBJECT);
			//
			tss->m_Camera			        = cam;
			tss->m_ShadowMap	            = tex;
			tss->m_ShadowMapFetch4          = fetch4Tex;			
			tss->m_LitShadowReceiveMaterial	= NULL;
			//
			CKShaderManager* shaderManager = (CKShaderManager*) ctx->GetManagerByGuid(ShaderManagerGUID);
			CKShader* shShader = shaderManager ? shaderManager->GetShadowShader() : NULL;
			//
			tss->m_RenderShadowMapMaterial  = (CKMaterial*)ctx->CreateObject(CKCID_MATERIAL, "RenderShadowMap", beh->IsDynamic()?CK_OBJECTCREATION_DYNAMIC:CK_OBJECTCREATION_NONAMECHECK);
			tss->m_RenderShadowMapMaterial->ModifyObjectFlags(CK_OBJECT_NOTTOBELISTEDANDSAVED,0);
			tss->m_RenderShadowMapMaterial->SetShader(shShader);
			//tss->m_RenderShadowMapMaterial->GetMaterialShader(TRUE); // force to link params
			//
			tss->m_ShadowReceiveMaterial    = (CKMaterial*)ctx->CreateObject(CKCID_MATERIAL, "ReceiveShadowMap", beh->IsDynamic()?CK_OBJECTCREATION_DYNAMIC:CK_OBJECTCREATION_NONAMECHECK);
			tss->m_ShadowReceiveMaterial->ModifyObjectFlags(CK_OBJECT_NOTTOBELISTEDANDSAVED,0);
			tss->m_ShadowReceiveMaterial->SetShader(shShader);
			//tss->m_ShadowReceiveMaterial->GetMaterialShader(TRUE); // force to link params
			//
			tss->m_LitShadowReceiveMaterial = (CKMaterial*)ctx->CreateObject(CKCID_MATERIAL, "ReceiveLitShadowMap", beh->IsDynamic()?CK_OBJECTCREATION_DYNAMIC:CK_OBJECTCREATION_NONAMECHECK);
			tss->m_LitShadowReceiveMaterial->ModifyObjectFlags(CK_OBJECT_NOTTOBELISTEDANDSAVED,0);
			tss->m_LitShadowReceiveMaterial->SetShader(shShader);			
			//tss->m_LitShadowReceiveMaterial->GetMaterialShader(TRUE); // force to link params
			//
			tss->m_ShadowMapFormat = shFormat;
			tss->m_ReceiverAttribute= att;
			tss->m_Camera->SetAspectRatio(1,1);
			//
			tss->m_ShadowReceiveTechOverride = (CKSTRING)behcontext.Behavior->GetLocalParameterReadDataPtr(SettingShadowMapReceiveTechniqueOverride);
		}
		break;
		//
		case CKM_BEHAVIORSETTINGSEDITED:
		{
			ShadowMapCasterStruct *tss = (ShadowMapCasterStruct*) beh->GetLocalParameterWriteDataPtr(0);
			tss->m_ShadowReceiveTechOverride = (CKSTRING)behcontext.Behavior->GetLocalParameterReadDataPtr(SettingShadowMapReceiveTechniqueOverride);
		}
		break;
		//
		case CKM_BEHAVIORDELETE:
		{
			ShadowMapCasterStruct *tss = (ShadowMapCasterStruct*) beh->GetLocalParameterWriteDataPtr(0);
			if (!tss) break;						
			// now we remove the ShadowMapCaster channel
			RemoveReceiverShadowChannels(tss, behcontext.Context);
			//		
			CKDestroyObject(tss->m_ShadowMap);
			CKDestroyObject(tss->m_Camera);
			CKDestroyObject(tss->m_ShadowReceiveMaterial);
			CKDestroyObject(tss->m_LitShadowReceiveMaterial);		
			CKDestroyObject(tss->m_RenderShadowMapMaterial);
			//
			tss->~ShadowMapCasterStruct(); // destroy the object in place
		}
		break;
		case CKM_BEHAVIORPRESAVE:
		case CKM_BEHAVIORPAUSE:
		{
			ShadowMapCasterStruct *tss = (ShadowMapCasterStruct*) beh->GetLocalParameterWriteDataPtr(0);
			RemoveReceiverShadowChannels(tss, behcontext.Context);		  
		}
		break;
	}
	return CKBR_OK;
}


/*

#pragma todo("Gerer et tester le cas du fog")

#pragma todo("Lorsqu'on copie un mesh, ses channel sont copiés !! il faut empécher ça dans le cas des ombres, car risque de crash -> ajouter un flag par channel")

#pragma todo("Ajouter une sortie 'changement de device'")

#pragma todo("Empecher d'afficher les technique sur la droite pour le builtin shadow shader")

#pragma todo("Quant il y a plusieurs taps, on sette des constantes en trop à travers l'api .... voir si ça va poser des prb en cg ...")

#pragma todo("Setup du shader : ne pas le faire par instance")

#pragma todo("Ajouter un facteur supplémentaire lorsqu'on utilise light factors ? ")

#pragma todo("Tester ce que ça fait avec des tailles invalides pour la shadow map")

#pragma todo("Checker que la couleur est bonne pour les border color")

#pragma todo("Progressive mesh : tester cas de projection sur et depuis un progressive mesh")

#pragma todo("Ajouter une option pour savoir quels sont les receivers ??")

#pragma todo("Ajouter une taille pour les shadow map parallel ? (non, authoriser de mettre le projecteur sur une camera, cependant, prb si on utilise ça avec les meaning)")

#pragma todo("Enlever le champ 'Light' pour les shadow map projector")

#pragma todo("Tester projection sur un objet avec plusieurs materiau")

#pragma todo("VXCHANNEL_USEORIGINALMESHVB : possibilité d'optimiser si seulement une partie du mesh est utilisée ... il faut eviter de rampper les indices dans VxMaterialChannel::CreateIndicesPrimitives")

#pragma todo("Clipping au scissor pour l'affichage des channel ?")

#pragma todo("Mettre une option pour commencer l'attenuation directionelle à partir du shadow caster")

#pragma todo("Lit shadows : forcer à l'appliquer tout le temps ?? Fournir des flags pour caster & receiver ? ")

#pragma todo("Projection sur des objets alpha testés : par default faire un zequal")

#pragma todo("Near plane clip dist -> l'augmenter et vérifier que ça clip bien le frustum ")

#pragma todo("Near plane clip dist -> vérifier que ça clip bien les fragments ... ")

#pragma todo("Ajouter dans la doc l'export des nouvelle propriétés des materiaux (alpha test)")

#pragma todo("Render des materiaux dans las shadowmap : gerer le cas où alpha test et texture non filtrée ? ")

#pragma todo("Pour gagner de la place lorsqu'on fait un rendu dans une depth map, utiliser un format plus compact : couleurs 16 bits")

#pragma todo("Optimiser le filtrage dans le cas avec un seul tap... ou alors utiliser une texture de lookup pour le filtrage")

#pragma todo("Tester comment ça se comporte si la dll des shaders n'est pas présente ... ")

#pragma todo("Verifier qu'il n'y a pas de read back en mémoire système après le rendu de la shadow map (framerate bas)")

#pragma todo("GetTechIndexByName cré des chaines à la volée .... voir quel est le cout")

#pragma todo("affichage du shadow frustum ne marche pas avec un shadow projector")

#pragma todo("Tester compile avec l'option NO_SHADER")

#pragma todo("Verifier qu'il n'y a pas des alloc pendant l'exécution qui réduirai les perfs")

#pragma todo("A Preciser dans la doc : limitation du support de l'alpha test à Greater Equal...")

#pragma todo("Cas d'un occluder avec un melange de materiau alpha testé et d'autres non -> ajouter ça dans les acceptance tests")

#pragma todo("Cas d'un receiver avec un melange de materiau alpha testé et d'autres non  -> ajouter ça dans les acceptance tests")

#pragma todo("tester code channel : setIndicesByMaterial dans le cas ou on a pas mis le flag use_original_vb ...")

#pragma todo("tester cas ou on diminue le nombre de faces sur un mesh multi materiau")

#pragma todo("Cas où on modifie un materiau en cours de route sur un receiver : les valeurs d'alpha test peuvent devenir fausse à ce moment ...")

#pragma todo("Enlever les vertex color par channel ... ne serve plus")

#pragma todo("Tester que la callback ShadowCasterAttributeCallback est bien appellée lorsqu'on enlève l'attribut shadow receiver à un objet ...")

#pragma todo("m_MaterialClass dans CKMaterialShader -> censer dire si un material de shader est transparent, mais pas utilisé pour l'instant")

#pragma todo("tester le code après // Modification of the vb will occur, so the final indices of the channel won't be those of the mesh (A new vb will be created for this channel))")

#pragma todo("cas de receiver en double sided : n'apparait que d'un coté ...")

#pragma todo("Cas d'un objet mi-opaque mi transparent")

#pragma todo("Tester davantage les mesh multi materiau")

#pragma todo("Lorsqu'une technique n'est pas supportée, cleaner les channels si on les a modifiés puis sortir")

*/


#endif  // #ifndef NO_SHADER

