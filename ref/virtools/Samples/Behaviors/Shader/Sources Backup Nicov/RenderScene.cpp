#include "stdafx.h"
#include "RTView.h"

#define RENDERSCENE_GUID	CKGUID(0x3f3c5b66,0x2ab81a45)

//-----------------------------------------------------------------------------
enum
{
	PARAM_VIEW = 0,
	PARAM_RENDEROPTIONS,
	PARAM_BGCOLOR,
	PARAM_BGTEXTURE,
	PARAM_CAMERA,
	PARAM_FACEBYFACE,
	PARAM_UPDATESYSTEMMEMORY,
	PARAM_OVERIDINGMATERIAL,
	PARAM_ORIENTATIONREFERENTIAL
};

//-----------------------------------------------------------------------------
enum
{
	PARAM_HOMOGENEOUSVIEW = 0,
	PARAM_RTCOUNT,
};

#define MAXRT_COUNT 4

//-----------------------------------------------------------------------------
void ConvertToFullSizeIfInvalid( RTView& rtview, CKRenderContext* rc=NULL, BOOL homogen=FALSE );
void ComputeViewRectFromCameraRatio( VxRect& oViewRect, CKCamera& iCam, VxRect& iWindowRect );

int GetCurrentRTCount( CKBehavior* beh )
{
	int viewCount=1;
	while( 1 ){
		CKParameterIn* pin = beh->GetInputParameter( PARAM_VIEW + viewCount );
		if( !pin || pin->GetGUID()!=CKPGUID_TEXTURE ) break;
		++viewCount;
	}
	return viewCount;
}

