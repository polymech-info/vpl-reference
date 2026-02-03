enum CallBehaviorChange
{
	eCallBehavior_Attach,
	eCallBehavior_Edit,
	eCallBehavior_Detach,
};

void OnCallBehaviorChange(CKBehavior* iBeh,CallBehaviorChange iChange,CKBehavior* iTarget);
