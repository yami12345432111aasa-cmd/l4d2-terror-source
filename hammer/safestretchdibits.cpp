//===================== Copyright (c) Valve Corporation. All Rights Reserved. ======================
//
// Fixing a bug: missing material preview images in the material browser after we changed tier0 allocators.
//
// StretchDIBits silently fails without drawing anything *for certain pointers*.
//
// It looks like StretchDIBits has a bug (or undocumented requirement) that the bitmap memory
// passed in be allocated as a single VirtualAlloc block. It probably needs to lock it in physical memory
// to do a hardware blit. A couple other people have encountered this bug when using other allocators:
// 
// http://groups.google.com/group/google-perftools/msg/6d56b75640984bbb
// http://www.nabble.com/Random-failure-to-render-DIB's-on-windows-td3718456.html
//
// Since we use our own allocators which can coalesce free blocks that were originally allocated by
// multiple VirtualAlloc calls, we need to either:
// 
// 1) Call VirtualAlloc directly for material preview images to ensure single block allocations, or
// 2) Wrap StretchDIBits and copy the bitmap into another buffer before calling StretchDIBits.
//
// We'll go with solution #2 for now because there are several callers of StretchDIBits in Hammer and
// this protects them too.
//
//==================================================================================================

#include "stdafx.h"

// memdbgon must be the last include file in a .cpp file!!!
#include <tier0/memdbgon.h>


class CSafeStretchDIBitsMemory
{
public:
	CSafeStretchDIBitsMemory();
	~CSafeStretchDIBitsMemory();
	
	void *GetMemory( int nSize );

private:
	void *m_pMemory;
	int m_nSize;
};

static CSafeStretchDIBitsMemory s_safeStretchDIBitsMemory;

CSafeStretchDIBitsMemory::CSafeStretchDIBitsMemory()
{
	m_pMemory = NULL;
	m_nSize = 0;
}

CSafeStretchDIBitsMemory::~CSafeStretchDIBitsMemory()
{
	VirtualFree( m_pMemory, 0, MEM_RELEASE );
}

void *CSafeStretchDIBitsMemory::GetMemory( int nSize )
{
	if ( !m_pMemory || ( nSize > m_nSize ) )
	{
		VirtualFree( m_pMemory, 0, MEM_RELEASE );

		m_pMemory = VirtualAlloc( NULL, nSize, MEM_COMMIT, PAGE_READWRITE );
		m_nSize = nSize;
	}
	
	return m_pMemory;
}


int SafeStretchDIBits( HDC hdc, int XDest, int YDest, int nDestWidth, int nDestHeight, int XSrc, int YSrc, int nSrcWidth,
						int nSrcHeight, const VOID *lpBits, const BITMAPINFO *lpBitsInfo, UINT iUsage, DWORD dwRop )
{
	Assert( lpBitsInfo->bmiHeader.biCompression == BI_RGB );
	Assert( iUsage == DIB_RGB_COLORS );

	if ( ( lpBitsInfo->bmiHeader.biCompression == BI_RGB ) && ( iUsage == DIB_RGB_COLORS ) )
	{
		// NOTE: Assumes pixel size of 3 bytes
		void *pTempBits = s_safeStretchDIBitsMemory.GetMemory( nSrcWidth * nSrcHeight * 3 );
		memcpy( pTempBits, lpBits, nSrcWidth * nSrcHeight * 3 );
		lpBits = pTempBits;
	}

	return StretchDIBits( hdc, XDest, YDest, nDestWidth, nDestHeight, XSrc, YSrc, nSrcWidth,
							nSrcHeight, lpBits, lpBitsInfo, iUsage, dwRop );
}
