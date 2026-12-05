//====== Copyright (c), Valve Corporation, All rights reserved. =======
//
// Purpose: includes all the headers required for the cliend side of the GC 
//			SDK GC SDK. Include this in your stdafx.h
//
//=============================================================================

#ifndef GCCLIENTSDK_H
#define GCCLIENTSDK_H
#ifdef _WIN32
#pragma once
#endif

#include "gcsteamdefines.h"
#include "tier0/platform.h"
#include "steam/steamtypes.h"

#include "tier0/dbg.h"
#include "tier0/vprof.h"
#include "tier0/fasttimer.h"
#include "tier0/t0constants.h"

#include "tier1/utlmap.h"
#include "tier1/utllinkedlist.h"
#include "tier1/utlpriorityqueue.h"
#include "tier1/utlstring.h"
#include "tier1/utlbuffer.h"
#include "tier1/mempool.h"
#include "tier1/tsmempool.h"
#include "tier1/tsmultimempool.h"
#include "tier1/checksum_crc.h"
#include "tier1/fmtstr.h"

#include "vstdlib/coroutine.h"

// public stuff
#include "steam/steamclientpublic.h"
#include "misc.h"
#include "steam/isteamclient.h"
#include "steam/isteamgamecoordinator.h"
#include "steam/steam_api.h"
#include "gamecoordinator/igcsqlquery.h"
#include "gamecoordinator/igcsqlresultsetlist.h"

// stuff to include early because it is widely depended on
#include "netpacket.h"
#include "string_misc.h"
#include "gcmsg.h"
#include "gcconstants.h"
#include "refcount.h"

// we aren't using SQL on the client, but the schema 
// system still depends on this stuff.
#include "sqlaccess/record.h"
#include "sqlaccess/schema.h"
#include "sqlaccess/recordinfo.h"
#include "sqlaccess/schemafull.h"
#include "sqlaccess/columnset.h"
#include "sqlaccess/sqlrecord.h"
#include "sqlaccess/sqlutil.h"

#include "jobtime.h"
#include "messagelist.h"
#include "gclogger.h"
#include "gcsqlquery.h"
#include "job.h"
#include "jobmgr.h"
#include "netpacketpool.h"
#include "sharedobject.h"
#include "schemasharedobject.h"
#include "sharedobjectcache.h"
#include "gcclient.h"
#include "gcclientjob.h"

#endif // GCCLIENTSDK_H
