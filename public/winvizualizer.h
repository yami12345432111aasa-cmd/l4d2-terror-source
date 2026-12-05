//========= Copyright 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//
//=============================================================================//

#ifndef WINVIZUALIZER_H
#define WINVIZUALIZER_H
#pragma once

#if defined( PLATFORM_WINDOWS_PC )

#include "winlite.h"
#include "tier0/platwindow.h"

class CVizBitmap
{
public:
	CVizBitmap() : m_Width( 0 ), m_Height( 0 ), m_hdc( NULL ) {}
	~CVizBitmap() { Destroy(); }

	bool Init( HDC hdc, int Width, int Height )
	{
		Destroy();

		if( Width > 0 && Height > 0 )
		{
			m_Width = Width;
			m_Height = Height;

			int bitcount = 24;
			m_DibInfo.bmiHeader.biSize          =  sizeof( BITMAPINFOHEADER );
			m_DibInfo.bmiHeader.biWidth         =  ( Width + ( bitcount == 24 ) ) * 32 / bitcount;
			m_DibInfo.bmiHeader.biHeight        =  (int)Height;
			m_DibInfo.bmiHeader.biPlanes        =  1;
			m_DibInfo.bmiHeader.biBitCount      =  bitcount;
			m_DibInfo.bmiHeader.biCompression   =  ( bitcount == 24 ) ? BI_RGB : BI_BITFIELDS;

			*(DWORD *)&m_DibInfo.bmiColors[ 0 ] = 0xff0000;
			*(DWORD *)&m_DibInfo.bmiColors[ 1 ] = 0x00ff00;
			*(DWORD *)&m_DibInfo.bmiColors[ 2 ] = 0x0000ff;

			// 32 byte align
			m_DibInfo.bmiHeader.biWidth = ( bitcount == 32 ) ?
				( m_DibInfo.bmiHeader.biWidth + 7 ) & ~7 :
				( m_DibInfo.bmiHeader.biWidth + 15 ) & ~15;

			m_hdc = CreateCompatibleDC( hdc );
			m_Bitmap = CreateDIBSection( m_hdc, &m_DibInfo, DIB_RGB_COLORS, &m_pBits, NULL, 0 );
			m_BitmapOrig = ( HBITMAP )SelectObject( m_hdc, m_Bitmap );
		}

		return !!m_hdc;
	}

	void Destroy()
	{
		if( m_hdc )
		{
			m_Width = 0;
			m_Height = 0;
			m_pBits = NULL;

			SelectObject( m_hdc, m_BitmapOrig );
			DeleteObject( m_Bitmap );
			DeleteDC( m_hdc );
			m_hdc = NULL;
		}
	}

	uint8 *GetBits( int line = 0 )
	{
		Assert( line >= 0 && line < m_Height );
		return ( uint8 * )m_pBits + line * GetPitch();
	}
	int GetPitch() { return m_DibInfo.bmiHeader.biWidth * 3; }
	int GetWidth() { return m_Width; }
	int GetHeight() { return m_Height; }

	HDC GetHdc() { return m_hdc; }

public:
	int m_Width;
	int m_Height;

	HDC m_hdc;
	void *m_pBits;
	HBITMAP m_Bitmap;
	HBITMAP m_BitmapOrig;
	BITMAPINFO m_DibInfo;
};

class CVizWinBase
{
public:
	CVizWinBase( const char *Title, IConVar *pVizFlags, const char *Commands[], const int CommandCount ) :
		m_hwnd( NULL ),
		m_hdc( NULL ),
		m_hbm( NULL ),
		m_hbmOrig( NULL ),
		m_Size( 0 ),
		m_Flags( 0 ),
		m_TextX( 0 ),
		m_TextY( 0 ),
		m_TextCacheIndex( 0 ),
		m_FlagsBackground( ( uint32 )-1 ),
		m_windowTitleFlags( ( uint32 )-1 ),
		m_Commands( Commands ),
		m_CommandCount( CommandCount )
	{
		m_pVizFlags = pVizFlags;
		Q_strncpy( m_Title, Title, ARRAYSIZE( m_Title ) );
	}
	virtual ~CVizWinBase() { Destroy(); }

	bool StartRender( int flags, POINT *ptCursor, bool bDoClear = true );
	void EndRender();

	void TextOutStart( int x, int y );
	void TextOut( COLORREF Color, const char *Format, ... );
	void DrawCircle( float x, float y, float Radius, COLORREF Color, HDC hdc = NULL );
	void ClearToBlack() { PatBlt( m_hdc, 0, 0, 8192, 8192, BLACKNESS ); }

