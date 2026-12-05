//===================== Copyright (c) Valve Corporation. All Rights Reserved. ======================
//
// Holds information relevant to saving the document, such as the rules for which objects to save
// and what type of save or export we're performing.
//
//==================================================================================================

#ifndef SAVEINFO_H
#define SAVEINFO_H
#ifdef _WIN32
#pragma once
#endif

#include "ChunkFile.h"


class CMapClass;


enum SaveType_t
{
	SAVETYPE_NORMAL = 0,		// A normal VMF save.
	SAVETYPE_EXPORT_MAPUPDATE,	// Writing entities only in a special format for a mapname_update.txt file.
};


class CSaveInfo
{
	public:

		inline CSaveInfo();
		inline void SetVisiblesOnly(bool bVisiblesOnly);
		
		bool ShouldSaveObject(CMapClass *pObject);

		SaveType_t m_saveType;

	protected:
		
		bool m_bVisiblesOnly;
};

class IMapEntity_SaveInfo_t : public CSaveInfo {};


CSaveInfo::CSaveInfo()
{
	m_bVisiblesOnly = false;
	m_saveType = SAVETYPE_NORMAL;
}


void CSaveInfo::SetVisiblesOnly(bool bVisiblesOnly)
{
	m_bVisiblesOnly = bVisiblesOnly;
}

#endif // SAVEINFO_H
