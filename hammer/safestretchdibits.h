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

int SafeStretchDIBits( HDC hdc, int XDest, int YDest, int nDestWidth, int nDestHeight, int XSrc, int YSrc, int nSrcWidth,
						int nSrcHeight, const VOID *lpBits, const BITMAPINFO *lpBitsInfo, UINT iUsage, DWORD dwRop );
