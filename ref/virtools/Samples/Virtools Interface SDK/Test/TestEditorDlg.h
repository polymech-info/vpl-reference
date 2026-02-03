#pragma once

// TestEditorDlg.h : header file
//

//editor dialog creation function, to be called by Virtools Dev
DllEditorDlg*	fCreateEditorDlg(HWND parent);

/////////////////////////////////////////////////////////////////////////////
// EditorDlg dialog

class TestEditorDlg : public DllEditorDlg
{
public:
	//called on creation of the dialog by Virtools Dev interface
	//the PluginInterface will be avalaible only when the OnInterfaceInit() has been called
	virtual void	OnInterfaceInit();
	//called on destruction of the dialog by Virtools Dev interface
	virtual void	OnInterfaceEnd();

	int				OnGlobalKeyboardShortcut(int commandID);
	int				OnLocalKeyboardShortcut(int commandID);

	virtual void	OnCustomMenu(CMenu* menu,int startingCommandID,int endingCommandID);	//fill custom menu, use commandID= baseID+startingCommandID
	virtual void	OnCustomMenu(int commandID);	//callback when custom menu used, commandID==baseID (without the startingCommandID)


// Construction
public:
	TestEditorDlg(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(TestEditorDlg)
	enum { IDD = IDD_EDITOR };
		// NOTE: the ClassWizard will add data members here
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(TestEditorDlg)
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam);
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(TestEditorDlg)
	virtual BOOL OnInitDialog();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

