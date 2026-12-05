//========= Copyright c 1996-2008, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef PHYS_LEVEL_HAVOK_H
#define PHYS_LEVEL_HAVOK_H

#include "platform.h"
#include "basetypes.h"
#include "datalinker.h"
#include "bspfile.h"
#include "bitvec.h"

#include "vphysics2_interface.h"

extern byte               *g_pPhysLevel;
extern int                 g_PhysLevelSize;

class LoadedModel;


class CPhysLevelHavokEmitter: public DataLinker::Stream
{
public:
	CPhysLevelHavokEmitter();
	~CPhysLevelHavokEmitter();

	void Emit();

protected:
	void AddBrushes(int headnode, CVarBitVec &isBrushAdded, int contentsMask);
	IPhysics2CookedPolysoup *ConvertDisplacementsToPolysoup();
	IPhysics2CookedPolysoup *GatherEntities();
	void ConvertBrushesToPolytopes(CVarBitVec &useBrushIn, CUtlVector<IPhysics2CookedPolytope*> &arrPolytopesOut);
	IPhysics2CookedPolysoup *TryToOptimize( IPhysics2CookedPolysoup *pPolysoup, const char *pName );
	void Destroy( CUtlVector<IPhysics2CookedMeshBase*>&arrMeshes)
	{
		for(int i= 0; i < arrMeshes.Count(); ++i) 
		{
			m_cook->Destroy(arrMeshes[i]);
		}
		arrMeshes.Purge();
	}

	void DestroyStaticModels();
protected:
public:
	qboolean        m_bConvertBrushesToMopp, m_buildInertia, m_exportObjMopp;

	int             m_numModels;
	dmodel_t       *m_pModels;
	dnode_t        *m_pNodes;
	dleaf_t        *m_pLeafs;
	dbrush_t       *m_pBrushes;
	dbrushside_t   *m_pBrushSides;
	int             m_numBrushes;
	dplane_t       *m_pPlanes;
	unsigned short *m_pLeafBrushes;

	IPhysics2Cook *m_cook;
	float m_flSkinWidth;

	CUtlStringMap<LoadedModel> m_mapStaticModelCount;
	CUtlSymbolTable m_setDontExcludeModels;
};

class LoadedModel
{
public:
	LoadedModel()
	{
		m_nCount = 0;
	}
	CUtlVector<CPhysics2Shape *> m_shapes;
	uint m_nCount;
};


#endif