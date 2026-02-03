/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//		            Send Message
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "precomp.h"

CKObjectDeclaration	*FillBehaviorSendMessageDecl();
CKERROR CreateSendMessageProto(CKBehaviorPrototype **);
int SendMessage(const CKBehaviorContext& behcontext);
CKERROR SendMessageCB(const CKBehaviorContext& behcontext);

CKObjectDeclaration	*FillBehaviorSendMessageDecl()
{
	CKObjectDeclaration *od = CreateCKObjectDeclaration("Send Message");	
	od->SetDescription("Sends a Message to a 3D Entity.");
	/* rem:
	<SPAN CLASS=in>In: </SPAN>triggers the process.<BR>
	<SPAN CLASS=out>Out: </SPAN>is activated when the process is completed.<BR>
	<BR>
	<SPAN CLASS=pin>Message: </SPAN>message to send. You can create your own message (enter any string you want)<BR>
	<SPAN CLASS=pin>Dest: </SPAN>3D Entity to send the message to.<BR>
	<BR>
	You can bind data with your message, by adding Input Parameters to the "Send Message" building block.<BR> 
	These data will be retrieved by using the "Get Message Data" building block.<BR>
	<BR>
	Useful to trigger building blocks when some special event occurs on a different script than the current one.<BR>
	<BR>
	See also: Broadcast Message, Get Message Data, Send Message To Group, Wait Message.<BR>
	*/
  /* warning:
  - Message are received one behavioral frame after being sent.<BR>
  */
	od->SetCategory("Logics/Message");
	od->SetType( CKDLL_BEHAVIORPROTOTYPE);
	od->SetGuid(CKGUID(0xa20e8d5b, 0xdf002150));
	od->SetAuthorGuid(VIRTOOLS_GUID);
	od->SetAuthorName("Virtools");
	od->SetVersion(0x00010000);
	od->SetCreationFunction(CreateSendMessageProto);
	od->SetCompatibleClassId(CKCID_BEOBJECT);
	return od;
}


CKERROR CreateSendMessageProto(CKBehaviorPrototype **pproto)
{
	CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Send Message");
	if(!proto) return CKERR_OUTOFMEMORY;

	proto->DeclareInput("In");
	proto->DeclareOutput("Out");
	
	proto->DeclareInParameter("Message", CKPGUID_MESSAGE, "OnClick");
	proto->DeclareInParameter("Dest", CKPGUID_BEOBJECT );

	proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
	proto->SetBehaviorFlags((CK_BEHAVIOR_FLAGS)( CKBEHAVIOR_VARIABLEPARAMETERINPUTS | CKBEHAVIOR_MESSAGESENDER | CKBEHAVIOR_TARGETABLE));
	proto->SetFunction(SendMessage);
	proto->SetBehaviorCallbackFct(SendMessageCB);

	*pproto = proto;
	return CK_OK;

}


int SendMessage(const CKBehaviorContext& behcontext)
{
	CKBehavior* beh = behcontext.Behavior;
	CKMessageManager* mm = behcontext.MessageManager;
	CKContext* ctx = behcontext.Context;

	CKBeObject* sender=(CKBeObject*)beh->GetTarget();
  if( !sender ) return CKBR_OWNERERROR;

	beh->ActivateInput(0,FALSE);
	beh->ActivateOutput(0);
	
	int Msg=-1;
	beh->GetInputParameterValue(0,&Msg);
	
	CKBeObject *beo_dest = (CKBeObject*) beh->GetInputParameterObject(1);
	
	CKMessage *msg = mm->SendMessageSingle(Msg,beo_dest,sender);
	if(!msg)
		return CKBR_PARAMETERERROR;
		

  int count = beh->GetInputParameterCount();
  CKParameterIn* tpin;
  for(int i=2 ; i<count ; i++) {
		tpin=(CKParameterIn*)beh->GetInputParameter(i);
		if(tpin) msg->AddParameter(tpin->GetRealSource());
	}

	return CKBR_OK;
}

CKERROR SendMessageCB(const CKBehaviorContext& behcontext)
{
	CKBehavior* beh = behcontext.Behavior;
	CKBeObject *beo = (CKBeObject *)beh->GetTarget();
	if (!beo) {
		return CKBR_OWNERERROR;
	}
  
	if (behcontext.CallbackMessage==CKM_BEHAVIOREDITED) {
		CKParameterIn* pin = beh->GetInputParameter(0);
		if (!pin) {
			CKBehavior* pbeh = beh;
			XString name;
			while ((pbeh=pbeh->GetParent())) {
				name << pbeh->GetName() << "->";
			}
			name << beh->GetName();

			XString str;
			str << '[' << name << "] : failed to retrieve first input parameter";
			behcontext.Context->OutputToConsole(str.Str(),TRUE);
			return CKBR_PARAMETERERROR;
		}
		
		if (pin->GetGUID()!=CKPGUID_MESSAGE) {
			pin->SetGUID(CKPGUID_MESSAGE,FALSE);

			CKBehavior* pbeh = beh;
			XString name;
			while ((pbeh=pbeh->GetParent())) {
				name << pbeh->GetName() << "->";
			}
			name << beh->GetName();

			XString str;
			str << '[' << name << "] : first input parameter type must be \"Message\"!";
			behcontext.Context->OutputToConsole(str.Str(),TRUE);
		}

		pin = beh->GetInputParameter(1);
		if (!pin) {
			CKBehavior* pbeh = beh;
			XString name;
			while ((pbeh=pbeh->GetParent())) {
				name << pbeh->GetName() << "->";
			}
			name << beh->GetName();

			XString str;
			str << '[' << name << "] : failed to retrieve second input parameter";
			behcontext.Context->OutputToConsole(str.Str(),TRUE);
			return CKBR_PARAMETERERROR;
		}
	
		if (!behcontext.ParameterManager->IsDerivedFrom(pin->GetGUID(),CKPGUID_BEOBJECT)) {
			pin->SetGUID(CKPGUID_BEOBJECT,FALSE);

			CKBehavior* pbeh = beh;
			XString name;
			while ((pbeh=pbeh->GetParent())) {
				name << pbeh->GetName() << "->";
			}
			name << beh->GetName();

			XString str;
			str << '[' << name << "] : second input parameter type must derived from \"BeObject\"!";
			behcontext.Context->OutputToConsole(str.Str(),TRUE);
		}
	}

	return CKBR_OK;
}