	virtual void OnKeyDown( WPARAM wParam ) {}

	static int ParseCCommand( const char *Commands[], uint32 CommandCount, const CCommand &args, int StartIndex, int flags_previous );

public:
	inline COLORREF GetSliceColor( int Index, int *pCount = NULL )
	{
		static const COLORREF s_SliceColors[] =
		{
			RGB( 0x33, 0x00, 0xff ), // purple
			RGB( 0x66, 0xff, 0xff ), // light blue
			RGB( 0x00, 0xff, 0x00 ), // bright green
			RGB( 0xff, 0x99, 0x00 ), // orange
			RGB( 0xff, 0x00, 0x33 ), // red
			RGB( 0xff, 0xff, 0x00 ), // yellow
			RGB( 0xff, 0x33, 0xcc ), // pink
			RGB( 0x70, 0x00, 0x00 ), // light red
		};

		if( pCount )
		{
			*pCount = ARRAYSIZE( s_SliceColors );
		}

		Index = clamp( Index, 0, ( int )ARRAYSIZE( s_SliceColors ) - 1 );
		return s_SliceColors[ Index ];
	}

	void DrawSliceColorLegend( int right, int top )
	{
		int Count;
		GetSliceColor( 0, &Count );

		for( int i = 0; i < Count; i++ )
		{
			SetDCBrushColor( m_hdc, GetSliceColor( Count - i - 1 ) );
			PatBlt( m_hdc, right - i * 16, top, 16, 16, PATCOPY );
		}
	}

private:
	void Create( int size );
	void Destroy();

	static LRESULT WINAPI CVizWindowProc( HWND window, UINT message, WPARAM wparam, LPARAM lparam );

	static const uint32 CMD_SIZE_SHIFT = 20;
	static const uint32 CMD_SIZE_MASK = 0x3ff;		// 0x3ff00000
	static uint32 GetCVizCommand( const char *Commands[], uint32 CommandCount, const char *pInput );

public:
	PlatWindow_t m_hwnd;
	HDC m_hdc;
	HBITMAP m_hbm;
	HBITMAP m_hbmOrig;
	int m_Size;
	int m_Flags;
	uint32 m_FlagsBackground;
	HFONT m_hFont;
	int m_windowTitleFlags;
	IConVar *m_pVizFlags;

	int m_TextX;
	int m_TextY;
	struct
	{
		int x, y;
		COLORREF Color;
		int BufLen;
		char Buf[ 128 ];
	} m_TextCache[ 128 ];
	int m_TextCacheIndex;

	char m_Title[ 64 ];
	const char **m_Commands;
	const uint32 m_CommandCount;
};

void CVizWinBase::TextOutStart( int x, int y )
{
	m_TextX = x;
	m_TextY = y;
}

void CVizWinBase::TextOut( COLORREF Color, const char *Format, ... )
{
	if( m_TextCacheIndex < ARRAYSIZE( m_TextCache ) )
	{
		int ret;
		va_list  vlist;

		m_TextCache[ m_TextCacheIndex ].Color = Color;
		m_TextCache[ m_TextCacheIndex ].x = m_TextX;
		m_TextCache[ m_TextCacheIndex ].y = m_TextY;

		va_start(vlist, Format);
		ret = Q_vsnprintf( m_TextCache[ m_TextCacheIndex ].Buf, ARRAYSIZE( m_TextCache[ m_TextCacheIndex ].Buf ), Format, vlist );
		va_end(vlist);

		m_TextCache[ m_TextCacheIndex ].BufLen = Q_strlen( m_TextCache[ m_TextCacheIndex ].Buf );

		SIZE Size;
		if( GetTextExtentPoint32( m_hdc, m_TextCache[ m_TextCacheIndex ].Buf, m_TextCache[ m_TextCacheIndex ].BufLen, &Size ) )
		{
			m_TextY += Size.cy + 1;
		}

		m_TextCacheIndex++;
	}
}

void CVizWinBase::DrawCircle( float x, float y, float Radius, COLORREF Color, HDC hdc )
{
	if( !hdc )
	{
		hdc = m_hdc;
	}

	SetDCPenColor( hdc, Color );
	MoveToEx( hdc, x + Radius, y, NULL );
	AngleArc( hdc, x, y, Radius, 0, 360 );

	SetPixel( hdc, x, y, Color );
}

