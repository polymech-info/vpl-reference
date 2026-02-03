// ShaderEditor.h : main header file for the ShaderEDITOR DLL
//

#if !defined(AFX_ShaderEDITOR_H__3624EAF8_CD68_470D_B536_AD5DFB2FC7A2__INCLUDED_)
#define AFX_ShaderEDITOR_H__3624EAF8_CD68_470D_B536_AD5DFB2FC7A2__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#ifndef __AFXWIN_H__
	#error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"		// main symbols
#include "CKShader.h"

/////////////////////////////////////////////////////////////////////////////
// CShaderEditorApp
// See ShaderEditor.cpp for the implementation of this class
//

class CShaderEditorApp : public CWinApp
{
public:
	CShaderEditorApp();

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CShaderEditorApp)
	public:
	virtual int ExitInstance();
	virtual BOOL InitInstance();
	//}}AFX_VIRTUAL

	//{{AFX_MSG(CShaderEditorApp)
		// NOTE - the ClassWizard will add and remove member functions here.
		//    DO NOT EDIT what you see in these blocks of generated code !
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};


/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_ShaderEDITOR_H__3624EAF8_CD68_470D_B536_AD5DFB2FC7A2__INCLUDED_)
