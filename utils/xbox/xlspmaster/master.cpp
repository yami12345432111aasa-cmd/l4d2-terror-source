#include "master.h"
#include "masterdlg.h"

HINSTANCE	g_hInstance;

//-----------------------------------------------------------------------------
//	WinMain
//
//	Entry point for program
//-----------------------------------------------------------------------------
int WINAPI WinMain( HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR pCmdLine, int nCmdShow )
{
	g_hInstance = hInstance;

	// pull in common controls
	INITCOMMONCONTROLSEX initCommon;
	initCommon.dwSize = sizeof( INITCOMMONCONTROLSEX );
	initCommon.dwICC  = ICC_LISTVIEW_CLASSES|ICC_USEREX_CLASSES;
	if ( !InitCommonControlsEx( &initCommon ) )
		return false;

	// pull in rich edit controls
	HMODULE hRichEdit = LoadLibrary( "Riched32.dll" );
	if ( !hRichEdit )
		return false;

	CMasterDlg master;

	// message pump
	MSG msg = {0};
	while ( GetMessage( &msg, NULL, 0, 0 ) )
	{
		TranslateMessage( &msg );
		DispatchMessage( &msg );
	}

	if ( hRichEdit )
	{
		FreeLibrary( hRichEdit );
		hRichEdit = 0;
	}

	return msg.wParam;
}