void CVizWinBase::Create( int size )
{
	// If they've changed the size or set the flags to 0, kill our hwnd.
	if( m_hwnd && ( ( size != m_Size ) || !m_Flags ) )
	{
		int flags = m_Flags;

		Destroy();

		m_pVizFlags->SetValue( flags );
	}

	// If we don't have a window and flags are set, create one.
	if( !m_hwnd && m_Flags && size)
	{
		int width, height;
		RECT rcWindow;

		m_Size = size;

		m_hwnd = Plat_CreateWindow( NULL, m_Title, size + 48 + 16, size + 48, 0 );

		GetWindowRect( ( HWND )m_hwnd, &rcWindow );
		Plat_GetDesktopResolution( &width, &height );
		Plat_SetWindowPos( m_hwnd, width - ( rcWindow.right - rcWindow.left ), height - ( rcWindow.bottom - rcWindow.top ) );

		// Create a bitmap.
		HDC hdc = GetDC( ( HWND )m_hwnd );
		m_hdc = CreateCompatibleDC( hdc );
		m_hbm = CreateCompatibleBitmap( hdc, size + 48 + 16, size + 48 );
		m_hbmOrig = ( HBITMAP )SelectObject( m_hdc, m_hbm );

		SetWindowLongPtr( ( HWND )m_hwnd, GWLP_USERDATA, (LONG_PTR)this );
		SetWindowLongPtr( ( HWND )m_hwnd, GWLP_WNDPROC, (LONG_PTR)CVizWindowProc );

		LOGFONT lf;

		GetObject( ( HFONT )GetStockObject( ANSI_FIXED_FONT ), sizeof( LOGFONT ), &lf );
		lf.lfQuality = DEFAULT_QUALITY;
		lf.lfWidth = 0;
		lf.lfHeight = -9; // -MulDiv(4, GetDeviceCaps(NULL, LOGPIXELSY), 72);
		lf.lfWeight = FW_THIN;
		Q_strncpy( lf.lfFaceName, "Consolas", sizeof( lf.lfFaceName ) );
		m_hFont = CreateFontIndirect(&lf);
		if( m_hFont )
		{
			SelectObject( m_hdc, m_hFont );
		}

		ClearToBlack();
	}
}

void CVizWinBase::Destroy()
{
	if( m_hwnd )
	{
		DestroyWindow( ( HWND )m_hwnd );
	}

	if( m_hbm )
	{
		SelectObject( m_hdc, m_hbmOrig );
		m_hbmOrig = NULL;

		DeleteObject( m_hbm );
		m_hbm = NULL;
	}

	if( m_hFont )
	{
		SelectObject( m_hdc, GetStockObject( ANSI_FIXED_FONT ) );
		DeleteObject( m_hFont );
		m_hFont = NULL;
	}

	if( m_hdc )
	{
		DeleteDC( m_hdc );
		m_hdc = NULL;
	}
}

LRESULT WINAPI CVizWinBase::CVizWindowProc( HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam )
{
	CVizWinBase *pWinBase = ( CVizWinBase * )GetWindowLongPtr( hwnd, GWLP_USERDATA );

	if( pWinBase )
	{
		switch( message )
		{
		case WM_ERASEBKGND:
			return 1;

		case WM_KEYDOWN:
			pWinBase->OnKeyDown( wparam );
			break;

		case WM_CHAR:
		{
			char pInput[2] = { wparam, 0 };
			uint32 cmd = GetCVizCommand( pWinBase->m_Commands, pWinBase->m_CommandCount, pInput );
			if( cmd < pWinBase->m_CommandCount )
			{
				Msg( "%s toggling '%s'\n", pWinBase->m_Title, pWinBase->m_Commands[ cmd ] );

				pWinBase->m_Flags ^= ( 1 << cmd );
				pWinBase->m_pVizFlags->SetValue( ( int )pWinBase->m_Flags );
				break;
			}
			break;
		}

		case WM_PAINT:
			if( pWinBase->m_hdc )
			{
				BITMAP bm;
				PAINTSTRUCT ps;

				HDC hdc = BeginPaint( hwnd, &ps );
				GetObject( pWinBase->m_hbm, sizeof( bm ), &bm );
				BitBlt( hdc, 0, 0, bm.bmWidth, bm.bmHeight, pWinBase->m_hdc, 0, 0, SRCCOPY );
				EndPaint( hwnd, &ps );
			}
			else
			{
				HDC dc;
				PAINTSTRUCT ps;

				dc = BeginPaint( hwnd, &ps );
				PatBlt( dc, 0, 0, 8192, 8192, BLACKNESS );
				EndPaint( hwnd, &ps );
			}
			break;

		case WM_DESTROY:
			pWinBase->m_pVizFlags->SetValue( 0 );

			pWinBase->m_hwnd = NULL;
			pWinBase->Destroy();
			break;

		default:
			break;
		}
	}

	return DefWindowProc( hwnd, message, wparam, lparam );
}

