/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//		            Set Two Lighting
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "precomp.h"


CKObjectDeclaration	*FillBehaviorSetTwoSidedLightingDecl();
CKERROR CreateSetTwoSidedLightingProto(CKBehaviorPrototype **);
int SetTwoSidedLighting(const CKBehaviorContext& behcontext);


CKObjectDeclaration	*FillBehaviorSetTwoSidedLightingDecl()
{
	CKObjectDeclaration *od = CreateCKObjectDeclaration("Set Both Sided Lighting");	
	od->SetDescription("Flip normals of vertices of faces that doesn't face the camera during lighting.");	
	od->SetCategory("Materials-Textures/Basic");
	od->SetType( CKDLL_BEHAVIORPROTOTYPE);
	od->SetGuid(CKGUID(0x20a029e8, 0x15d54575));
	od->SetAuthorGuid(VIRTOOLS_GUID);
	od->SetAuthorName("Virtools");
	od->SetVersion(0x00010000);
	od->SetCreationFunction(CreateSetTwoSidedLightingProto);
	od->SetCompatibleClassId(CKCID_MATERIAL);
	return od;
}


CKERROR CreateSetTwoSidedLightingProto(CKBehaviorPrototype **pproto)
{
	CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Set Both Sided Lighting");
	if(!proto) return CKERR_OUTOFMEMORY;

	proto->DeclareInput("In");
	proto->DeclareOutput("Out");
	
	proto->DeclareInParameter("Both Sided Lighting", CKPGUID_BOOL, "TRUE" );

	proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
	proto->SetFunction(SetTwoSidedLighting);
	proto->SetBehaviorFlags(CKBEHAVIOR_TARGETABLE);

	*pproto = proto;
	return CK_OK;
}


int SetTwoSidedLighting(const CKBehaviorContext& behcontext)
{
	CKBehavior* beh = behcontext.Behavior;

	// Set IO states
	beh->ActivateInput(0,FALSE);
	beh->ActivateOutput(0);

	CKMaterial *mat = (CKMaterial *) beh->GetTarget();
  if( !mat ) return CKBR_OWNERERROR;
	
	// Two sided ?
	CKBOOL k=TRUE;
	beh->GetInputParameterValue(0,&k);

	mat->SetTwoSidedLighting(k);
			
	return CKBR_OK;
}
