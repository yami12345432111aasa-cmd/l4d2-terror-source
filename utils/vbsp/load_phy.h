//===================== Copyright (c) Valve Corporation. All Rights Reserved. ======================
//
// Simple code to load .phy files from disk
//
//==================================================================================================

#ifndef LOAD_PHY_H
#define LOAD_PHY_H
#ifdef _WIN32
#pragma once
#endif

#include "bspfile.h"
#include "tier1/utlstring.h"

class CUtlBuffer;

class CCollisionModel
{
public:
	CUtlVector<dprophull_t> m_hulls;
	CUtlVector<dprophulltris_t> m_tris;
	CUtlVector<Vector> m_verts;
	CUtlVector<byte> m_indices;
	CUtlString m_surfacePropName;
};

extern void ParseSingleSolid( CUtlBuffer &inputData, CCollisionModel &out );


#endif // LOAD_PHY_H
