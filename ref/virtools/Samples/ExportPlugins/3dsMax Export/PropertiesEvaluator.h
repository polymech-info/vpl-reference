//************************************************************************** 
//* PropertiesEvaluator.h	- Virtools File Exporter
//*
//* Francisco Cabrita - Copyright (c) Virtools 2001
//*
//* This file contain all the function used to evaluate
//* the Virtools Command used in User Defined Properties
//*
//***************************************************************************


class PropertiesEvaluator {
public:
	//--- Constructor / Destructor ---//
	PropertiesEvaluator( Export2Virtools *VirtoolsExporter, INode *node, Max2Nmo *max2nmo, CKObjectArray *generatedArray );
	~PropertiesEvaluator();

	//--- Evaluate
	int EvaluateBuffer( char *buf );
	
	// Convenient Function to Find a String
	int GetStringBetween( const char *debut, char *str, const char *fin );
	int GetStringBetweenExt( const char *debut, char *str, const char *fin );

	//--- members
	Export2Virtools *m_VirtoolsExporter;
	int m_CurrentLine;
	char *m_Ptr;
	char *m_Ptr_final;
	XString m_NmsPath;
	CK3dEntity *m_Ent;
	CKCharacter *m_Character;
	CKKeyedAnimation *m_GlobalAnimation;
	INode *m_Node;
	Max2Nmo *m_Max2Nmo;
	CKObjectArray *m_GeneratedArray;
};