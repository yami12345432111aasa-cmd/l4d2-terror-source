//====== Copyright (c), Valve Corporation, All rights reserved. =======
//
// Purpose: Holds the CGCClient class
//
//=============================================================================

#ifndef GCCLIENT_H
#define GCCLIENT_H
#ifdef _WIN32
#pragma once
#endif

class ISteamGameCoordinator;
struct GCMessageAvailable_t;

namespace GCSDK
{


//-----------------------------------------------------------------------------
// Purpose: base for CGCMsgHandler
//			used only by CGCMsgHandler, shouldn't be used directly
//-----------------------------------------------------------------------------
class CGCClient
{
public:
	CGCClient( ISteamGameCoordinator *pSteamGameCoordinator = NULL );

	bool BInit( ISteamGameCoordinator *pSteamGameCoordinator );
	void Uninit( );
	bool BMainLoop( uint64 ulLimitMicroseconds );

	CJobMgr &GetJobMgr() { return m_JobMgr; }

	bool BSendMessage( uint32 unMsgType, const uint8 *pubData, uint32 cubData );
	bool BSendMessage( const CGCMsgBase& msg );

	CSharedObjectCache & GetSOCache() { return m_soCache; }
	CSharedObject *FindSharedObject( const CSharedObject & soIndex ) { return GetSOCache().FindSharedObject( soIndex ); }

	STEAM_CALLBACK_MANUAL( CGCClient, OnGCMessageAvailable, GCMessageAvailable_t, m_callbackGCMessageAvailable );

#ifdef DBGFLAG_VALIDATE
	static void ValidateStatics( CValidator &validator );
#endif
protected:

	ISteamGameCoordinator *m_pSteamGameCoordinator;
	CUtlMemory<uint8> m_memMsg;

	// local job handling
	CJobMgr m_JobMgr;

	// cache of all objects from the server
	CSharedObjectCache m_soCache;
};


} // namespace GCSDK

#endif // GCCLIENT_H