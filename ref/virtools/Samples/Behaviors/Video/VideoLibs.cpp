/*************************************************************************/
/*	File : VideoLibs.cpp												 */
/*	Author :  Leïla AIT	KACI											 */
/*																		 */
/*	Virtools SDK 														 */
/*	Copyright (c) Virtools 2005, All Rights Reserved.					 */
/*************************************************************************/
#include "CKAll.h"


////////////////////////////////////////////
// Debug and Release Extensions
////////////////////////////////////////////
#ifdef NDEBUG
#define LIB_VERSION ".lib"
#else
#define LIB_VERSION "D.lib"
#endif


////////////////////////////////////////////
// Virtols Libs
////////////////////////////////////////////
#if !defined(VX_LIB) && !defined(CK_LIB)
	#if _MSC_VER >= 1300
		#pragma comment( lib, "VxMath.lib"				)
		#pragma comment( lib, "CK2.lib"					)
	#else
		#pragma comment( lib, "VxMath"		LIB_VERSION	)
		#pragma comment( lib, "CK2"						)
	#endif
#endif


////////////////////////////////////////////
// Windows Libs
////////////////////////////////////////////
#pragma comment( lib, "Winmm.lib"				)
#pragma comment( lib, "kernel32.lib"			)
#pragma comment( lib, "user32.lib"				)
#pragma comment( lib, "gdi32.lib"				)
#pragma comment( lib, "advapi32.lib"			)
#pragma comment( lib, "shell32.lib"				)
#pragma comment( lib, "uuid.lib"				)
#pragma comment( lib, "comsupp.lib"				)
#pragma comment( lib, "user32.lib"				)
