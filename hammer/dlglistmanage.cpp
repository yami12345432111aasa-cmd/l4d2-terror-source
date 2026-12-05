//====== Copyright c 1996-2007, Valve Corporation, All rights reserved. =======//
//
// Purpose: 
//
// $NoKeywords: $
//
//=============================================================================//

#include "stdafx.h"
#include "hammer.h"
#include "dlglistmanage.h"
#include "filesystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include <tier0/memdbgon.h>


BEGIN_MESSAGE_MAP( CDlgListManage, CDialog )
	ON_WM_SIZE()
	ON_WM_GETMINMAXINFO()
	ON_BN_CLICKED(IDC_SCRIPT_LIST_ADD, &CDlgListManage::OnBnClickedScriptListAdd)
	ON_BN_CLICKED(IDC_SCRIPT_LIST_REMOVE, &CDlgListManage::OnBnClickedScriptListRemove)
	ON_BN_CLICKED(IDC_SCRIPT_LIST_EDIT, &CDlgListManage::OnBnClickedScriptListEdit)
END_MESSAGE_MAP()


CDlgListManage::CDlgListManage(CWnd *pParent, IDlgListManageBrowse *pBrowseImpl)
	: CDialog(CDlgListManage::IDD, pParent)
{
	m_pBrowseImpl = pBrowseImpl;
	m_rcDialog.SetRectEmpty();
	m_pScriptList = NULL;
}


void CDlgListManage::DoDataExchange( CDataExchange* pDX )
{
	CDialog::DoDataExchange(pDX);

	if ( m_pScriptList == NULL )
	{
		// Keep a pointer to our script list
		m_pScriptList = (CListBox *) GetDlgItem( IDC_SCRIPT_LIST );
		if ( m_pScriptList == NULL )
			return;
	}

	if ( pDX->m_bSaveAndValidate )
	{
		m_lstStrings.RemoveAll();

		// Dump all the string to a list
		int numLines = m_pScriptList->GetCount();
		for ( int k = 0; k < numLines; ++ k )
		{
			// Pull the string for this line
			CString strTemp;
			m_pScriptList->GetText( k, strTemp );

			// Add the string to the list
			m_lstStrings.AddTail( strTemp );
		}
	}
	else
	{
		// Populate the list
		m_pScriptList->ResetContent();
		for ( POSITION pos = m_lstStrings.GetHeadPosition(); pos; )
		{
			CString fileName = m_lstStrings.GetNext( pos );

			// L4D2 requires that we strip the extension from .nut files
			int idx = fileName.Find( ".nut", 0 );
			if ( idx > 0 )
			{
				fileName.Truncate( idx );
			}
			m_pScriptList->AddString( fileName );
		}
	}
}

BOOL CDlgListManage::OnInitDialog()
{
	BOOL bResult = CDialog::OnInitDialog();

	GetWindowRect( m_rcDialog );

	int arrCtlIds[] = { IDOK, IDCANCEL, IDC_SCRIPT_LIST, IDC_BROWSE };
	int riFlags[] = { ResizeInfo_t::RI_TOP_AND_LEFT, ResizeInfo_t::RI_TOP_AND_LEFT, ResizeInfo_t::RI_WIDTH_AND_HEIGHT, ResizeInfo_t::RI_TOP };
	for ( int k = 0; k < ARRAYSIZE( arrCtlIds ); ++ k )
	{
		CWnd *pWnd = GetDlgItem( arrCtlIds[ k ] );
		if ( !pWnd )
			continue;

		ResizeInfo_t ri;
		ri.flags = riFlags[k];
		pWnd->GetWindowRect( ri.rc );
		this->ScreenToClient( ri.rc );
		
		m_ctlInfo[ arrCtlIds[ k ] ] = ri;
	}

	if ( !m_pBrowseImpl )
	{
		if ( CWnd *pWnd = GetDlgItem( IDC_BROWSE ) )
			pWnd->ShowWindow( SW_HIDE );
	}

	if ( m_pScriptList == NULL )
	{
		// Keep a pointer to our script list
		m_pScriptList = (CListBox *) GetDlgItem( IDC_SCRIPT_LIST );
	}

	return bResult;
}

