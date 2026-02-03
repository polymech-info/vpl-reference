/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//		            CharacterGoTo
//
// version 0x00020000 addition : settings for message sent (joy_up, etc) instead of hardcoded buffer
// 
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "precomp.h"

#define PIN_TARGETOBJECT		0
#define PIN_DISTANCE			1
#define PIN_CHARACTERDIRECTION	2
#define PIN_LIMITANGLE			3
#define PIN_REVERSE				4

#define PSET_UP					1
#define PSET_DOWN				2
#define PSET_LEFT				3
#define PSET_RIGHT				4

CKERROR CreateCharacterGoToBehaviorProto(CKBehaviorPrototype **);
int DoCharacterGoTo(const CKBehaviorContext& behcontext);

CKObjectDeclaration	*FillBehaviorGoToDecl()
{
	CKObjectDeclaration *od = CreateCKObjectDeclaration("Character Go To");
	od->SetDescription("Make the character walk to a given object.");
	/* rem:
	<SPAN CLASS=in>In: </SPAN>triggers the process.<BR>
		<SPAN CLASS=in>Loop In: </SPAN>triggers the next step in a process loop.<BR> 
		<BR>
		<SPAN CLASS=out>Arrived:  </SPAN>is activated when the distance between the character and the Target Object is the same as the <SPAN CLASS=pin>Distance</SPAN> input parameter.<BR>
		<SPAN CLASS=out>No Object: </SPAN>is activated if the <SPAN CLASS=pin>Target Object</SPAN> does not exist.<BR>
		<SPAN CLASS=out>Loop Out:  </SPAN>is activated when the process needs to loop.<BR>
		<BR>
		<SPAN CLASS=pin>Target Object: </SPAN>destination object.<BR>
		<SPAN CLASS=pin>Distance: </SPAN>distance just before destination object where the character should stop.<BR>
		<SPAN CLASS=pin>Character Direction: </SPAN>character's frontal direction.<BR>
		<SPAN CLASS=pin>Limit Angle: </SPAN>angle limit between the character's direction and the destination object.<BR> 
		<BR>
		See Also: "Character Path Follow 2", "Character Path Follow".<BR>
		*/
		od->SetCategory("Characters/Movement");
	od->SetType(CKDLL_BEHAVIORPROTOTYPE);
	od->SetGuid(CKGUID(0x11223344, 0xaabbccdd));
	od->SetAuthorGuid(CKGUID());
	od->SetAuthorName("Virtools");
	od->SetVersion(0x00030000);
	od->SetCreationFunction(CreateCharacterGoToBehaviorProto);
	od->SetCompatibleClassId(CKCID_CHARACTER);
	return od;
}

