/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//		            BlendShapeSetWeightByName
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKALl.h"


CKERROR CreateBlendShapeSetWeightByNameProto(CKBehaviorPrototype **);
int BlendShapeSetWeightByName(const CKBehaviorContext& behcontext);

CKObjectDeclaration	*FillBehaviorBlendShapeSetWeightByNameDecl()
{

	CKObjectDeclaration *od = CreateCKObjectDeclaration("Set Blend Shape Weight By Name");
	od->SetDescription("Set the weight of a blend shape by its name");	
	od->SetCategory("Mesh Modifications/Blend shapes");
	od->SetType(CKDLL_BEHAVIORPROTOTYPE);
	od->SetGuid(CKGUID(0x7ad1eff, 0x32740c07));
	od->SetAuthorGuid(CKGUID());
	od->SetAuthorName("Virtools");
	od->SetVersion(0x00010000);
	od->SetCreationFunction(CreateBlendShapeSetWeightByNameProto);
	od->SetCompatibleClassId(CKCID_3DENTITY);
	return od;
}

CKERROR CreateBlendShapeSetWeightByNameProto(CKBehaviorPrototype **pproto)
{
	CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Set Blend Shape Weight By Name");
	if(!proto) return CKERR_OUTOFMEMORY;

	proto->DeclareInput("In");
	proto->DeclareOutput("Out");

	proto->DeclareInParameter("Blend Shape Name", CKPGUID_STRING);
	proto->DeclareInParameter("Blend Shape Weight", CKPGUID_FLOAT);

	proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
	proto->SetFunction(BlendShapeSetWeightByName);
	proto->SetBehaviorFlags(CKBEHAVIOR_TARGETABLE);

	*pproto = proto;
	return CK_OK;

}


int BlendShapeSetWeightByName(const CKBehaviorContext& behcontext)
{
	CKBehavior* beh = behcontext.Behavior;

	beh->ActivateInput(0,FALSE);
	beh->ActivateOutput(0);

	CK3dEntity* ent = (CK3dEntity*)beh->GetTarget();
	if( !ent ) return CKBR_OWNERERROR;
	CKSTRING bsName = (CKSTRING)beh->GetInputParameterReadDataPtr(0);	
	float bsWeight;
	beh->GetInputParameterValue(1, &bsWeight);	
	ent->SetBlendShapeWeightByName(bsName, bsWeight);
	return CKBR_OK;
}
