//====== Copyright (c), Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================

#ifndef GCBASE_H
#define GCBASE_H
#ifdef _WIN32
#pragma once
#endif

#include "gamecoordinator/igamecoordinator.h"
#include "gamecoordinator/igamecoordinatorhost.h"
#include "gcmsg.h"
#include "jobmgr.h"

namespace GCSDK
{

class CGCUserSession;
class CGCGSSession;
class CSharedObjectCache;

class CGCBase : public IGameCoordinator
{
public:
	CGCBase( );
	virtual ~CGCBase();

	virtual bool BInit( AppId_t unAppID, const char *pchAppPath, IGameCoordinatorHost *pHost );
	virtual bool BMainLoopOncePerFrame( uint64 ulLimitMicroseconds );
	virtual bool BMainLoopUntilFrameCompletion( uint64 ulLimitMicroseconds );
	virtual void Shutdown();
	virtual void Uninit();
	virtual void MessageFromClient( const CSteamID & senderID, uint32 unMsgType, void *pubData, uint32 cubData );
	virtual void Validate( CValidator &validator, const char *pchName );
	virtual void SQLResults( GID_t gidContextID );
	
	virtual void StartPlaying( const CSteamID & steamID, const CSteamID & gsSteamID );
	virtual void StopPlaying( const CSteamID & steamID );
	virtual void StartGameserver( const CSteamID & steamID );
	virtual void StopGameserver( const CSteamID & steamID );

	// called from shutdown via a job
	virtual bool BYieldingFinishStartup() = 0;
	virtual void YieldingGracefulShutdown() = 0;

	virtual CGCUserSession *CreateUserSession( const CSteamID & steamID, CSharedObjectCache *pSOCache ) const;
	virtual CGCGSSession *CreateGSSession( const CSteamID & steamID, CSharedObjectCache *pSOCache ) const;
	virtual void SessionStartPlaying( CGCUserSession *pSession );
	virtual void SessionStopPlaying( CGCUserSession *pSession );
	virtual void SessionStartServer( CGCGSSession *pSession );
	virtual void SessionStopServer( CGCGSSession *pSession );
	virtual void YieldingSOCacheLoaded( CSharedObjectCache *pSOCache ) {}

	// cache management
	CSharedObjectCache *FindOrLoadSOCache( const CSteamID &steamID );
	CSharedObjectCache *FindSOCache( const CSteamID & steamID );
	virtual bool BYieldingLoadSOCache( CSharedObjectCache *pSOCache ) = 0;
	bool BSendWebApiRegistration();

	CGCUserSession *FindUserSession( const CSteamID & steamID ) const;
	CGCUserSession *GetUserSessionByIndex( uint32 nSession ) const;
	uint32 GetUserSessionCount() const;

	CGCGSSession *FindOrCreateGSSession( const CSteamID & steamID );
	CGCGSSession *FindGSSession( const CSteamID & steamID ) const;
	CGCGSSession *GetGSSessionByIndex( uint32 nSession ) const;
	uint32 GetGSSessionCount() const;

	AppId_t GetAppID() const { return m_unAppID; }
	CJobMgr &GetJobMgr() { return m_JobMgr; }

	bool BSendGCMsgToClient( const CSteamID & steamIDTarget, const CGCMsgBase& msg );

	const char *GetPath() const { return m_sPath; }
private:

	// local job handling
	CJobMgr m_JobMgr;

	// session tracking
	CUtlMap<CSteamID, CGCUserSession *> m_mapUserSessions;
	CUtlMap<CSteamID, CGCGSSession *> m_mapGSSessions;

	// Shared object caches
	CUtlMap<CSteamID, CSharedObjectCache *> m_mapSOCache;

	AppId_t					m_unAppID;
	CUtlString				m_sPath;
	IGameCoordinatorHost	*m_pHost;
};

extern CGCBase *GGCBase();

} // namespace GCSDK
#endif // GCBASE_H
