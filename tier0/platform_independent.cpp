//===== Copyright © 1996-2005, Valve Corporation, All rights reserved. ======//
//
// Purpose: components of tier0 PLAT_ with (at least mostly) platform independent implementations.
//
// $NoKeywords: $
//===========================================================================//


#include "pch_tier0.h"
#include <time.h>

void GetCurrentDate( int *pDay, int *pMonth, int *pYear )
{
	struct tm *pNewTime;
	time_t long_time;

	time( &long_time );                /* Get time as long integer. */
	pNewTime = localtime( &long_time ); /* Convert to local time. */

	*pDay = pNewTime->tm_mday;
	*pMonth = pNewTime->tm_mon + 1;
	*pYear = pNewTime->tm_year + 1900;
}

void GetCurrentDayOfTheWeek( int *pDay )
{
	struct tm *pNewTime;
	time_t long_time;

	time( &long_time );                /* Get time as long integer. */
	pNewTime = localtime( &long_time ); /* Convert to local time. */

	*pDay = pNewTime->tm_wday;
}

void GetCurrentDayOfTheYear( int *pDay )
{
	struct tm *pNewTime;
	time_t long_time;

	time( &long_time );                /* Get time as long integer. */
	pNewTime = localtime( &long_time ); /* Convert to local time. */

	*pDay = pNewTime->tm_yday;
}
