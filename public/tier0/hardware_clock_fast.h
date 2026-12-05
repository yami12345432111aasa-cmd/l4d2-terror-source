//========= Copyright c Valve Corporation, All rights reserved. ============//
#ifndef TIER0_HARDWARE_TIMER
#define TIER0_HARDWARE_TIMER

#include "tier0/platform.h"

inline uint64 GetHardwareClockFast( void )
{
	return Plat_Rdtsc();
}

#endif