/***********************************************/
//	MAIN
/***********************************************/
int RenderScene(const CKBehaviorContext& behcontext)
{
	CKBehavior* beh = behcontext.Behavior;
	
	//--- Get Previous View Count
	int decal = GetCurrentRTCount( beh )-1;

	beh->ActivateInput(0, FALSE);
	beh->ActivateOutput(0);
	
	CKParameterIn* pin = beh->GetInputParameter( PARAM_VIEW );
	if( !pin || !pin->GetRealSource() ) return CKBR_PARAMETERERROR;
	
	//--- Read Final RT View
	RTView rtview( pin->GetRealSource() );

	//--- There MUST be a texture !
	if( !rtview.tex ){
		behcontext.Context->OutputToConsoleEx( "Render Scene In RTView BB: only works with a valid texture in the RTView." );
		return CKBR_PARAMETERERROR;
	}
	//--- Check if user want to see texture in system memory
	CKBOOL updateSystem = FALSE;
	beh->GetInputParameterValue(decal+PARAM_UPDATESYSTEMMEMORY, &updateSystem );

	//--- Force upload to video memory
	CKRenderContext*	rc = behcontext.CurrentRenderContext;
	rtview.tex->EnsureVideoMemory(rc);
	
	//--- View Rect is homogeneous ?
	BOOL homogen = FALSE;
	beh->GetLocalParameterValue( PARAM_HOMOGENEOUSVIEW, &homogen );

	//--- Get Wanted Render Options
	CKDWORD prevropt = rc->GetCurrentRenderOptions();
	CKDWORD ropt = prevropt;
	beh->GetInputParameterValue(decal+PARAM_RENDEROPTIONS, &ropt );
	
	//--- Check Rect size
	CKCamera* oldCam = rc->GetAttachedCamera();
	
	if( ropt&CK_RENDER_USECAMERARATIO ){
		homogen = TRUE;
		VxRect texRect( 0, 0, 256, 256 );
		if( rtview.tex ) texRect.SetCorners( 0.0f, 0.0f, 
			(float)rtview.tex->GetWidth(), (float)rtview.tex->GetHeight() );
		ComputeViewRectFromCameraRatio( rtview.rect, *oldCam, texRect );
	}
	ConvertToFullSizeIfInvalid( rtview, NULL, homogen );

	//--- Remove present command
	ropt &= ~CK_RENDER_DOBACKTOFRONT;

	//--- Set Render Target and View Rect
	VxRect oldRect;
	rc->GetViewRect( oldRect );

	VxMatrix oldViewMat;
	oldViewMat = rc->GetViewTransformationMatrix();

	int currentRTCount = GetCurrentRTCount(beh);

	
	if(!rtview.tex->IsCubeMap() ){

		rc->SetRenderTarget( rtview.tex );
	
		if(currentRTCount>1){
			int rtIndex = 1;
			for(int i=PARAM_VIEW+1;i<PARAM_VIEW+currentRTCount;i++){

				CKTexture *tex = (CKTexture *) beh->GetInputParameterObject(i);
				rc->SetRenderTarget(tex, rtIndex++);

			}
		}
	}

	rc->SetViewRect( rtview.rect );
	
	//--- Get Desired camera
	CKCamera* cam = (CKCamera*)beh->GetInputParameterObject(decal+ PARAM_CAMERA );
	if( !cam ){
		if( oldCam ){
			cam = oldCam;
		} else {
			rc->GetCKContext()->OutputToConsole("Render Scene In RTView BB: There is no camera attached to the Render Context");
			return CKBR_GENERICERROR;
		}
	}

	DWORD prevCamFlag = cam->GetFlags();
	
	//--- Prevent AttachViewpointToCamera() to override our nice ViewRect
	cam->SetFlags(prevCamFlag & ~CK_3DENTITY_CAMERAIGNOREASPECT);
	
	rc->AttachViewpointToCamera( cam );
	
	cam->SetFlags(prevCamFlag);
	

	//--- Set Background Material's Texture And Color
	CKMaterial* bgMat = rc->GetBackgroundMaterial();
	
	VxColor oldBgColor = bgMat->GetDiffuse();
	VxColor bgColor(0,0,0,0);
	beh->GetInputParameterValue(decal+PARAM_BGCOLOR, &bgColor );
	bgMat->SetDiffuse( bgColor );
	
	CKTexture* oldBgTex = bgMat->GetTexture();
	CKTexture* bgTex = (CKTexture*)beh->GetInputParameterObject(decal+PARAM_BGTEXTURE );
	bgMat->SetTexture( bgTex );
	
	//--- Get Overiding Material
	CKMaterial* overidingMaterial = (CKMaterial*)beh->GetInputParameterObject(decal+PARAM_OVERIDINGMATERIAL );
	if( overidingMaterial ) rc->SetOverriddenRendering( CK_OVERRIDE_MATERIAL, overidingMaterial );

	CK3dEntity* orientRef = (CK3dEntity*)beh->GetInputParameterObject( decal+PARAM_ORIENTATIONREFERENTIAL );

	//--- If Render Target is a Cube Map
	if( rtview.tex->IsCubeMap() ){
		//--- Compute the 6 Rotation Matrices
		VxMatrix Rotation[6]= {VxMatrix::Identity(),VxMatrix::Identity(),VxMatrix::Identity()
			,VxMatrix::Identity(),VxMatrix::Identity(),VxMatrix::Identity()	};
		
		//----- Referential directed to X axis
		Rotation[0][0].Set(0.0f	,0.0f ,-1.0f ,0.0f);
		Rotation[0][2].Set(1.0f	,0.0f , 0.0f ,0.0f);
		//----- Referential directed to -X axis
		Rotation[1][0].Set(0.0f	,0.0f , 1.0f ,0.0f);
		Rotation[1][2].Set(-1.0f,0.0f , 0.0f ,0.0f);
		//----- Referential directed to Y axis
		Rotation[2][1].Set(0.0f	,0.0f ,-1.0f ,0.0f);
		Rotation[2][2].Set(0.0f, 1.0f , 0.0f ,0.0f);
		//----- Referential directed to -Y axis
		Rotation[3][1].Set(0.0f	,0.0f , 1.0f ,0.0f);
		Rotation[3][2].Set(0.0f,-1.0f , 0.0f ,0.0f);
		//----- Referential directed to Z axis
		//----- Referential directed to -Z axis
		Rotation[5][0].Set(-1.0f,0.0f , 0.0f ,0.0f);
		Rotation[5][2].Set( 0.0f,0.0f ,-1.0f ,0.0f);
		
		BOOL RenderFaceByFace = FALSE;
		beh->GetInputParameterValue(decal+PARAM_FACEBYFACE, &RenderFaceByFace );
		
		//--- Storing Previous Camera Fov / Aspect Ratio / Target
		float oldFov = cam->GetFov();
		int asx,asy;
		cam->GetAspectRatio( asx, asy );
		CK3dEntity* oldTargetCam = cam->GetTarget();

		//--- Setting Camera Fov / Aspect Ratio adapted for CubeMap generation
		cam->SetFov( PI/2.0f );
		cam->SetAspectRatio( 1, 1 );
		cam->SetTarget( NULL );
		
		//--- Storing Previous Camera World Matrix
		VxMatrix OldCamMat = cam->GetWorldMatrix();
		VxMatrix OrientRefMat;
		if (orientRef)
			OrientRefMat = orientRef->GetWorldMatrix();
		VxVector Pos = OldCamMat[3];

		//--- Render Face by Face ?
		if( RenderFaceByFace ){

			int Current = rtview.tex->GetCurrentSlot();
			
			//--- Set Camera's Orientation adapted for CubeMap
			if( orientRef ) Rotation[Current] = OrientRefMat * Rotation[Current];
			Rotation[Current][3] = Pos;
			cam->SetWorldMatrix( Rotation[Current] );
			
			if( rc->SetRenderTarget(rtview.tex,Current) ){

				//--- Render scene and update to system memory if needed
				rc->Render((CK_RENDER_FLAGS)ropt);
				if( updateSystem ) rtview.tex->VideoToSystemMemory();
			}
			//--- Increment CubeMap Slot
			rtview.tex->SetCurrentSlot((Current+1)%6);
			
		//--- Otherwise Render All Faces At Once
		} else {
			
			for( int a=0 ; a<6 ; ++a ){
				
				//--- Set Camera's Orientation adapted for CubeMap
				if( orientRef ) Rotation[a] = OrientRefMat * Rotation[a];
				Rotation[a][3] = Pos;
				cam->SetWorldMatrix( Rotation[a] );
				
				if( rc->SetRenderTarget(rtview.tex,a) ) {
					
					//--- Render scene and update to system memory if needed
					rc->Render((CK_RENDER_FLAGS)ropt);
					if( updateSystem ) rtview.tex->VideoToSystemMemory();
					
					//--- Restore rendering to default
					rc->SetRenderTarget(NULL);
				}
			}
		}
		//--- Restore Camera
		cam->SetWorldMatrix( OldCamMat );
		cam->SetFov( oldFov );
		cam->SetAspectRatio( asx, asy );
		cam->SetTarget( oldTargetCam );
			
		//--- If Render Target is not a Cube Map
	} else {
		//--- Render scene and update to system memory if needed
		rc->Render( (CK_RENDER_FLAGS)ropt );
		if( updateSystem ) rtview.tex->VideoToSystemMemory();
	}

	//--- Restore stuff
	if( overidingMaterial ) rc->SetOverriddenRendering( CK_OVERRIDE_NONE );
	
	if( oldCam ) rc->AttachViewpointToCamera( oldCam );
	CKDWORD version = beh->GetVersion();
	if (version >= 0x00020000)
		rc->SetViewTransformationMatrix(oldViewMat);
	rc->ForceCameraSettingsUpdate();
	
	bgMat->SetDiffuse( oldBgColor );
	bgMat->SetTexture( oldBgTex );
	rc->SetRenderTarget( NULL );

	if(currentRTCount>1){
		int rtIndex = 0;
		for(int i=1;i<currentRTCount;i++){
			rc->SetRenderTarget(NULL,i);
		}
	}

	rc->SetViewRect( oldRect );
	
	return CKBR_OK;
}

