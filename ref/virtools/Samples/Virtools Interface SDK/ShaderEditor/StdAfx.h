// stdafx.h : include file for standard system include files,
//  or project specific include files that are used frequently, but
//      are changed infrequently
//

#pragma once

#define VC_EXTRALEAN		// Exclude rarely-used stuff from Windows headers

#include <afxwin.h>         // MFC core and standard components
#include <afxext.h>         // MFC extensions

#ifndef _AFX_NO_OLE_SUPPORT
#include <afxole.h>         // MFC OLE classes
#include <afxodlgs.h>       // MFC OLE dialog classes
#include <afxdisp.h>        // MFC Automation classes
#endif // _AFX_NO_OLE_SUPPORT

 
#ifndef _AFX_NO_DB_SUPPORT
#include <afxdb.h>			// MFC ODBC database classes
#endif // _AFX_NO_DB_SUPPORT

#ifndef _AFX_NO_DAO_SUPPORT
#include <afxdao.h>			// MFC DAO database classes
#endif // _AFX_NO_DAO_SUPPORT

#include <afxdtctl.h>		// MFC support for Internet Explorer 4 Common Controls
#ifndef _AFX_NO_AFXCMN_SUPPORT
#include <afxcmn.h>			// MFC support for Windows Common Controls
#endif // _AFX_NO_AFXCMN_SUPPORT


#define MAX_SHADER_USEBBY_COUNT	50
#define IDC_SHADER_USEDBY_MATERIAL_END		(IDC_SHADER_USEDBY_MATERIAL_BEGIN+MAX_SHADER_USEBBY_COUNT)

#define MAX_SHADER_MANAGER_TYPE				2
#define IDC_SECONDARY_EDITOR_BEGIN			5000
#define IDC_SECONDARY_EDITOR_END			(IDC_SECONDARY_EDITOR_BEGIN+MAX_SHADER_MANAGER_TYPE)

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

//PLUGIN PRECOMPILED HEADER INCLUDED
#include "CKAll.h"
#include "VIControls.h"
#include "CKControlsAll.h"
#include "VEP_All.h"
#include "resource.h"