CKERROR DaCharacterGoToCB(const CKBehaviorContext& behcontext)
{
	CKBehavior* beh = behcontext.Behavior;

	switch( behcontext.CallbackMessage )
	{
	case CKM_BEHAVIORCREATE:	
	case CKM_BEHAVIORLOAD:	
	case CKM_BEHAVIORREADSTATE:	
		{
			int tab[4];
			CKMessageManager *mm = behcontext.MessageManager;
			tab[0]=mm->AddMessageType("Joy_Up");
			tab[1]=mm->AddMessageType("Joy_Down");
			tab[2]=mm->AddMessageType("Joy_Left");
			tab[3]=mm->AddMessageType("Joy_Right");

			//v2
			if (beh->GetVersion()==0x00010000)
				beh->SetLocalParameterValue(0, (LPVOID) tab, 4 * sizeof(int));

			/*
			ce serait une possibilité d'auto update mais bon j'imagine que
				il faut que l'utilisateur soit au courant qu'y ai un changement de version

				int lcount = beh->GetLocalParameterCount();
			if (lcount<PSET_RIGHT)
			{
				CKParameterLocal* plocal = beh->RemoveLocalParameter(0);//remove the void buffer
				CKDestroyObject(plocal);
				plocal = beh->CreateLocalParameter("Up",CKPGUID_MESSAGE);
				plocal->ModifyObjectFlags(CK_PARAMETEROUT_SETTINGS,0);
				plocal = beh->CreateLocalParameter("Down",CKPGUID_MESSAGE);
				plocal->ModifyObjectFlags(CK_PARAMETEROUT_SETTINGS,0);
				plocal = beh->CreateLocalParameter("Left",CKPGUID_MESSAGE);
				plocal->ModifyObjectFlags(CK_PARAMETEROUT_SETTINGS,0);
				plocal = beh->CreateLocalParameter("Right",CKPGUID_MESSAGE);
				plocal->ModifyObjectFlags(CK_PARAMETEROUT_SETTINGS,0);

				lcount = beh->GetLocalParameterCount();

				beh->SetLocalParameterValue(PSET_UP,&tab[0]);
				beh->SetLocalParameterValue(PSET_DOWN,&tab[1]);
				beh->SetLocalParameterValue(PSET_LEFT,&tab[2]);
				beh->SetLocalParameterValue(PSET_RIGHT,&tab[3]);
			}
			*/
				return CKBR_OK;
		}
		break;

	case CKM_BEHAVIORDELETE:	
		{
			if (beh->GetVersion()==0x00010000)
			{
				CKDWORD d = 0;
				beh->SetLocalParameterValue(0,&d,sizeof(CKDWORD));
			}
			return CKBR_OK;
		}
		break;

	}
	return CKBR_OK;
}

CKERROR CreateCharacterGoToBehaviorProto(CKBehaviorPrototype **pproto)
{
	CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("Character Go To");
	if(!proto) return CKERR_OUTOFMEMORY;

	proto->DeclareInput("In");
	proto->DeclareInput("Loop In");

	proto->DeclareOutput("Arrived");
	proto->DeclareOutput("No Object");
	proto->DeclareOutput("Loop Out");

	proto->DeclareInParameter("Target Object",CKPGUID_3DENTITY);
	proto->DeclareInParameter("Distance",CKPGUID_FLOAT,"12");
	proto->DeclareInParameter("Character Direction",CKPGUID_DIRECTION,"X");
	proto->DeclareInParameter("Limit Angle",CKPGUID_ANGLE,"0:70");
	proto->DeclareInParameter("Reverse",CKPGUID_BOOL, "FALSE");

	//v1
	//proto->DeclareLocalParameter("Messages",CKPGUID_VOIDBUF);

	proto->DeclareSetting("Use Root bodypart orientation", CKPGUID_BOOL,"FALSE");

	//v2
	proto->DeclareSetting("Up",CKPGUID_MESSAGE, "Joy_Up");
	proto->DeclareSetting("Down",CKPGUID_MESSAGE, "Joy_Down");
	proto->DeclareSetting("Left",CKPGUID_MESSAGE, "Joy_Left");
	proto->DeclareSetting("Right",CKPGUID_MESSAGE, "Joy_Right");

	proto->SetBehaviorFlags((CK_BEHAVIOR_FLAGS)(CKBEHAVIOR_TARGETABLE|CKBEHAVIOR_MESSAGESENDER));
	proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);

	proto->SetFunction(DoCharacterGoTo);
	proto->SetBehaviorCallbackFct(DaCharacterGoToCB);
	*pproto = proto;
	return CK_OK;
}


