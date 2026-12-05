//========= Copyright 1996-2005, Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//
#include "stdafx.h"
#include "gcbase.h"
#include "tier1/interface.h"
#include "gcjob.h"
#include "sqlaccess/schemaupdate.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

namespace GCSDK
{

CGCBase *g_pGCBase = NULL;

class CGCShutdownJob : public CGCJob
{
public:
	CGCShutdownJob( CGCBase *pGC ) : CGCJob( pGC ) {}

	virtual bool BYieldingRunGCJob()
	{
		m_pGC->YieldingGracefulShutdown();
		GGCHost()->ShutdownComplete();

		return false; 
	}

};

class CLoadSOCacheJob : public CGCJob
{
public:
	CLoadSOCacheJob( CSharedObjectCache *pCache, CGCBase *pGC ) : CGCJob( pGC ), m_pSOCache( pCache ) {}

	virtual bool BYieldingRunGCJob()
	{
		if( m_pGC->BYieldingLoadSOCache( m_pSOCache ) )
		{
			m_pGC->YieldingSOCacheLoaded( m_pSOCache );
		}
		else
		{
			AssertMsg1( false, "Unable to load SO cache for %llu", m_pSOCache->GetOwner().ConvertToUint64() );
		}

		return true; 
	}

protected:
	CSharedObjectCache *m_pSOCache;
};


//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CGCBase::CGCBase( )
: m_mapUserSessions( DefLessFunc( CSteamID ) ),
	m_mapGSSessions( DefLessFunc( CSteamID ) ),
	m_mapSOCache( DefLessFunc( CSteamID ) )
{

}


//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CGCBase::~CGCBase()
{
	FOR_EACH_MAP( m_mapUserSessions, nIndex )
	{
		delete m_mapUserSessions[nIndex];
	}
	m_mapUserSessions.RemoveAll();
	FOR_EACH_MAP( m_mapGSSessions, nIndex )
	{
		delete m_mapGSSessions[nIndex];
	}
	m_mapGSSessions.RemoveAll();
	FOR_EACH_MAP( m_mapSOCache, nIndex )
	{
		delete m_mapSOCache[nIndex];
	}
	m_mapSOCache.RemoveAll();
}


//-----------------------------------------------------------------------------
// Purpose: Remembers the app ID and host
//-----------------------------------------------------------------------------
bool CGCBase::BInit( AppId_t unAppID, const char *pchAppPath, IGameCoordinatorHost *pHost )
{
	m_unAppID = unAppID;
	m_pHost = pHost;
	m_sPath = pchAppPath;
	SetGCHost( pHost );

	g_pGCBase = this;

	DbgVerify( g_theMessageList.BInit( ) );

	return true;
}


//-----------------------------------------------------------------------------
// Purpose: Starts a job to perform graceful shutdown
//-----------------------------------------------------------------------------
void CGCBase::Shutdown()
{
	CGCShutdownJob *pJob = new CGCShutdownJob( this );
	pJob->StartJob( NULL );
}


//-----------------------------------------------------------------------------
// Purpose: Cleans up the GC to prepare for shutdown
//-----------------------------------------------------------------------------
void CGCBase::Uninit( )
{
	GSchemaFull().Uninit();
	UninitTempTextBuffers( );
}


//-----------------------------------------------------------------------------
// Purpose: Called every frame. Mostly updates times and pulses the job manager
//-----------------------------------------------------------------------------
bool CGCBase::BMainLoopOncePerFrame( uint64 ulLimitMicroseconds )
{
	CLimitTimer limitTimer;
	limitTimer.SetLimit( ulLimitMicroseconds );
	CJobTime::UpdateJobTime( k_cMicroSecPerShellFrame );

	bool bWorkRemaining = m_JobMgr.BFrameFuncRunSleepingJobs( limitTimer );
	return bWorkRemaining;
}


bool CGCBase::BMainLoopUntilFrameCompletion( uint64 ulLimitMicroseconds )
{
	CLimitTimer limitTimer;
	limitTimer.SetLimit( ulLimitMicroseconds );

	return m_JobMgr.BFrameFuncRunYieldingJobs( limitTimer );
}


//-----------------------------------------------------------------------------
// Purpose: Called when a player starts playing our game
//-----------------------------------------------------------------------------
void CGCBase::StartPlaying( const CSteamID & steamID, const CSteamID & gsSteamID )
{
	CGCUserSession *pSession = FindUserSession( steamID );
	if( !pSession )
	{
		CSharedObjectCache *pSOCache = FindOrLoadSOCache(steamID);
		pSession = CreateUserSession( steamID, pSOCache );
		Assert( pSession );
		m_mapUserSessions.Insert( steamID, pSession );

	}

	CGCGSSession *pGSSession = FindOrCreateGSSession( gsSteamID );
	CGCGSSession *pOldGSSession = pSession->GetGSSession();
	if( pGSSession != pOldGSSession )
	{
		if( pOldGSSession )
		{
			pOldGSSession->RemoveUser( pSession );
		}

		pSession->SetGSSession( pGSSession );

		if( pGSSession )
		{
			pGSSession->AddUser( pSession );
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose: Called when a player stops playing our game
//-----------------------------------------------------------------------------
void CGCBase::StopPlaying( const CSteamID & steamID )
{
	int nIndex = m_mapUserSessions.Find( steamID );
	if( m_mapUserSessions.IsValidIndex( nIndex ) )
	{
		CGCUserSession *pSession = m_mapUserSessions[nIndex];
		SessionStopPlaying( pSession );
		if( pSession->GetGSSession() )
			pSession->GetGSSession()->RemoveUser( pSession );
		m_mapUserSessions.RemoveAt( nIndex );
		delete pSession;
	}
}


//-----------------------------------------------------------------------------
// Purpose: Called when a gameserver starts running for our game
//-----------------------------------------------------------------------------
void CGCBase::StartGameserver( const CSteamID & steamID )
{
	DbgVerify( FindOrCreateGSSession( steamID ) );
}


//-----------------------------------------------------------------------------
// Purpose: Called when a gameserver stops running for our game
//-----------------------------------------------------------------------------
void CGCBase::StopGameserver( const CSteamID & steamID )
{
	int nIndex = m_mapGSSessions.Find( steamID );
	if( m_mapGSSessions.IsValidIndex( nIndex ) )
	{
		CGCGSSession *pSession = m_mapGSSessions[nIndex];
		SessionStopServer( pSession );

		for(int nSession = 0; nSession < pSession->GetUserCount(); nSession++ )
		{
			CGCUserSession *pUserSession = pSession->GetUser( nSession );
			Assert( pUserSession->GetGSSession() == pSession );
			pUserSession->SetGSSession( NULL );
		}

		m_mapGSSessions.RemoveAt( nIndex );
		delete pSession;
	}
}


//-----------------------------------------------------------------------------
// Purpose: Processes an incoming message from the client by turning it into a 
//			CGCMsg and sending it on to a job.
//-----------------------------------------------------------------------------
void CGCBase::MessageFromClient( const CSteamID & senderID, uint32 unMsgType, void *pubData, uint32 cubData )
{
	// Determine the size of the packet. sizeof(GCMsgHdr_t) was not sent as part of the data
	uint32 unFullSize = cubData + sizeof( GCMsgHdr_t );
	uint8 *pFullPacket = (uint8 *)g_MemPoolMsg.Alloc( unFullSize );

	// get the header so we can fix it up
	GCMsgHdrEx_t *pHdr = (GCMsgHdrEx_t *)pFullPacket;
	pHdr->m_eMsg = unMsgType;
	pHdr->m_ulSteamID = senderID.ConvertToUint64();

	// copy the bits for the message over to the full size buffer
	Q_memcpy( pFullPacket+sizeof(GCMsgHdr_t), pubData, cubData );

	// make a new packet for the message so we can dispatch it
	// The CNetPacket takes ownership of the buffer allocated above
	CNetPacket *pGCPacket = CNetPacketPool::AllocNetPacket();
	pGCPacket->Init( pFullPacket, unFullSize, pFullPacket );

	// dispatch the packet
	GetJobMgr().BRouteMsgToJob( this, pGCPacket, JobMsgInfo_t( unMsgType, pHdr->m_JobIDSource, pHdr->m_JobIDTarget, k_EServerTypeGC ) );

	// keep track of how much we've sent/received this message
	g_theMessageList.TallySendmessage( unMsgType, cubData );

	// release the packet
	pGCPacket->Release();
}


//-----------------------------------------------------------------------------
// Purpose: Sends a message to the given SteamID
//-----------------------------------------------------------------------------
bool CGCBase::BSendGCMsgToClient( const CSteamID & steamIDTarget, const CGCMsgBase& msg )
{
	return m_pHost->BSendMessageToClient( m_unAppID, steamIDTarget, msg.Hdr().m_eMsg, msg.PubPkt() + sizeof(GCMsgHdr_t), msg.CubPkt() - sizeof(GCMsgHdr_t) );
}


//-----------------------------------------------------------------------------
// Purpose: Creates a new session for the steam ID
//-----------------------------------------------------------------------------
CGCUserSession *CGCBase::CreateUserSession( const CSteamID & steamID, CSharedObjectCache *pSOCache ) const
{
	return new CGCUserSession( steamID, pSOCache );
}


//-----------------------------------------------------------------------------
// Purpose: Creates a new session for the steam ID
//-----------------------------------------------------------------------------
CGCGSSession *CGCBase::CreateGSSession( const CSteamID & steamID, CSharedObjectCache *pSOCache ) const
{
	return new CGCGSSession( steamID, pSOCache );
}


//-----------------------------------------------------------------------------
// Purpose: Virtual to allow game-specific GCs to do work on player login
//-----------------------------------------------------------------------------
void CGCBase::SessionStartPlaying( CGCUserSession *pSession )
{

}


//-----------------------------------------------------------------------------
// Purpose: Virtual to allow game-specific GCs to do work on player logout
//-----------------------------------------------------------------------------
void CGCBase::SessionStopPlaying( CGCUserSession *pSession )
{

}


//-----------------------------------------------------------------------------
// Purpose: Virtual to allow game-specific GCs to do work on gameserver start
//-----------------------------------------------------------------------------
void CGCBase::SessionStartServer( CGCGSSession *pSession )
{

}


//-----------------------------------------------------------------------------
// Purpose: Virtual to allow game-specific GCs to do work on gameserver stop
//-----------------------------------------------------------------------------
void CGCBase::SessionStopServer( CGCGSSession *pSession )
{

}


//-----------------------------------------------------------------------------
// Purpose: Returns the session for this steamID or NULL if that session could
//			not be found.
//-----------------------------------------------------------------------------
CGCUserSession *CGCBase::FindUserSession( const CSteamID & steamID ) const
{
	// we should only call this on server ids
	Assert( steamID.BIndividualAccount() );
	int nIndex = m_mapUserSessions.Find( steamID );
	if( m_mapUserSessions.IsValidIndex( nIndex ) )
		return m_mapUserSessions[nIndex];
	else
		return NULL;
}


//-----------------------------------------------------------------------------
// Purpose: Returns the session for this steamID or NULL if that session could
//			not be found.
//-----------------------------------------------------------------------------
CGCUserSession *CGCBase::GetUserSessionByIndex( uint32 nSession ) const
{
	Assert( m_mapUserSessions.IsValidIndex( nSession ) );
	return m_mapUserSessions[nSession];
}


//-----------------------------------------------------------------------------
// Purpose: Returns the session for this steamID or NULL if that session could
//			not be found.
//-----------------------------------------------------------------------------
uint32 CGCBase::GetUserSessionCount() const
{
	return m_mapUserSessions.Count();
}


//-----------------------------------------------------------------------------
// Purpose: Returns the session for this steamID or NULL if that session could
//			not be found.
//-----------------------------------------------------------------------------
CGCGSSession *CGCBase::FindOrCreateGSSession( const CSteamID & steamID )
{
	// invalid steam IDs don't get sessions
	if( !steamID.IsValid() )
		return NULL;

	// we should only call this on server ids
	Assert( steamID.BGameServerAccount() );

	CGCGSSession *pSession = FindGSSession( steamID );
	if( !pSession )
	{
		CSharedObjectCache *pSOCache = FindOrLoadSOCache(steamID);
		pSession = CreateGSSession( steamID, pSOCache );
		Assert( pSession );
		m_mapGSSessions.Insert( steamID, pSession );
		SessionStartServer( pSession );
	}
	return pSession;
}


//-----------------------------------------------------------------------------
// Purpose: Returns the session for this steamID or NULL if that session could
//			not be found.
//-----------------------------------------------------------------------------
CGCGSSession *CGCBase::FindGSSession( const CSteamID & steamID ) const
{
	// we should only call this on server ids
	Assert( steamID.BGameServerAccount() );
	int nIndex = m_mapGSSessions.Find( steamID );
	if( m_mapGSSessions.IsValidIndex( nIndex ) )
		return m_mapGSSessions[nIndex];
	else
		return NULL;
}


//-----------------------------------------------------------------------------
// Purpose: Returns the session for this steamID or NULL if that session could
//			not be found.
//-----------------------------------------------------------------------------
CGCGSSession *CGCBase::GetGSSessionByIndex( uint32 nSession ) const
{
	Assert( m_mapGSSessions.IsValidIndex( nSession ) );
	return m_mapGSSessions[nSession];
}


//-----------------------------------------------------------------------------
// Purpose: Returns the session for this steamID or NULL if that session could
//			not be found.
//-----------------------------------------------------------------------------
uint32 CGCBase::GetGSSessionCount() const
{
	return m_mapGSSessions.Count();
}


//-----------------------------------------------------------------------------
// Purpose: Wakes up the job waiting for this SQL result
//-----------------------------------------------------------------------------
void CGCBase::SQLResults( GID_t gidContextID )
{
	m_JobMgr.BResumeSQLJob( gidContextID );
}


//-----------------------------------------------------------------------------
// Purpose: Finds the cache in the map for a new session
//-----------------------------------------------------------------------------
CSharedObjectCache *CGCBase::FindSOCache( const CSteamID & steamID )
{
	CUtlMap< CSteamID, CSharedObjectCache * >::IndexType_t nCache = m_mapSOCache.Find( steamID );
	if( m_mapSOCache.IsValidIndex( nCache ) )
		return m_mapSOCache[nCache];
	else
		return NULL;
}


//-----------------------------------------------------------------------------
// Purpose: Finds the cache in the map for a new session
//-----------------------------------------------------------------------------
CSharedObjectCache *CGCBase::FindOrLoadSOCache( const CSteamID &steamID )
{
	CSharedObjectCache *pSOCache = FindSOCache( steamID );
	if( !pSOCache )
	{
		pSOCache = new CSharedObjectCache( steamID );
		m_mapSOCache.Insert( steamID, pSOCache );
		CLoadSOCacheJob *pJob = new CLoadSOCacheJob( pSOCache, this );
		pJob->StartJob( NULL );
	}
	return pSOCache;
}


CGCBase *GGCBase()
{
	return g_pGCBase;
}


//-----------------------------------------------------------------------------
// Purpose: Claims all the memory for the GC
//-----------------------------------------------------------------------------
void CGCBase::Validate( CValidator &validator, const char *pchName )
{
	// these are INSIDE the function instead of outside so the interface 
	// doesn't change
#ifdef DBGFLAG_VALIDATE
	VALIDATE_SCOPE();

	// Validate the global message list
	g_theMessageList.Validate( validator, "g_theMessageList" );

	// Validate the network global memory pool
	g_MemPoolMsg.Validate( validator, "g_MemPoolMsg" );

	CNetPacketPool::ValidateGlobals( validator );

	CJobMgr::ValidateStatics( validator, "CJobMgr" );
	CJob::ValidateStatics( validator, "CJob" );
	ValidateTempTextBuffers( validator );

	ValidateObj( m_JobMgr );
	ValidateObj( m_sPath );

	ValidateObj( m_mapUserSessions );
	for( uint32 unIndex=0; unIndex < m_mapUserSessions.Count(); unIndex++ )
	{
		ValidatePtr( m_mapUserSessions[unIndex] );
	}
	ValidateObj( m_mapGSSessions );
	for( uint32 unIndex=0; unIndex < m_mapGSSessions.Count(); unIndex++ )
	{
		ValidatePtr( m_mapGSSessions[unIndex] );
	}

	// validate the SQL access layer
	CRecordBase::ValidateStatics( validator, "CRecordBase" );
	GSchemaFull().Validate( validator, "GSchemaFull" );
	CRecordInfo::ValidateStatics( validator, "CRecordInfo" );
	CSharedObject::ValidateStatics( validator );
#endif // DBGFLAG_VALIDATE
}



} // namespace GCSDK



