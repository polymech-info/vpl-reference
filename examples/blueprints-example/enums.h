#pragma once

//------------------------------------------------------------------------------
//
//  Building Blocks
//
//------------------------------------------------------------------------------

/************************************************************
{filename:NH_BEHAVIOR_FLAGS}
Summary: Flags settings for behaviors.
Remarks:
	+ When creating a prototype, you can precise various flags
	about how your behavior will act: whether it will send or receive message, 
	does the user may add inputs,outputs or parameters, is it active, etc. 

See also: NHBehaviorPrototype::SetBehaviorFlags,Behavior Prototype Creation
**********************************************************/
typedef enum NH_BEHAVIOR_FLAGS {
    NHBEHAVIOR_NONE							=0x00000000,	// Reserved for future use
    NHBEHAVIOR_ACTIVE						=0x00000001,	// This behavior is active
    NHBEHAVIOR_SCRIPT						=0x00000002,	// This behavior is a script
    NHBEHAVIOR_RESERVED1					=0x00000004,	// Reserved for internal use.
    NHBEHAVIOR_USEFUNCTION					=0x00000008,	// Behavior uses a function and not a graph
    NHBEHAVIOR_RESERVED2					=0x00000010,	// Reserved for internal use.
    NHBEHAVIOR_CUSTOMSETTINGSEDITDIALOG		=0x00000020,	// Behavior has a custom Dialog Box for settings edition .
    NHBEHAVIOR_WAITSFORMESSAGE				=0x00000040,	// Behavior is waiting for a message to activate one of its outputs
    NHBEHAVIOR_VARIABLEINPUTS				=0x00000080,	// Behavior may have its inputs changed by editing them
    NHBEHAVIOR_VARIABLEOUTPUTS				=0x00000100,	// Behavior may have its outputs changed by editing them
    NHBEHAVIOR_VARIABLEPARAMETERINPUTS		=0x00000200,	// Behavior may have its number of input parameters changed by editing them
    NHBEHAVIOR_VARIABLEPARAMETEROUTPUTS		=0x00000400,	// Behavior may have its number of output parameters changed by editing them
    NHBEHAVIOR_TOPMOST						=0x00004000,	// No other Behavior includes this one
    NHBEHAVIOR_BUILDINGBLOCK				=0x00008000,	// This Behavior is a building block. Automatically set by the engine when coming from a DLL.
    NHBEHAVIOR_MESSAGESENDER				=0x00010000,	// Behavior may send messages during its execution.
    NHBEHAVIOR_MESSAGERECEIVER				=0x00020000,	// Behavior may check messages during its execution.
    NHBEHAVIOR_TARGETABLE					=0x00040000,	// Behavior may be owned by a different object that the one to which its execution will apply.
    NHBEHAVIOR_CUSTOMEDITDIALOG				=0x00080000,	// This Behavior have a custom Dialog Box for parameters edition .
    NHBEHAVIOR_RESERVED0					=0x00100000,	// Reserved for internal use.
    NHBEHAVIOR_EXECUTEDLASTFRAME			=0x00200000,	// This behavior has been executed during last process. (Available only in profile mode )
    NHBEHAVIOR_DEACTIVATENEXTFRAME			=0x00400000,	// Behavior will be deactivated next frame
    NHBEHAVIOR_RESETNEXTFRAME				=0x00800000,	// Behavior will be reseted next frame
    NHBEHAVIOR_INTERNALLYCREATEDINPUTS		=0x01000000,	// Behavior execution may create/delete inputs
    NHBEHAVIOR_INTERNALLYCREATEDOUTPUTS		=0x02000000,	// Behavior execution may create/delete outputs
    NHBEHAVIOR_INTERNALLYCREATEDINPUTPARAMS	=0x04000000,	// Behavior execution may create/delete input parameters or change their type
    NHBEHAVIOR_INTERNALLYCREATEDOUTPUTPARAMS=0x08000000,	// Behavior execution may create/delete output parameters or change their type
    NHBEHAVIOR_INTERNALLYCREATEDLOCALPARAMS	=0x40000000,	// Behavior execution may create/delete local parameters or change their type
    NHBEHAVIOR_ACTIVATENEXTFRAME			=0x10000000,	// Behavior will be activated next frame
    NHBEHAVIOR_LOCKED						=0x20000000,	// Behavior is locked for utilisation in Virtools
    NHBEHAVIOR_LAUNCHEDONCE					=0x80000000,	// Behavior has not yet been launched...
}	NH_BEHAVIOR_FLAGS;            

//------------------------------------------------------------------------------
//
//  Parameters
//
//------------------------------------------------------------------------------

/*************************************************
{filename:NH_PARAMETERTYPE_FLAGS}
Summary:  Flags settings for new parameter types

Remarks:
+These flags specify special settings for a parameter type.
+Parameter may have a fixed or variable buffer size, some may be hidden
so that they are not displayed in the interface.
See also: NHParameterTypeDesc
*************************************************/
typedef enum NH_PARAMETERTYPE_FLAGS {
			NHPARAMETERTYPE_VARIABLESIZE =	   0x00000001,	// Size of the buffer stored by the parameter may change
			NHPARAMETERTYPE_RESERVED     =	   0x00000002,	// Reserved
			NHPARAMETERTYPE_HIDDEN		 =	   0x00000004,	// This parameter type should not be shown in the interface
			NHPARAMETERTYPE_FLAGS		 =	   0x00000008,	// This parameter type is a flag (See NHParameterManager::RegisterNewFlags)
			NHPARAMETERTYPE_STRUCT		 =	   0x00000010,	// This parameter type is a structure of parameters (See NHParameterManager::RegisterNewStructure)
			NHPARAMETERTYPE_ENUMS		 =	   0x00000020,	// This parameter type is an enumeration (See NHParameterManager::RegisterNewEnum)
			NHPARAMETERTYPE_USER		 =	   0x00000040,	// This parameter type is a user-defined one created in the interface
			NHPARAMETERTYPE_NOENDIANCONV =	   0x00000080,	// Do not try to convert this parameter buffer On Big-Endian processors (strings, void buffer have this flags)
			NHPARAMETERTYPE_TOSAVE		 =	   0x00000100,	// Temporary flag set in CKFile::EndSave(). This parameter type is to be saved in the SaveData callback of managers. Used in Parameter Manager (used user's flags & enums)
} NH_PARAMETERTYPE_FLAGS;

//----------------------------------------------------------////
// Data Array Flags and Enums              								////
//----------------------------------------------------------////

/************************************************
{filename:NH_BINARYOPERATOR}
Summary: Available operations between colums of a DataArray

See Also: CKDataArray::ColumnTransform, CKDataArray::ColumnsOperate
************************************************/
typedef enum NH_BINARYOPERATOR{
	NHADD	= 1,	// Addition
	NHSUB	= 2,	// Substraction
	NHMUL	= 3,	// Multiplication	
	NHDIV	= 4		// Division
} NH_BINARYOPERATOR;

/************************************************
{filename:NH_COMPOPERATOR}
Summary: Available comparisons between colums of a DataArray
Remarks:

See Also: CKDataArray::CreateGroup, CKDataArray::FindLine
************************************************/
typedef enum NH_COMPOPERATOR{
	NHEQUAL			= 1,	
	NHNOTEQUAL		= 2,
	NHLESSER		= 3,
	NHLESSEREQUAL	= 4,
	NHGREATER		= 5,
	NHGREATEREQUAL	= 6
} NH_COMPOPERATOR;

