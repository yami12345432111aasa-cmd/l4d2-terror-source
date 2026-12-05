//====== Copyright (c), Valve Corporation, All rights reserved. =======
//
// Purpose: 
//
//=============================================================================


#ifndef GCJOB_H
#define GCJOB_H
#ifdef _WIN32
#pragma once
#endif

#include "tier1/keyvalues.h"

namespace GCSDK
{


//-----------------------------------------------------------------------------
// Purpose: handles a network message job from the client
//-----------------------------------------------------------------------------
class CGCJob : public CJob
{
public:
	CGCJob( CGCBase *pGC ) : CJob( pGC->GetJobMgr() ), m_pGC( pGC ) {}

	// all GC jobs must implement one of these
	virtual bool BYieldingRunGCJob( CNetPacket *pNetPacket )	{ return false; }
	virtual bool BYieldingRunGCJob()							{ return false; }

	virtual EServerType GetServerType() { return k_EServerTypeGC; }

protected:
	CGCBase *m_pGC;

private:
	virtual bool BYieldingRunJobFromMsg( CNetPacket *pNetPacket )
	{
		return BYieldingRunGCJob( pNetPacket );
	}

	virtual bool BYieldingRunJob( void *pvStartParam )
	{
		return BYieldingRunGCJob();
	}
};


/*
//-----------------------------------------------------------------------------
// CGCWGJob - A job invoked from forwarded WG messages
//-----------------------------------------------------------------------------
class CGCWGJob : public CGCJob
{
public:
	CGCWGJob( CGCBase *pGCBase );
	~CGCWGJob();
	bool BYieldingRunGCJob(  CNetPacket * pNetPacket ); // invokes BYieldingRunJobFromRequest
	virtual bool BYieldingRunJobFromRequest( KeyValues *pkvRequest, KeyValues *pkvResponse ) = 0;
	virtual bool BVerifyParams( const CGCMsg<MsgGCWGRequest_t> & msg, KeyValues *pkvRequest, const WebApiFunc_t * pWebApiFunc );
	void SetWebApiFunc( const WebApiFunc_t * pWebApiFunc ) { m_pWebApiFunc = pWebApiFunc; }

	void SetErrorMessage( KeyValues *pkvErr, const char *pchErrorMsg, int32 nResult );

protected:
	KeyValues *m_pkvResponse;
	CUtlBuffer m_bufRequest; // packed binary form of the request
	const WebApiFunc_t * m_pWebApiFunc;

	// requester auth info, like WGRequestContext
	CSteamID m_steamID;
};


//-----------------------------------------------------------------------------
// CGCJobVerifySession - A job that asks steam if a given user is still connected
//  and cleans up the session if the user is gone
//-----------------------------------------------------------------------------
class CGCJobVerifySession : public CGCJob
{
public:
	CGCJobVerifySession( CGCBase *pGC, const CSteamID &steamID ) : CGCJob( pGC ), m_steamID( steamID ) { }
	virtual bool BYieldingRunGCJob();

private:
	CSteamID m_steamID;
};



//-----------------------------------------------------------------------------
// CWebAPIJob - A job invoked from a forwarded WebAPI request
//-----------------------------------------------------------------------------
class CWebAPIJob : public CGCJob
{
public:
	CWebAPIJob( CGCBase *pGC );
	~CWebAPIJob();

	// Called by jobmgr, and then invokes appropriate run function for specific API version requested
	bool BYieldingRunJobFromMsg( CNetPacket * pNetPacket ); 

	// Implemented by each individual WebAPI job, should be declared using BEGIN_WEBAPI_JOB_VERSION_ADAPTERS and related macros.
	virtual bool BYieldingRunJobFromAPIRequest( char *pchInterface, char *pchMethod, uint32 unVersion, CHTTPRequest *pRequest, CHTTPResponse *pResponse  ) = 0;

protected:

	CHTTPRequest *m_pRequest;
	CHTTPResponse *m_pResponse;
	CWebAPIKey m_webAPIKey;
};

#define BEGIN_WEBAPI_JOB_VERSION_ADAPTERS( interface, method ) \
	bool BYieldingRunJobFromAPIRequest( char *pchInterface, char *pchMethod, uint32 unVersion, CHTTPRequest *pRequest, CHTTPResponse *pResponse  ) \
{ \
	if ( Q_strnicmp( pchInterface, interface, Q_strlen( interface ) ) != 0 ) \
{ \
	AssertMsg2( false, "WebAPIJob recieved request for unexpected interface (got %s, expected %s)!", pchInterface, interface ); \
	pResponse->SetStatusCode( k_EHTTPStatusCode500InternalServerError ); \
	return false; \
} \
	\
	if ( Q_stricmp( pchMethod, method ) != 0 ) \
{ \
	AssertMsg2( false, "WebAPIJob received request fo unexpected method (got %s, expected %s)!", pchMethod, method ); \
	pResponse->SetStatusCode( k_EHTTPStatusCode500InternalServerError ); \
	return false; \
} \
	\
	EWebAPIOutputFormat eOutputFormat = k_EWebAPIOutputFormat_JSON; \
	const CHTTPRequestParam *pParamOutput = pRequest->GetGETParam( "format" ); \
	if ( !pParamOutput ) \
	pParamOutput = pRequest->GetPOSTParam( "format" ); \
	\
	if  ( pParamOutput ) \
{ \
	if ( Q_stricmp( pParamOutput->ToString(), "xml" ) == 0 ) \
	eOutputFormat = k_EWebAPIOutputFormat_XML; \
		else if ( Q_stricmp( pParamOutput->ToString(), "vdf" ) == 0 ) \
		eOutputFormat = k_EWebAPIOutputFormat_VDF; \
} \
	\
	bool bFoundVersion = false; \
	bool bResult = false; \
	CWebAPIResponse webAPIResponse; \
	switch( unVersion ) \
{ 

#define WEBAPI_JOB_VERSION_ADAPTER( version, funcname ) \
	case version: \
	bFoundVersion = true; \
	bResult = this->##funcname( pRequest, &webAPIResponse ); \
	break; 


#define END_WEBAPI_JOB_VERSION_ADAPTERS() \
	default: \
	break; \
} \
	\
	if ( bResult ) \
{ \
	DbgVerify( webAPIResponse.BEmitFormattedOutput( eOutputFormat, *pResponse->GetBodyBuffer() ) ); \
	pResponse->SetStatusCode( webAPIResponse.GetStatusCode() ); \
	pResponse->SetExpirationHeaderDeltaFromNow( webAPIResponse.GetExpirationSeconds() ); \
	switch( eOutputFormat ) \
{ \
	case k_EWebAPIOutputFormat_JSON: \
	pResponse->SetResponseHeaderValue( "content-type",  "application/json; charset=UTF-8" ); \
	break; \
		case k_EWebAPIOutputFormat_XML: \
		pResponse->SetResponseHeaderValue( "content-type", "text/xml; charset=UTF-8" ); \
		break; \
		case k_EWebAPIOutputFormat_VDF: \
		pResponse->SetResponseHeaderValue( "content-type", "text/vdf; charset=UTF-8" ); \
		break; \
		default: \
		break; \
} \
	return true; \
} \
	else \
{ \
	if ( !bFoundVersion ) \
	AssertMsg3( false, "WebAPIJob for %s/%s received unhandled version %d", pchInterface, pchMethod, unVersion ); \
	\
	pResponse->SetStatusCode( k_EHTTPStatusCode500InternalServerError ); \
} \
	return false; \
}
*/

} // namespace GCSDK

#endif // GCJOB_H
