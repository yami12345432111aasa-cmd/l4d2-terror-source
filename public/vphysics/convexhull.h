//===================== Copyright (c) Valve Corporation. All Rights Reserved. ======================
//
//
//
//==================================================================================================

#ifndef CONVEXHULL_H
#define CONVEXHULL_H
#ifdef _WIN32
#pragma once
#endif

struct convex_hull_element_t
{
	int m_nVertCount;
	int m_nVertStart;
	int m_nSurfaceProp;
	uint32 m_nContents;
};

class CConvexHullList
{
public:
	int m_nConvexHulls;
	Vector *m_pVerts;
	convex_hull_element_t *m_pHull;
};

// hull



#endif // CONVEXHULL_H
