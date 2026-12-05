//========= Copyright (c), Valve LLC, All rights reserved. ============
//
// Purpose:
//
// $NoKeywords: $
//=============================================================================

#ifndef GCLOGGER_H
#define GCLOGGER_H

namespace GCSDK
{

// Left 4 Dead 2 doesn't have DMsg, so define it here and route it through this system
#if !defined ( _DEBUG )
#define DMsg true ? (void)true : EmitWarning
#else // _CLIENT && !_DEBUG   - so we're either DEBUG CLIENT, or anything else that isn't RELEASE CLIENT
#define DMsg EmitWarning
#endif


static const char *SPEW_SYSTEM_MISC =	"system";			// Misc system events (timers, etc.)
static const char *SPEW_JOB =	"job";						// for remote jobs, admin jobs, jobmgr, etc.???
static const char *SPEW_CONSOLE =	"console";
static const char *SPEW_GC =	"gc";						// for messages from the game coordinator
static const char *SPEW_SQL =	"sql";
static const char *SPEW_NETWORK =	"network";
static const char *SPEW_SHAREDOBJ =	"sharedobj";


void EmitInfo( const char *pchGroupName, int iLevel, int iLevelLog, const char *pchMsg, ... ); 
void EmitInfoV( const char *pchGroupName, int iLevel, int iLevelLog, const char *pchMsg, va_list vaArgs ); 

void EmitWarning( const char *pchGroupName, int iLevel, const char *pchMsg, ... ); 

void EmitError( const char *pchGroupName, const char *pchMsg, ... ); 

} // namespace GCSDK

#endif // GCLOGGER_H