int DoCharacterGoTo(const CKBehaviorContext& behcontext)
{
	CKBehavior* beh = behcontext.Behavior;

	//Set Input State
	if (beh->IsInputActive(0))
		beh->ActivateInput(0,FALSE);

	if (beh->IsInputActive(1))
		beh->ActivateInput(1,FALSE);

	CKCharacter *carac=(CKCharacter *)beh->GetTarget();
	if( !carac ) return CKBR_OWNERERROR;

	CK3dEntity *root=(CK3dEntity *)carac->GetRootBodyPart();

	// Get target
	CK3dEntity *target=(CK3dEntity *) beh->GetInputParameterObject(PIN_TARGETOBJECT);

	// Get minimum distance
	float distmin;
	beh->GetInputParameterValue(PIN_DISTANCE,&distmin);

	BOOL useRootOrientation=FALSE;
	if (beh->GetVersion()<0x00030000)
		beh->GetLocalParameterValue(1,&useRootOrientation);
	else
		beh->GetLocalParameterValue(0,&useRootOrientation);


	BOOL arrived=FALSE;

	if (target){
		int* tab=0;
		int tabtmp[4];
		//v1
		if (beh->GetVersion()==0x00010000)
			tab=(int *)beh->GetLocalParameterReadDataPtr(0);
		else//v2 or greater
		{
			for (int i=0;i<4;++i)
				beh->GetLocalParameterValue(PSET_UP+i,tabtmp+i);
			tab=tabtmp;
		}

		VxVector dist,up,dirx,dir,pos1(0,0,0),pos2(0,0,0);
		float angle1,angle2;


		CK3dEntity* orientationRef = useRootOrientation ? root : carac;  
		target->GetPosition(&pos2);

		if (root){
			int CharacterDirection=1;
			beh->GetInputParameterValue(PIN_CHARACTERDIRECTION,&CharacterDirection);

			root->GetPosition(&pos1);
			dist=pos2-pos1;
			dist.y=0.0f;
			float distance=(float)sqrt(dist.x*dist.x+dist.z*dist.z); 

			switch(CharacterDirection){
			case 1:
				orientationRef->GetOrientation(&dirx,&up,&dir);
				dirx = -dirx;
				break;
			case 2:
				{
					orientationRef->GetOrientation(&dirx,&up,&dir);
					dir = -dir;

				}
				break;
			case 3:
				orientationRef->GetOrientation(&up,&dir,&dirx);
				break;
			case 4:
				{
					orientationRef->GetOrientation(&up,&dir,&dirx);
					dir = -dir;
					dirx = -dirx;
				}
				break;
			case 5:
				orientationRef->GetOrientation(&dir,&up,&dirx);
				break;
			case 6:
				{
					orientationRef->GetOrientation(&dir,&up,&dirx);
					dir = -dir;
					dirx = -dirx;
				}
				break;
			}

			if (distance<=distmin){
				arrived=TRUE;	
			}else{				
				dirx.y=0;
				dir.y=0;
				dist/=distance;

				CKBOOL reverse = FALSE;
				beh->GetInputParameterValue(PIN_REVERSE, &reverse);
				if(reverse)
					dir = -dir;

				angle1=DotProduct(dir,dist);
				angle2=DotProduct(dirx,dist);

				float anglelimit = 1.22f;
				beh->GetInputParameterValue(PIN_LIMITANGLE,&anglelimit);
				float anglelimitcos = cosf(anglelimit);
				if (anglelimitcos>=0.98f) anglelimitcos = 0.98f;

				CKMessageManager *mm = behcontext.MessageManager;
				if (distance > distmin){
					if (angle1>anglelimitcos) {
						if (reverse)
						{
							mm->SendMessageSingle(tab[1],carac,carac);
						}
						else
						{
							mm->SendMessageSingle(tab[0],carac,carac);
						}
					}
				}

				if (angle1<=0.98f){
					if (angle2<0.0f) 
					{
						mm->SendMessageSingle(tab[2],carac,carac);
					}
					else	
					{
						mm->SendMessageSingle(tab[3],carac,carac);
					}
				} 

				if (distance<=distmin) arrived=TRUE;	
			}

			if (arrived)
			{
				beh->ActivateOutput(0);
				return CKBR_OK;
			}
			else
			{
				beh->ActivateOutput(2);
				return CKBR_OK;
			}
		}
	}
	beh->ActivateOutput(1);
	return CKBR_OK;
}