bool CVizWinBase::StartRender( int flags, POINT *ptCursor, bool bDoClear )
{
	if( m_Flags != flags )
	{
		m_Flags = flags;

		int size = ( flags >> CMD_SIZE_SHIFT ) & CMD_SIZE_MASK;
		HWND hwndActive = !m_hwnd ? GetActiveWindow() : NULL;

		Create( size ? size : 1024 );

		if( hwndActive && m_hwnd )
		{
			SetActiveWindow( hwndActive );
		}
	}

	if( !m_hdc )
	{
		m_pVizFlags->SetValue( 0 );
		return false;
	}

	if( m_windowTitleFlags != m_Flags )
	{
		char windowtitle[ 512 ];

		sprintf( windowtitle, "%s: ", m_Title );
		for( uint32 i = 0; i < m_CommandCount; i++ )
		{
			if( m_Flags & ( 1 << i ) )
			{
				Q_strncat( windowtitle, m_Commands[ i ], ARRAYSIZE( windowtitle ), -1 );
				Q_strncat( windowtitle, " ", ARRAYSIZE( windowtitle ), 1 );
			}
		}

		SetWindowText( (HWND)m_hwnd, windowtitle );
		m_windowTitleFlags = m_Flags;
	}

    SelectObject( m_hdc, GetStockObject( DC_PEN ) );
    SelectObject( m_hdc, GetStockObject( DC_BRUSH ) );

//	GetCursorPos( ptCursor );
//	ScreenToClient( (HWND)m_hwnd, ptCursor );

	m_TextCacheIndex = 0;

	if ( bDoClear )
	{
		ClearToBlack();
	}

	return true;
}

void CVizWinBase::EndRender()
{
	for( int i = 0; i < m_TextCacheIndex; i++ )
	{
		SetDCBrushColor( m_hdc, m_TextCache[ i ].Color );
		::TextOut( m_hdc, m_TextCache[ i ].x, m_TextCache[ i ].y, m_TextCache[ i ].Buf, m_TextCache[ i ].BufLen );
	}

	InvalidateRect( ( HWND )m_hwnd, NULL, FALSE );
}

uint32 CVizWinBase::GetCVizCommand( const char *Commands[], uint32 CommandCount, const char *pInput )
{
	if ( pInput )
	{
		// Return CommandCount for off.
		if( !Q_stricmp( "off", pInput ) )
			return CommandCount;

		for( uint32 i = 0; i < CommandCount; i++ )
		{
			int size = atoi( pInput );

			if( size > 0 )
			{
				return ( ( size & CMD_SIZE_MASK ) << CMD_SIZE_SHIFT );
			}

			// Shortcut all of them to specify first character
			if( !pInput[ 1 ] && ( Commands[ i ][ 0 ] == pInput[ 0 ] ) )
				return i;

			if( !Q_stricmp( Commands[ i ], pInput ) )
				return i;
		}
	}

	// Return -1 for not found.
	return ( uint32 )-1;
}

int CVizWinBase::ParseCCommand( const char *Commands[], uint32 CommandCount, const CCommand &args, int StartIndex, int flags_previous )
{
	int flags = 0;

	for( int i = StartIndex; i < args.ArgC(); i++ )
	{
		uint32 cmd = GetCVizCommand( Commands, CommandCount, args[ i ] );

		if( cmd == CommandCount )
		{
			// "off"
			return 0;
		}
		else if( cmd == ( uint32 )-1 )
		{
			// Command not found
			Msg( "Unrecognized command '%s'\n", args[ i ] );
		}
		else if( cmd & ( CMD_SIZE_MASK << CMD_SIZE_SHIFT ) )
		{
			flags &= ~( CMD_SIZE_MASK << CMD_SIZE_SHIFT );
			flags |= cmd;
		}
		else
		{
			flags |= ( 1 << cmd );
		}
	}

	// If flags are zero, make sure we've got something set so it will toggle on
	if( !flags_previous && !flags )
	{
		flags |= ( 1024 << CMD_SIZE_SHIFT );
	}

	return flags;
}

#endif // PLATFORM_WINDOWS_PC
#endif // WINVIZUALIZER_H

