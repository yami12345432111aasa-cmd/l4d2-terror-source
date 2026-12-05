//====== Copyright c 1996-2007, Valve Corporation, All rights reserved. =======//
//
// Purpose: 
//
// $NoKeywords: $
//
//=============================================================================//

#ifndef DLGLISTMANAGE_H
#define DLGLISTMANAGE_H
#ifdef _WIN32
#pragma once
#endif

class IDlgListManageBrowse
{
public:
	virtual bool HandleBrowse( CStringList &lstResult ) = 0;
};

class CDlgListManage : public CDialog
{
	// Construction
public:
	CDlgListManage(CWnd* pParent = NULL, IDlgListManageBrowse *pBrowseImpl = NULL);   // standard constructor

	// Dialog Data
	enum { IDD = IDD_MANAGE_LIST_DIALOG };
	CStringList		m_lstStrings;


protected:
	virtual BOOL OnInitDialog();
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	void OnSize(UINT nType, int cx, int cy);
	void OnGetMinMaxInfo(MINMAXINFO* lpMMI);
	void OnBrowse();
	DECLARE_MESSAGE_MAP()

protected:
	CRect m_rcDialog;
	
	struct ResizeInfo_t
	{
		enum {
			RI_WIDTH	= 1 << 0,
			RI_HEIGHT	= 1 << 1,
			RI_LEFT		= 1 << 2,
			RI_TOP		= 1 << 3,

			// Combinations
			RI_WIDTH_AND_HEIGHT = RI_WIDTH | RI_HEIGHT,
			RI_TOP_AND_LEFT = RI_TOP | RI_LEFT
		};

		int flags;
		CRect rc;
	};
	CMap< int, int, ResizeInfo_t, ResizeInfo_t > m_ctlInfo;

	IDlgListManageBrowse *m_pBrowseImpl;
	CListBox *m_pScriptList;

public:
	afx_msg void OnBnClickedScriptListAdd();
	afx_msg void OnBnClickedScriptListRemove();
	afx_msg void OnBnClickedScriptListEdit();
};


#endif // #ifndef DLGLISTMANAGE_H
