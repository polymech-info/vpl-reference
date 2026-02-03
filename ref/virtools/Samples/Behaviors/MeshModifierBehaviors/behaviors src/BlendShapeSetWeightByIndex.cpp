/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//		            BlendShapeSetWeightByIndex
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKALl.h"


CKERROR CreateBlendShapeSetWeightByIndexProto(CKBehaviorPrototype **);
int BlendShapeSetWeightByIndex(const CKBehaviorContext& behcontext);

CKObjectDeclaration	*FillBehaviorBlendShapeSetWeightByIndexDecl()
{

	CKObjectDeclaration *od = CreateCKObjectDeclaration("Set Blend Shape Weight By Index");
	od->SetDescription("Set the weight of a blend shape by its index");	
	od->SetCategory("Mesh Modifications/Blend shapes");
	od->SetType(CKDLL_BEHAVIORPROTOTYPE);
	od->SetGuid(CKGUID(0x7bd3596e, 0x49065736));
	od->SetAuthorGuid(CKGUID());
	od->SetAuthorName("Virtools");
	od->SetVersion(0x00010000);
	od->SetCreationFunction(CreateBlendShapeSetWeightByIndexProto);
	od->SetCompatibleClassId(CKCID_3DENTITY);
	return od;
}

CKERROR CreateBlendShapeSetWeightByIndexProto(CKBehaviorPrototype **pproto)
{
	CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Set Blend Shape Weight By Index");
	if(!proto) return CKERR_OUTOFMEMORY;

	proto->DeclareInput("In");
	proto->DeclareOutput("Out");

	proto->DeclareInParameter("Blend Shape Index", CKPGUID_INT);
	proto->DeclareInParameter("Blend Shape Weight", CKPGUID_FLOAT);

	proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
	proto->SetFunction(BlendShapeSetWeightByIndex);
	proto->SetBehaviorFlags(CKBEHAVIOR_TARGETABLE);

	*pproto = proto;
	return CK_OK;

}


int BlendShapeSetWeightByIndex(const CKBehaviorContext& behcontext)
{
	CKBehavior* beh = behcontext.Behavior;

	beh->ActivateInput(0,FALSE);
	beh->ActivateOutput(0);

	CK3dEntity* ent = (CK3dEntity*)beh->GetTarget();
	if( !ent ) return CKBR_OWNERERROR;
	int bsIndex;
	float bsWeight;
	beh->GetInputParameterValue(0, &bsIndex);
	beh->GetInputParameterValue(1, &bsWeight);	
	ent->SetBlendShapeWeightByIndex(bsIndex, bsWeight);
	return CKBR_OK;
}
