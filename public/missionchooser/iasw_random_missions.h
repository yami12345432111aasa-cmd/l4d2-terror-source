#ifndef _INCLUDED_IASW_RANDOM_MISSIONS_H
#define _INCLUDED_IASW_RANDOM_MISSIONS_H
#ifdef _WIN32
#pragma once
#endif

#include "iasw_mission_chooser.h"

namespace vgui
{
	class Panel;
};
class Vector;

struct CGenerated_Mission_Criteria
{
	int m_iSize;
	char m_szThemeName[128];
	int m_iRandomSeed;
	bool m_bLinear;
};

class IASW_Room_Details
{
public:
	// category
	virtual const char* GetCategory() = 0;

	// tags
	virtual bool		HasTag( const char *szTag ) = 0;
	virtual int			GetNumTags() = 0;
	virtual const char* GetTag( int i ) = 0;
};

class IASW_Random_Missions
{
public:
	virtual void GenerateMission( CGenerated_Mission_Criteria *pCriteria ) = 0;
	virtual void UpdateGenerator() = 0;
	virtual bool IsGenerating() = 0;
	virtual bool SaveGeneratedMap( const char *szMapName ) = 0;

	virtual vgui::Panel* CreateTileGenFrame( vgui::Panel *parent, bool bStandaloneApp ) = 0;

	virtual void LevelInitPostEntity( const char *pszMapName ) = 0;
	virtual IASW_Room_Details* GetRoomDetails( const Vector &vecPos ) = 0;
};

#endif // _INCLUDED_IASW_RANDOM_MISSIONS_H