/*************************************************************************/
// Call Back
/*************************************************************************/



CKERROR RenderSceneCallback(const CKBehaviorContext& behcontext)
{
	CKBehavior* beh = behcontext.Behavior;

	switch( behcontext.CallbackMessage ){
	
	
	case CKM_BEHAVIORLOAD:
		{
			if(!beh->GetLocalParameter(PARAM_RTCOUNT)){
				beh->CreateLocalParameter("Render Target Count",CKPGUID_INT);
				int one = 1;
				beh->SetLocalParameterValue(PARAM_RTCOUNT,&one);
			}
		} break;

	case CKM_BEHAVIORSETTINGSEDITED:
		{
			//--- Get Wanted View Count
			int wantedRTCount = 1;
			beh->GetLocalParameterValue( PARAM_RTCOUNT, &wantedRTCount );

			//--- Get Previous View Count
			int currentRTCount = GetCurrentRTCount( beh );

			if( currentRTCount != wantedRTCount ){

				//--- Limit View Count
				if( wantedRTCount<1 ) wantedRTCount = 1;
				if( wantedRTCount>MAXRT_COUNT ) wantedRTCount = MAXRT_COUNT;

				beh->SetLocalParameterValue( PARAM_RTCOUNT, &wantedRTCount );

				//--- Destroy pIns beyond "View Current"
				for(int i=1;i<MAXRT_COUNT;){
					CKParameterIn* pin =  beh->GetInputParameter(i);
					if(pin->GetGUID() == CKPGUID_TEXTURE)
						if(i>=wantedRTCount)
							CKDestroyObject( beh->RemoveInputParameter(i) );
						else
							i++;
					else
						break; 
				}
			
				//--- Create missing view pIns
				char pInName[8];
				for( int a=currentRTCount ; a<wantedRTCount ; ++a ){
					sprintf( pInName, "RT %d", a );
					beh->InsertInputParameter(PARAM_VIEW+a,behcontext.Context->CreateCKParameterIn(pInName, CKPGUID_TEXTURE));
				}
			}
		   			
		} break;
	}
	return CKBR_OK; 	
}



