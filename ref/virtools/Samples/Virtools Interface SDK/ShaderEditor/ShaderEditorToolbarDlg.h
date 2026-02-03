#pragma once

// ShaderEditorToolbarDlg.h : header file
//
//class ShaderManager;
class ShaderEditorDlg;

/////////////////////////////////////////////////////////////////////////////
// ShaderEditorToolbarDlg dialog

typedef unsigned int (*COMPILEFXFUNC) (const char *shaderName,const char*cmd, const XString& xsIn,XString& compileErr);

class ShaderEditorToolbarDlg : public DllToolbarDlg
{
public:
//FUNCTIONS
	//interface initialisation callback called from Virtools when dialogs are created and CKContext is ready
	virtual void	OnInterfaceInit();
	virtual void	OnInterfaceEnd();

	void	CheckToolbarItemSize();

	ShaderEditorDlg*	m_Editor;
	CToolTipCtrl		m_Tooltip;

//------------------------------------------------------
//----------WINDOWS-------------------------------------
// Construction
public:
	ShaderEditorToolbarDlg(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(ShaderEditorToolbarDlg)
	enum { IDD = IDD_SHADEREDITORTOOLBAR };
	VIBitmapButton	m_SaveShader;
	VIBitmapButton	m_LoadShader;
	VIBitmapButton	m_CompiledOutput;
	VIToolbarButton	m_CompileAll;
	VIToolbarButton	m_Compile;
	VIToolbarButton m_Hide;
	VIToolbarButton m_Clarify;
	VIBitmapButton	m_NewShader;
	VIPopupMenu		m_Popup;
	VIStaticText	m_StaticTextShaderCplMode;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(ShaderEditorToolbarDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	//}}AFX_VIRTUAL

// Implementation
protected:
	VxSharedLibrary m_XboxLib;
	VxSharedLibrary m_XenonLib;

	// Generated message map functions
	//{{AFX_MSG(ShaderEditorToolbarDlg)

	afx_msg void OnNewShader();
	afx_msg void OnCompile();
	afx_msg void OnCompiledOutput();
	afx_msg void OnCompiledOutputVS_1_1();
	afx_msg void OnCompiledOutputVS_2_0();
	afx_msg void OnCompiledOutputVS_3_0();
	afx_msg void OnCompiledOutputPS_1_1();
	afx_msg void OnCompiledOutputPS_1_2();
	afx_msg void OnCompiledOutputPS_1_3();
	afx_msg void OnCompiledOutputPS_1_4();
	afx_msg void OnCompiledOutputPS_2_0();
	afx_msg void OnCompiledOutputPS_3_0();

	afx_msg void OnCompiledOutputARBVP1();
	afx_msg void OnCompiledOutputNV_VP20();
	afx_msg void OnCompiledOutputNV_VP30();
	afx_msg void OnCompiledOutputNV_VP40();
	afx_msg void OnCompiledOutputARBFP1();
	afx_msg void OnCompiledOutputNV_FP20();
	afx_msg void OnCompiledOutputNV_FP30();
	afx_msg void OnCompiledOutputNV_FP40();

	afx_msg void OnCompiledOutputFX_2_0();
	afx_msg void OnCompiledOutputFX_2_0_NOPRE();
	
	afx_msg void OnCloseAsmWindow();
	afx_msg void OnLoadShader();
	afx_msg void OnSaveShader();
	afx_msg void OnCompileAll();
	
	afx_msg void OnContextMenu(CWnd* wnd, CPoint pt);	
	afx_msg void OnCompileForXBox();
	afx_msg void OnCompileForXenon();
	afx_msg void OnCompileForDX81();
	afx_msg void OnCompileForDX80();
	afx_msg void OnCompileForDX9();
	afx_msg void OnCompileForCG();
	
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
//----------WINDOWS-------------------------------------
//------------------------------------------------------

	void CompileWithPreprocessing(const char* cmd,const char* pp,COMPILEFXFUNC func);
public:
	afx_msg void OnBnClickedHide();
	afx_msg void OnBnClickedCompile2();
	afx_msg void OnBnClickedButton1();
	afx_msg void OnBnClickedClarify();
};

DllToolbarDlg*	fCreateToolbarDlg(HWND parent/*, CKContext* ctx*/);
