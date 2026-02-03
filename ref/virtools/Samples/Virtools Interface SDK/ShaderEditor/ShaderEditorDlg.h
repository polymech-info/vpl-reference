#pragma once

#include "CMultiTreeCtrl.h"
// ShaderEditorDlg.h : header file
//
//#include "RCKShader.h"

#define MAXSHADERSIZE 16777216

class ShaderEditorToolbarDlg;

enum ShaderMarkName
{
	MARK_NULL,
	MARK_EXPAND,
	MARK_MARK,
};

// Compilation Shader Types
enum	CompilationShaderType
{
	CST_NONE = 0,
	CST_VS_1_1,
	CST_VS_2_0,
	CST_VS_3_0,
	CST_PS_1_1,
	CST_PS_1_2,
	CST_PS_1_3,
	CST_PS_1_4,
	CST_PS_2_0,
	CST_PS_3_0,
	CST_FX_2_0,
	CST_FX_2_0_NOPRE,
	CST_ARBVP1,
	CST_NV_VP20,
	CST_NV_VP30,
	CST_NV_VP40,
	CST_ARBFP1,
	CST_NV_FP20,
	CST_NV_FP30,
	CST_NV_FP40,
};

#define	SHADERSETUP_CHUNKID		1
#define	SHADERSETUP_VERSION		1

/////////////////////////////////////////////////////////////////////////////
// ShaderEditorDlg dialog
using namespace CKControl;

class ShaderEditorDlg : public DllEditorDlg
{
public:

	struct	KeywordAndDesc
	{
		char*	name;
		char*	desc;
	};
	
	//FUNCTIONS
	//interface initialisation callback called from Virtools when dialogs are created and CKContext is ready
	virtual void	OnInterfaceInit();
	virtual void	OnInterfaceEnd();
	virtual HRESULT ReceiveNotification(UINT MsgID,DWORD Param1=0,DWORD Param2=0,CKScene* Context=NULL);

	//CALLBACK FUNCTIONS CALLED BY INTERFACE WHEN LOADING/SAVING CMO FILES*********
	virtual BOOL LoadData(CKInterfaceObjectManager* iom);
	virtual BOOL SaveData(CKInterfaceObjectManager* iom);

	void	SetCurrentShader( CKShader* fx );
	CKShader*	GetCurrentShader();
	CKShaderManager* GetShaderManager();
	void	CompileShader(CKShader* fx);
	void	CompileAllShaders();
	void	UpdateShaderText();
	void	SetErrorList(const XClassArray<XString>& errors);
	void	PrintError( char* errorMsg, BOOL addToList=FALSE );
	void	FlashErrorList();
	void	ShowMaterialShaderParameters(CKMaterialShader* mfx);

	//-----------------------------------------------------------------------//
	// UI setup
	//-----------------------------------------------------------------------//
	void	HideCompiledOutput();
	void	ShowCompiledOutput();

	void	UpdateWindowText(const char* shaderSrc);
protected:
	void	_SetupSplitters();
	void	_SetupEditor();
	void	_SetupCompiledOutput();
	void	_SetupOutput();
	HICON		_GetCUIKIcon(int ID) const;
	CImageList	*_CreateTreeIcons() const;
	void	_SetupShaderTree();
	void	_SetupTechniqueTree();
	void	_BuildParameterSubTree( const char* categoryName,
									const XArray<CKParameterLocal*>& params, 
									DWORD expandFlag );
	void	_SetupParameterTree();

	void	_UpdateTechniqueTree();
	void	_UpdateParameterTree();
	void	_AddParameterToSubTree( CKControl::HNTVITEM cat, CKShader::ParamInfo& paramInfo );
	void	_UpdateCompiledOuput(const XArray<char>& text, const XString& title);

	inline RECT	_GetNullRect() const { return RECT(); }
	void	_SplitterLoadState(VISplitterWnd &splitter, int statebuf[], int num) const;
	char*	_Newstrdup(const XString& s) const;

	void	_FixMaterialShaders(CKShader *fx);

public:
	void	ShowCompiledOutput(CompilationShaderType cv);

	void	UpdateShaderList();
	void	UpdateShaderManager();

	void	EnableWindowTextIfShaderShadersIsSupported( BOOL UpdateTrees=TRUE );
	void	TellMaterialSetupShaderListHasChanged();
	void	TellMaterialSetupShaderCompile();
	void	TellMaterialShaderHasBeenRemoved( CKShader* fx );