/***********************************************/
//	PROTO
/***********************************************/
CKERROR CreateRenderSceneProto(CKBehaviorPrototype **pproto)
{
	CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Render Scene In RT View");
	if(!proto) return CKERR_OUTOFMEMORY;
	
	proto->DeclareInput("In");
	proto->DeclareOutput("Out");
	
	proto->DeclareInParameter("Target View", CKPGUID_RTVIEW);
	proto->DeclareInParameter("Render Options", CKPGUID_RENDEROPTIONS, "Background Sprites,Clear ZBuffer,Clear Stencil Buffer,Clear Back Buffer");
	proto->DeclareInParameter("Background Color", CKPGUID_COLOR);
	proto->DeclareInParameter("Background Texture", CKPGUID_TEXTURE);
	proto->DeclareInParameter("Camera", CKPGUID_CAMERA );
	proto->DeclareInParameter("(CubeMap) Render Face by Face",CKPGUID_BOOL,"FALSE");
	proto->DeclareInParameter("Update System Memory",CKPGUID_BOOL,"FALSE");
	proto->DeclareInParameter("Overiding Material",CKPGUID_MATERIAL);
	proto->DeclareInParameter("Orientation Referential",CKPGUID_3DENTITY);

	proto->DeclareSetting("Viewport is Homogeneous",CKPGUID_BOOL, "FALSE");
	proto->DeclareSetting("Render Target Count",CKPGUID_INT, "1");
	
	proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
	proto->SetFunction(RenderScene);

	proto->SetBehaviorCallbackFct( RenderSceneCallback,CKCB_BEHAVIORLOAD | CKCB_BEHAVIORSETTINGSEDITED);

	*pproto = proto;
	return CK_OK;
}

/***********************************************/
//	DECLARATION
/***********************************************/
CKObjectDeclaration	*FillBehaviorRenderScene()
{
	CKObjectDeclaration *od = CreateCKObjectDeclaration("Render Scene In RT View");	
	od->SetDescription("Renders the scene into a RenderTarget View");
	od->SetCategory("Shaders/Rendering");
	od->SetType(CKDLL_BEHAVIORPROTOTYPE);
	od->SetGuid(RENDERSCENE_GUID);
	od->SetAuthorGuid(VIRTOOLS_GUID);
	od->SetAuthorName("Virtools");
	od->SetVersion(0x00020000);
	od->SetCreationFunction(CreateRenderSceneProto);
	od->SetCompatibleClassId(CKCID_BEOBJECT);
	return od;
}
