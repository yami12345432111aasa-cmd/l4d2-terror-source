#ifndef MISSION_CHOOSER_INT_H
#define MISSION_CHOOSER_INT_H
#ifdef _WIN32
#pragma once
#endif

#include "appframework/iappsystem.h"

class IASW_Random_Missions;
class IASW_Mission_Chooser_Source;

//-----------------------------------------------------------------------------
// Purpose: Interface exposed from the mission chooser .dll (to the game dlls and tilegen.exe)
//-----------------------------------------------------------------------------
abstract_class IASW_Mission_Chooser : public IAppSystem
{
public:
	virtual bool GetCurrentTimeAndDate(int *year, int *month, int *dayOfWeek, int *day, int *hour, int *minute, int *second) = 0;

	virtual IASW_Random_Missions* RandomMissions() = 0;
	virtual IASW_Mission_Chooser_Source* LocalMissionSource() = 0;	
};

#define ASW_MISSION_CHOOSER_VERSION		"VASWMissionChooser001"

#endif // MISSION_CHOOSER_INT_H