	//-----------------------------------------------------------------------//
	// Completion / Coloring
	//-----------------------------------------------------------------------//
protected:
	void	_GetMaterialStrUsingSelectedShader( XArray<char*>& oMatName );
	BOOL	_IsCategoryOpened( int index );
	void	_RegisterScopes();
	void	_RegisterKeywords();
	void	_RegisterBasicDataTypes();
	void	_RegisterIntrinsics();	 //!< Todo.
	void	_RegisterASM();
	void	_RegisterRenderstates(BOOL iUnregister=FALSE); //!< Todo.
	void	_RegisterCgGLRenderstates(BOOL iUnregister=FALSE);
	//! Virtools specific semantics.
	void	_RegisterSemantics();

	//-----------------------------------------------------------------------//
	// Toolbar and popup Commands
	//-----------------------------------------------------------------------//

	inline	void _SetCurrentColor( DWORD color ){ m_currentKeyColor = color; }
	void	_Add( const char* name, char* desc=NULL );
	void	_AddArray( char* name[], DWORD color );
	void	_AddArray( KeywordAndDesc* nameAndDesc, DWORD color );
	void	_RemoveArray( KeywordAndDesc* nameAndDesc);

	void	_UpdateAllShaderParamsName( const XString& iNewName );


	//-----------------------------------------------------------------------//
	// Find & Replace in multiple shader
	//-----------------------------------------------------------------------//
	void FindInScripts();
	void ReplaceInScripts();
	void GetShadersFromCurrent(XArray<CKShader*>& shs,BOOL up);

	//-----------------------------------------------------------------------//
	// Marks
	//-----------------------------------------------------------------------//
	void AddF2Mark();
	void GoToF2Mark(BOOL up);
	void LoadShaderMarks();

public:
	void	OnNewShader();
//	void	OnDeleteShader();
//	void	OnRenameShader();
	void	OnImportShader();
	void	OnExportShader();

	const CK_SHADER_MANAGER_TYPE GetShaderType() const {return m_ShaderType;}
	const CK_SHADER_MANAGER_TYPE GetShaderManagerType() const {return m_ShaderManager ? m_ShaderManager->GetCurrentShaderManagerType() : CKSM_HLSL;}

protected:
	ShaderEditorToolbarDlg*	m_Toolbar;
	CKShaderManager*		m_ShaderManager;
	CKShader*				m_Shader;
	CK_SHADER_MANAGER_TYPE	m_ShaderType;
	CK_SHADER_MANAGER_TYPE	m_PreviousShaderType;
	int						m_CurrOutput;
	int						m_errorListBlinkerColor;
	CBrush*					m_prevBrush;
	DWORD					m_currentKeyColor;
	int						m_currentShaderListed;
	CImageList*				m_ImageList;
	XString					m_PreviousRenamedShaderName;

	class EditedShaderInfo {
	public:
		EditedShaderInfo() : currentLine(0), startSelChar(0), endSelChar(0) {}
		int currentLine;
		long startSelChar;
		long endSelChar;
	};
	XHashTable<EditedShaderInfo, XString> m_esiHash;
	XHashTable<XUndoStorage,DWORD>		m_UndoDatas;


//------------------------------------------------------
//----------WINDOWS-------------------------------------
// Construction
public:
	ShaderEditorDlg(CWnd* pParent = NULL);   // standard constructor
	typedef CKControl::CMultiTreeCtrl	CMultiTreeCtrl;
	typedef CKControl::HNTVITEM			HNTVITEM;
	typedef CKControl::VITVSUBITEM		VITVSUBITEM;

// Dialog Data
	//{{AFX_DATA(ShaderEditorDlg)
	enum { IDD = IDD_SHADEREDITOR };
	CMultiTreeCtrl	m_ShaderTree;
	CMultiTreeCtrl	m_TechniqueTree;
	CMultiTreeCtrl	m_ParameterTree;
	VIListBox		m_ErrorList;
	VIRichEdit		m_Editor;
	VIStaticText	m_EditorTitle;
	VISplitterWnd	m_SplitMain;
	VISplitterWnd	m_SplitEditorError;
	VISplitterWnd	m_SplitTechsParams;
	VISplitterWnd	m_SplitEditorTitle;
	VIRichEdit		m_CompiledOutput;
	VIStaticText	m_CompiledOutputTitle;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(ShaderEditorDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	virtual LRESULT WindowProc( UINT message, WPARAM wParam, LPARAM lParam );
	virtual BOOL OnNotify(WPARAM wParam, LPARAM lParam, LRESULT* pResult);
	virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam);
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(ShaderEditorDlg)
	afx_msg void OnSelchangedShaderTree(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnSelchangeErrorList();
	afx_msg void OnEndlabeleditShaderTree(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDblclkShaderTree(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnRightClkShaderTree(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDblclkCompiledOutputTitle();
	afx_msg void OnKeydownShaderTree(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnKeydownEditor(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnTimer(UINT nIDEvent);
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
//----------WINDOWS-------------------------------------
//------------------------------------------------------
};

DllEditorDlg* fCreateEditorDlg(HWND parent/*, CKContext* ctx*/);