void CDlgListManage::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize( nType, cx, cy );

	CRect rcDialog;
	GetWindowRect( rcDialog );

	int dx = rcDialog.Width() - m_rcDialog.Width();
	int dy = rcDialog.Height() - m_rcDialog.Height();

	for ( POSITION pos = m_ctlInfo.GetStartPosition(); pos; )
	{
		int ctlId;
		ResizeInfo_t ri;
		m_ctlInfo.GetNextAssoc( pos, ctlId, ri );

		CWnd *pWnd = GetDlgItem( ctlId );
		if ( !pWnd )
			continue;

		CRect rcWnd = ri.rc;
		if ( ri.flags & ResizeInfo_t::RI_HEIGHT )
			rcWnd.bottom += dy;
		if ( ri.flags & ResizeInfo_t::RI_WIDTH )
			rcWnd.right += dx;
		if ( ri.flags & ResizeInfo_t::RI_LEFT )
			rcWnd.OffsetRect( dx, 0 );
		if ( ri.flags & ResizeInfo_t::RI_TOP )
			rcWnd.OffsetRect( 0, dy );

		pWnd->MoveWindow( rcWnd );
	}
}

void CDlgListManage::OnGetMinMaxInfo(MINMAXINFO* lpMMI)
{
	CDialog::OnGetMinMaxInfo( lpMMI );

	if ( !m_rcDialog.IsRectEmpty() )
	{
		lpMMI->ptMinTrackSize.x = m_rcDialog.Width();
		lpMMI->ptMinTrackSize.y = m_rcDialog.Height();
	}
}

void CDlgListManage::OnBnClickedScriptListAdd()
{
	// Launch a browse window
	CStringList lstBrowse;
	if ( m_pBrowseImpl == NULL || m_pBrowseImpl->HandleBrowse( lstBrowse ) == false )
		return;

	UpdateData();
	m_lstStrings.AddTail( &lstBrowse );
	UpdateData( FALSE );
}

void CDlgListManage::OnBnClickedScriptListRemove()
{
	if ( m_pScriptList == NULL )
	{
		// Keep a pointer to our script list
		m_pScriptList = (CListBox *) GetDlgItem( IDC_SCRIPT_LIST );
		if ( m_pScriptList == NULL )
			return;
	}

	// Remove the current selection
	int nSelectedItem = m_pScriptList->GetCurSel();
	if ( nSelectedItem != LB_ERR )
	{
		m_pScriptList->DeleteString( nSelectedItem );
		
		// Move our current selection around based on where we are in the list
		if ( nSelectedItem >= m_pScriptList->GetCount() )
		{
			nSelectedItem = m_pScriptList->GetCount() - 1;
		}

		m_pScriptList->SetCurSel( nSelectedItem );	// Don't lose selection (annoying for multi-delete)
	}

	// Now update to reflect the change
	UpdateData();
}

void CDlgListManage::OnBnClickedScriptListEdit()
{
	if ( m_pScriptList == NULL )
	{
		// Keep a pointer to our script list
		m_pScriptList = (CListBox *) GetDlgItem( IDC_SCRIPT_LIST );
		if ( m_pScriptList == NULL )
			return;
	}

	// Get what they've currently selected
	int nSelectedItem = m_pScriptList->GetCurSel();
	if ( nSelectedItem == LB_ERR )
		return;

	// Get the file they've selected
	CString strSelectedText;
	m_pScriptList->GetText( nSelectedItem, strSelectedText );

	// Cobble together a complete filename
	CString strFilename = "scripts\\vscripts\\" + strSelectedText;

	char pFullPath[MAX_PATH];
	if ( g_pFullFileSystem->GetLocalPath( strFilename, pFullPath, MAX_PATH ) )
	{
		ShellExecute( NULL, "open", pFullPath, NULL, NULL, SW_SHOWNORMAL );
	}
}
