// MasterDlg.cpp : implementation file
//

#include "master.h"
#include "masterdlg.h"
#include "fmtstr.h"

DEFINE_FIXEDSIZE_ALLOCATOR_MT( QueuedPacket_t, 2048, CUtlMemoryPool::GROW_FAST );

#define NUM_FAKE 1000
char *g_FakeInfoKeys[] =
{
	"min",
	"max",
	"oc",
	"avlat",
	"empty",
	"full",
	"avconn",
	"plmax",
};

char g_szCenterName[MAX_PATH];
char g_szCenterAddress[MAX_PATH];
char g_szCenterInfo[MAX_PATH];
char g_szCenterChunkFile[MAX_PATH];
char g_szCenterPatchFile[MAX_PATH];
char const *g_szXlspDataRoot = "xlspdata";

CMasterDlg *g_pMaster;

#ifdef _DEBUG
#define DEBUG_FAKE_DATA_ENABLED 1
#endif

#ifdef _DEBUG
#define DEBUG_ALLOW_NO_REPORTING 1
#endif

#if 1
#define DEBUG_OUTPUT_ENABLED 1
#endif

enum MasterReportingQueueConfig_t
{
	REPORT_QUEUE_BACKLOG_CRITICAL = 250 * 1000,		// as soon as we reach 250,000 rows in backlog we stop queueing data [Allocated size = 262144]
	REPORT_QUEUE_BACKLOG_DISCARDABLE = 200 * 1000,	// when we exceed 200,000 rows in backlog and sql reporting fails, discard oldest data until backlog size is normal
	REPORT_QUEUE_BACKLOG_NORMAL = 100 * 1000,		// consider backlog normal if it is under 100,000 rows
	REPORT_QUEUE_DISCARD_BATCH = 1 * 1000,			// discardable backlog data is discarded in batches of 1,000 rows (~ 100 iterations to reduce backlog to normal)
#if DEBUG_FAKE_DATA_ENABLED
	REPORT_FAKE_DATA = 6000,						// fake 6,000 records per connection in debug mode
#endif
};

namespace InfoChunks
{
	CUtlVector< KeyValues * > g_arrChunks;
	CUtlVector< KeyValues * > g_arrPatches;
	KeyValues *g_pMasterData = NULL;
};

static void EncodePatchData( const unsigned char *pvData, int numBytes, KeyValues *kv )
{
	uint64 ui;
	while ( numBytes > 0 )
	{
		ui = 0;
		for ( int k = 0; k < ( int ) MIN( sizeof( ui ), numBytes ); ++ k )
		{
			ui |= ( uint64( pvData[k] ) << ( 8 * k ) );
		}
		
		pvData += sizeof( ui );
		numBytes -= sizeof( ui );

		KeyValues *v = new KeyValues( "" );
		v->SetUint64( NULL, ui );
		kv->AddSubKey( v );
	}
}

void GetGlobalPatch_Init()
{
	for ( int k = 0; k < InfoChunks::g_arrPatches.Count(); ++ k )
		InfoChunks::g_arrPatches[k]->deleteThis();
	InfoChunks::g_arrPatches.RemoveAll();

	CUtlBuffer xlspBuffer;
	if ( !ReadFileToBuffer( g_szCenterPatchFile, xlspBuffer, false ) )
	{
		Error( "XLSPMaster: GetGlobalPatch_Init failed to load file '%s'", g_szCenterPatchFile );
		return;
	}

	// Compress the patch information into chunks
	const int numChunkBytes = 800; // 800 bytes will expand to 1000 bytes on the wire, also need some room for packet headers

	// 0-th element in the array is dummy for indexing 1..N
	InfoChunks::g_arrPatches.AddToTail( NULL );

	// Empty patch data case
	if ( xlspBuffer.TellMaxPut() <= 0 )
	{
		KeyValues *pChunk = new KeyValues( "patch", "size", 0 );
		InfoChunks::g_arrPatches.AddToTail( pChunk );
		return;
	}

	// Encoding patch data
	int idxChunk = 1;
	int numBytesRemaining = xlspBuffer.TellMaxPut();
	const unsigned char *pchBytes = ( const unsigned char * ) xlspBuffer.Base();
	for ( ; numBytesRemaining > 0;
		    numBytesRemaining -= numChunkBytes, pchBytes += numChunkBytes, ++ idxChunk )
	{
		KeyValues *pChunk = new KeyValues( "patch" );
		InfoChunks::g_arrPatches.AddToTail( pChunk );
		
		if ( idxChunk == 1 )
		{
			pChunk->SetInt( "size", numBytesRemaining );
		}
		
		KeyValues *pData = new KeyValues( CFmtStr( "%d", idxChunk ) );
		pChunk->AddSubKey( pData );
		EncodePatchData( pchBytes, MIN( numBytesRemaining, numChunkBytes ), pData );
	}

	// Output patch data configuration
	for ( int k = 1; k < InfoChunks::g_arrPatches.Count(); ++ k )
	{
		KeyValuesDumpAsDevMsg( InfoChunks::g_arrPatches[k], 1, 1 );
	}
}

KeyValues * GetGlobalInfoChunk_Init()
{
	if ( InfoChunks::g_arrChunks.Count() > 0 )
		InfoChunks::g_arrChunks.Head()->deleteThis();
	InfoChunks::g_arrChunks.RemoveAll();

	KeyValues *kv = new KeyValues( g_szXlspDataRoot );

	CUtlBuffer xlspBuffer;
	if ( !ReadFileToBuffer( g_szCenterChunkFile, xlspBuffer, true ) )
	{
		Error( "XLSPMaster: GetGlobalInfoChunk_Init failed to load file '%s'", g_szCenterChunkFile );
		return NULL;
	}

	if ( !kv->LoadFromBuffer( g_szXlspDataRoot, xlspBuffer ) )
	{
		Error( "XLSPMaster: GetGlobalInfoChunk_Init failed to load from buffer '%s'", g_szCenterChunkFile );
		return NULL;
	}

	char const *szServerSideKeys[] = { "settings" };
	InfoChunks::g_arrChunks.AddToTail( kv );
	for ( KeyValues *kvSubChunk = kv->GetFirstTrueSubKey(); kvSubChunk; kvSubChunk = kvSubChunk->GetNextTrueSubKey() )
	{
		bool bServerSideKey = false;
		for ( int jj = 0; jj < ARRAYSIZE( szServerSideKeys ); ++ jj )
		{
			if ( !Q_stricmp( szServerSideKeys[jj], kvSubChunk->GetName() ) )
			{
				bServerSideKey = true;
				break;
			}
		}
		if ( !bServerSideKey )
		{
			InfoChunks::g_arrChunks.AddToTail( kvSubChunk );
		}
	}

	// Output chunk data configuration
	for ( int k = 0; k < InfoChunks::g_arrChunks.Count(); ++ k )
	{
		KeyValuesDumpAsDevMsg( InfoChunks::g_arrChunks[k], 1, 0 );
	}

	return kv;
}

KeyValues * GetGlobalInfoChunk()
{
	return InfoChunks::g_arrChunks.Count() ? InfoChunks::g_arrChunks.Head() : NULL;
}


KeyValues * GetGlobalInfoChunk_Part( int idxPart )
{
	static KeyValues *g_pKV = new KeyValues( g_szXlspDataRoot );
	
	g_pKV->Clear();
	if ( idxPart > 0 && idxPart < InfoChunks::g_arrChunks.Count() )
		g_pKV->AddSubKey( InfoChunks::g_arrChunks[idxPart]->MakeCopy() );
	
	return g_pKV;
}

KeyValues * GetGlobalInfoPatch_Part( int idxPart )
{
	static KeyValues *g_pKV = new KeyValues( g_szXlspDataRoot );

	g_pKV->Clear();
	if ( idxPart > 0 && idxPart < InfoChunks::g_arrPatches.Count() )
		g_pKV->AddSubKey( InfoChunks::g_arrPatches[idxPart]->MakeCopy() );

	return g_pKV;
}

KeyValues * GetGlobalStats()
{
	return GetGlobalInfoChunk()->FindKey( "stat" );
}

KeyValues * GetGlobalSettings()
{
	return GetGlobalInfoChunk()->FindKey( "settings" );
}


KeyValues * GetMasterData_Init()
{
	KeyValues *kv = new KeyValues( g_szXlspDataRoot );

	kv->SetString(	"info",		g_szCenterInfo );

	for ( KeyValues *kvValues = GetGlobalInfoChunk()->GetFirstValue(); kvValues; kvValues = kvValues->GetNextValue() )
	{
		kv->AddSubKey( kvValues->MakeCopy() );
	}

	if ( KeyValues *kvChunks = new KeyValues( "chunks" ) )
	{
		kv->AddSubKey( kvChunks );

		kvChunks->AddSubKey( new KeyValues( "data_chunk", "chunks", InfoChunks::g_arrChunks.Count() - 1 ) );
		kvChunks->AddSubKey( new KeyValues( "data_patch", "chunks", InfoChunks::g_arrPatches.Count() - 1 ) );
	}

	return kv;
}

KeyValues * GetMasterData()
{
	if ( !InfoChunks::g_pMasterData )
		InfoChunks::g_pMasterData = GetMasterData_Init();
	return InfoChunks::g_pMasterData;
}

//-----------------------------------------------------------------------------
// Purpose: Compute a crc for the value
// Input  : *value - 
// Output : inline int
//-----------------------------------------------------------------------------
inline int CriteriaHash( const char *value, int length )
{
	return ( int )CRC32_ProcessSingleBuffer( value, length );
}

void SetCriteria( string_criteria_t *c, const char *value )
{
	V_strncpy( c->value, value, sizeof( c->value ) );
	strlwr( c->value );

	// compute length
	c->length = strlen( c->value );

	// compute checksum ( use the mod hash stuff )
	c->checksum = CriteriaHash( c->value, c->length );
}

//-----------------------------------------------------------------------------
// Purpose: Just compares checksums & lengths
// Input  : *c1 - 
//			*c2 - 
// Output : inline bool
//-----------------------------------------------------------------------------
inline bool CriteriaAreEqual( string_criteria_t *c1, string_criteria_t *c2 )
{
	// Don't actually compare strings...collision on crc is rare, this is good enough
	if ( c1->checksum != c2->checksum )
		return false;

	if ( c1->length != c2->length )
		return false;

	return true;
}

static bool AddressLessFunc( const address_t &lhs, const address_t &rhs )
{
	if ( lhs.sin_addr.s_addr < rhs.sin_addr.s_addr )
		return true;
	else if ( lhs.sin_addr.s_addr > rhs.sin_addr.s_addr )
		return false;
	return ( lhs.sin_port < rhs.sin_port );
}

BOOL CALLBACK Master_DlgProc( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) 
{
	return ( g_pMaster->DlgProc( hWnd, message, wParam, lParam ) );
}

CMasterDlg::CMasterDlg()
{
	g_pMaster = this;

	// testing only, the expected default is for the master to be running behind XLSP, which sends VDP (UDP mangled) packets.
	m_bPureUDP = Sys_ParseCommandLineArg( "-pureudp" );

	m_bGenerateLogs = Sys_ParseCommandLineArg( "-log" );

	m_net_hostport = PORT_MASTER;
	char argString[MAX_PATH];
	argString[0] = '\0';
	if ( Sys_ParseCommandLineArg( "-udport", argString, sizeof ( argString ) ) )
	{
		m_net_hostport = atoi( argString );
	}
	
	m_strLocalIPAddress = "";
	char strLocalIPAddress[MAX_PATH];
	if ( Sys_ParseCommandLineArg( "-localip", strLocalIPAddress, sizeof ( strLocalIPAddress ) ) )
	{
		m_strLocalIPAddress = strLocalIPAddress;
	}

	m_bShowTraffic = true;
	m_bShowPackets = false;
	m_bReadyForService = false;

	m_pLogfile = NULL;

	strcpy( m_szL4DVersion, L4D_VERSION );

	m_nLanServerCount = 0;
	m_nLanUsers = 0;
	m_nServerCount = 0;
	m_nUsers = 0;
	m_nMaxSlots = 0;
	m_nEmpty = 0;

	m_fProfilingStartTime = ( double )0;
	m_fProfilingCycleTime = 60.0f;
	m_fBytesProcessed = 0.0f;
	m_fBytesSent = 0.0f;
	m_nInTransactions = 0;
	
	memset( m_pGameServers, 0, SERVER_HASH_SIZE * sizeof( sv_t* ) );
	memset( m_pMods, 0, MOD_HASH_SIZE * sizeof( modsv_t* ) );

	m_nUniqueID = 1;

	m_hWnd = NULL;
	m_hLogWnd = NULL;

	m_curtime = ( int )Sys_FloatTime();

	m_ServiceMessagesTimer = NULL;
	
	m_XLSPPortMapping.SetLessFunc( AddressLessFunc );

	CreateDialog( g_hInstance, MAKEINTRESOURCE( IDD_MASTER ), 0, Master_DlgProc );
}

CMasterDlg::~CMasterDlg()
{
}

BOOL CMasterDlg::DlgProc( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam ) 
{ 
	switch ( message ) 
	{ 
	case WM_INITDIALOG:
		Startup( hWnd );
		return TRUE;

	case WM_TIMER:
		switch ( LOWORD( wParam ) )
		{
		case TIMERID_SERVICEMESSAGES:
			ServiceMessages();
			return TRUE;
		case TIMERID_CONFIGPOLL:
			ConfigPoll();
			return TRUE;
		case TIMERID_CONFIGRELOAD:
			KillTimer( m_hWnd, TIMERID_CONFIGRELOAD );
			ConfigReload();
			return TRUE;
		}
		break;

	case WM_INITMENU:
		CheckMenuItem( ( HMENU )wParam, IDM_OPTIONS_LOGTOFILE, MF_BYCOMMAND | ( m_bGenerateLogs ? MF_CHECKED : MF_UNCHECKED ) );
		CheckMenuItem( ( HMENU )wParam, IDM_OPTIONS_SHOWPACKETS, MF_BYCOMMAND | ( m_bShowPackets ? MF_CHECKED : MF_UNCHECKED ) );
		CheckMenuItem( ( HMENU )wParam, IDM_OPTIONS_SHOWTRAFFIC, MF_BYCOMMAND | ( m_bShowTraffic ? MF_CHECKED : MF_UNCHECKED ) );
		return TRUE;

	case WM_COMMAND: 
		switch ( LOWORD( wParam ) ) 
		{
		case IDM_OPTIONS_CLEARLOG:
			ClearLogWindow();
			return TRUE;

		case IDM_OPTIONS_LISTSERVERS:
			ListServers();
			return TRUE;

		case IDM_OPTIONS_LISTPORTS:
			ListPorts();
			return TRUE;

		case IDM_OPTIONS_LOGTOFILE:
			m_bGenerateLogs ^= 1;
			if ( m_bGenerateLogs )
			{
				OpenNewLogFile();
			}
			else
			{
				CloseLogFile();
			}
			return TRUE;

		case IDM_OPTIONS_SHOWTRAFFIC:
			m_bShowTraffic ^= 1;
			return TRUE;

		case IDM_OPTIONS_SHOWPACKETS:
			m_bShowPackets ^= 1;
			return TRUE;

		case IDM_OPTIONS_EXIT:
		case IDCANCEL:
			Shutdown();
			EndDialog( m_hWnd, wParam );
			PostQuitMessage( 0 );
			return TRUE; 
		}
		break; 
	}
	return FALSE; 
} 

void CMasterDlg::ServiceMessages()
{
	if ( !m_bReadyForService )
	{
		return;
	}

	static double tLastScreenUpdateTime = 0;
	static bool s_bInService = false;
	if ( s_bInService )
	{
		// driven by a high frequency timer, re-entrancy not allowed
		// packet responders expect data structure stability, cannot deal with multiple messages simultaneously
		return;
	}
	s_bInService = true;

	m_curtime = ( int )Sys_FloatTime();

	TimeoutServers();

	CUtlVector< QueuedPacket_t * > vecPackets;
	m_MasterThread.GetQueuedPackets( vecPackets );

	for ( int i = 0; i < vecPackets.Count(); ++i )
	{
		QueuedPacket_t *pPacket = vecPackets[ i ];

		m_packet_length = pPacket->m_Data.Length();
		if ( m_packet_length )
		{
			m_packet_from = pPacket->m_From;
			m_fBytesProcessed += ( float )m_packet_length;
			m_nInTransactions++;

			// process it
			V_memcpy( m_PacketData, pPacket->m_Data.Get(), m_packet_length );
			PacketCommand();
		}
		delete pPacket;
	}

	ComputeStatistics();

	float fProfilingElapsed = ( float )( m_curtime - m_fProfilingStartTime );

	float fTimeSinceScreenUpdate = ( float )( m_curtime - tLastScreenUpdateTime );
	if ( fTimeSinceScreenUpdate > 1.0f )
	{
		// stall screen updates for nicer application behavior
		char szText[512];

		// internet
		V_snprintf( szText, sizeof( szText ), "Servers:%6i Users:%6i Bots:%6i", 
			m_nServerCount,
			m_nUsers,
			m_nBotCount );
		SetWindowText( GetDlgItem( m_hWnd, IDC_ACTIVE_INTERNET ), szText );

		// lan
		V_snprintf( szText, sizeof( szText ), "Servers:%6i Users:%6i Bots:%6i", 
			m_nLanServerCount, 
			m_nLanUsers,
			m_nLanBotCount );
		SetWindowText( GetDlgItem( m_hWnd, IDC_ACTIVE_LAN ), szText );

		// totals
		V_snprintf( szText, sizeof( szText ), "Servers:%6i Users:%6i Bots:%6i", 
			m_nServerCount + m_nLanServerCount, 
			m_nUsers + m_nLanUsers, 
			m_nBotCount + m_nLanBotCount );
		SetWindowText( GetDlgItem( m_hWnd, IDC_ACTIVE_TOTALS ), szText );

		// statistics
		float fUsersPerServer = 0.0;
		if ( m_nMaxSlots > 0 )
		{
			fUsersPerServer = ( float )( m_nLanUsers + m_nUsers ) / ( float )m_nMaxSlots;
		}

		V_snprintf( szText, sizeof( szText ), "Capacity:%6i Empty:%6i Users/Server:%.2f%%", 
			m_nMaxSlots, 
			m_nEmpty, 
			fUsersPerServer * 100.0f );
		SetWindowText( GetDlgItem( m_hWnd, IDC_ACTIVE_STATISTICS ), szText );

		// profiling
		float fInRate = 0.0f;
		float fOutRate = 0.0f;
		if ( fProfilingElapsed > 0.0f )
		{
			fInRate  = GetBytesProcessed() / fProfilingElapsed;
			fOutRate = GetOutBytesProcessed() / fProfilingElapsed;
		}

		V_snprintf( szText, sizeof( szText ), "%i", ( int )( m_fProfilingCycleTime - fProfilingElapsed ) );
		SetWindowText( GetDlgItem( m_hWnd, IDC_STATIC_TIME ), szText );

		V_snprintf( szText, sizeof( szText ), "%i", GetInTransactions() );
		SetWindowText( GetDlgItem( m_hWnd, IDC_STATIC_TRANSACTIONS ), szText );

		V_snprintf( szText, sizeof( szText ), "%i / %.2f", ( int )GetBytesProcessed(), fInRate );
		SetWindowText( GetDlgItem( m_hWnd, IDC_STATIC_LOAD_INCOMING ), szText );

		V_snprintf( szText, sizeof( szText ), "%i / %.2f", ( int )GetOutBytesProcessed(), fOutRate );
		SetWindowText( GetDlgItem( m_hWnd, IDC_STATIC_LOAD_OUTGOING ), szText );

		tLastScreenUpdateTime = Sys_FloatTime();
	}

	if ( fProfilingElapsed >= m_fProfilingCycleTime )
	{
		// reset and profile another cycle
		ResetProfilingTimer();
	}

	s_bInService = false;
}

void CMasterDlg::ConfigPoll()
{
	KeyValues *kv = new KeyValues( g_szXlspDataRoot );
	KeyValues::AutoDelete autodelete_kv( kv );

	CUtlBuffer xlspBuffer;
	if ( !ReadFileToBuffer( g_szCenterChunkFile, xlspBuffer, true ) )
		return;

	if ( !kv->LoadFromBuffer( g_szXlspDataRoot, xlspBuffer ) )
		return;

	int nNewVersion = kv->GetInt( "version" );
	int nOldVersion = GetGlobalInfoChunk()->GetInt( "version" );

	if ( nNewVersion && nOldVersion && nNewVersion > nOldVersion )
	{
		Msg( "Need reloading configuration file (old version = %d, new version = %d)\n", nOldVersion, nNewVersion );
		KeyValuesDumpAsDevMsg( kv, 1, 0 );

		UINT uiReloadDelaySec = 5;
		Sys_Printf( "********* Scheduling to reload configuration file in %u sec (old version = %d, new version = %d)\n", uiReloadDelaySec, nOldVersion, nNewVersion );
		SetTimer( m_hWnd, TIMERID_CONFIGRELOAD, uiReloadDelaySec * 1000, NULL );
	}
}

void CMasterDlg::ConfigReload()
{
	float flTime = Plat_FloatTime();

	Msg( "Reloading configuration...\n" );
	Sys_Printf( "********* Reloading configuration file: %s\n", g_szCenterChunkFile );
	GetGlobalInfoChunk_Init();

	// Parse -patchfile again in case it changed in configuration file:
	if ( !Sys_ParseCommandLineArg( "-patchfile", g_szCenterPatchFile, sizeof( g_szCenterPatchFile ) ) )
		Sys_Error( "-patchfile parameter is missing!" );
	Sys_Printf( "********* Reloading patch file: %s\n", g_szCenterPatchFile );
	GetGlobalPatch_Init();

	// Force-reload master data
	if ( InfoChunks::g_pMasterData )
	{
		InfoChunks::g_pMasterData->deleteThis();
		InfoChunks::g_pMasterData = NULL;
	}
	KeyValuesDumpAsDevMsg( GetMasterData(), 1, 0 );

	float flTimeEnd = Plat_FloatTime();
	Sys_Printf( "********* Reloaded configuration in %.3f sec: version = %d, patch size = %d bytes (%d packets)\n",
		flTimeEnd - flTime,
		GetGlobalInfoChunk()->GetInt( "version" ),
		GetGlobalInfoPatch_Part( 1 )->GetInt( "patch/size" ),
		GetMasterData()->GetInt( "chunks/data_patch/chunks" )
		);
}

bool ReadFileToBuffer( const char *pSourceName, CUtlBuffer &buffer, bool bText )
{
	bool bSuccess = true;

	int handle = _open( pSourceName, _O_RDONLY|_O_BINARY );
	if ( handle == -1 )
	{
		return false;
	}

	_lseek( handle, 0, SEEK_END );
	int length = _tell( handle );
	_lseek( handle, 0, SEEK_SET );

	buffer.EnsureCapacity( length );
	buffer.SeekPut( CUtlBuffer::SEEK_CURRENT, length );

	int status = _read( handle, buffer.Base(), length );
	if ( status != length )
	{
		Warning( "ReadFileToBuffer(): read failure %d, errno=%d\n", status, errno );
		bSuccess = false;
	}

	if ( bText )
	{
		// force it into text mode
		buffer.SetBufferType( true, true );
	}
	else
	{
		buffer.SetBufferType( false, false );
	}

	close( handle );

	return bSuccess;
}

KeyValues *FindKeyRecursive( KeyValues *pKV, const char *pFindName )
{
	const char *pName = pKV->GetName();
	if ( !V_stricmp( pName, pFindName ) )
	{
		return pKV;
	}

	// find key
	KeyValues *pSubKey = pKV->GetFirstSubKey();
	while ( pSubKey )
	{
		KeyValues *pFoundKey = FindKeyRecursive( pSubKey, pFindName );
		if ( pFoundKey )
		{
			return pFoundKey;
		}

		pSubKey = pSubKey->GetNextKey();
	}

	return NULL;
}

bool CMasterDlg::LoadPortMappings()
{
	char exeName[MAX_PATH];
	if ( !::GetModuleFileName( ( HINSTANCE )GetModuleHandle( NULL ), exeName, sizeof( exeName ) ) )
	{
		Sys_Error( "XLSPMaster: Failed to get module name" );
		return false;
	}
	V_StripFilename( exeName );
	V_strncat( exeName, "\\..\\", sizeof( exeName ) );	

	if ( !Sys_ParseCommandLineArg( "-xlsp", g_szCenterName, sizeof( g_szCenterName ) ) )
	{
		Sys_Error( "XLSPMaster: missing -xlsp <DataCenterName>" );
	}

	char szResolvedConfigName[MAX_PATH];
	V_snprintf( szResolvedConfigName, sizeof( szResolvedConfigName ), XLSP_CONFIG_FILE, g_szCenterName );
	char szConfig[MAX_PATH];	
	V_ComposeFileName( exeName, szResolvedConfigName, szConfig, sizeof( szConfig ) );

	CUtlBuffer xlspBuffer;
	if ( !ReadFileToBuffer( szConfig, xlspBuffer, true ) )
	{
		Sys_Error( "XLSPMaster: Failed to load XLSP Configuration '%s'", szConfig );
		return false;
	}

	KeyValues *pKV = new KeyValues( "XLSPTitleServers" );
	if ( !pKV->LoadFromBuffer( "XLSPTitleServers", xlspBuffer ) )
	{
		Sys_Error( "XLSPMaster: Failed to unserialize XLSP Configuration '%s'", szConfig );
		pKV->deleteThis();
		return false;
	}

	CUtlVector< KeyValues* > sgList;
	KeyValues *pSubKey = pKV->GetFirstSubKey();
	while ( pSubKey )
	{
		const char *pKeyName = pSubKey->GetName();
		if ( V_stristr( pKeyName, "SecureGateway**" ) )
		{
			sgList.AddToTail( pSubKey );
		}
		pSubKey = pSubKey->GetNextKey();
	}

	if ( !sgList.Count() )
	{
		Sys_Error( "XLSPMaster: Missing key '%s' in XLSP Configuration '%s'", "SecureGateway_<xxx>", szConfig );
	}

	// iterate all SGs, build port mapping table
	for ( int i = 0; i < sgList.Count(); i++ )
	{
		// find key
		KeyValues *pTitleServersKey = FindKeyRecursive( sgList[i], "TitleServers" );
		if ( !pTitleServersKey )
		{
			Sys_Error( "XLSPMaster: Missing key '%s' in XLSP Configuration '%s'", "TitleServers", szConfig );
		}

		const char *pSGName = sgList[i]->GetName();
		pSGName += strlen( "SecureGateway**" );

		pSubKey = pTitleServersKey->GetFirstSubKey();
		while ( pSubKey )
		{
			const char *pKeyName = pSubKey->GetName();
			int nXLSPPort = atoi( pKeyName );
			if ( !nXLSPPort || nXLSPPort < 0 )
			{
				Sys_Error( "XLSPMaster: Bad Port value in '%s' in XLSP Configuration '%s'", "TitleServers", szConfig );
			}

			const char *pValueName = pSubKey->GetString( (const char*)NULL, "" );
			if ( !pValueName || !pValueName[0] )
			{
				Sys_Error( "XLSPMaster: Bad IP value in '%s' in XLSP Configuration '%s'", "TitleServers", szConfig );
			}
			
			bool bValid = true;
			address_t address;
			if ( !g_pMaster->NET_StringToSockaddr( pValueName, (sockaddr*)&address ) )
			{
				Sys_Warning( "XLSPMaster: Failed to resolve IP value '%s' in '%s' in XLSP Configuration '%s'", pValueName, "TitleServers", szConfig );
				bValid = false;
			}

			int iIndex = m_XLSPPortMapping.Find( address );
			if ( m_XLSPPortMapping.IsValidIndex( iIndex ) )
			{
				Sys_Warning( "XLSPMaster: Duplicate IP value '%s' in '%s' in XLSP Configuration '%s'", pValueName, "TitleServers", szConfig );
				bValid = false;
			}
			
			if ( bValid )
			{
				xlspTitleServer_t titleServer;
				V_strncpy( titleServer.SGName, pSGName, sizeof( titleServer.SGName ) );
				V_strlower( titleServer.SGName );
				titleServer.nXLSPPort = nXLSPPort;
				m_XLSPPortMapping.Insert( address, titleServer );
			}

			pSubKey = pSubKey->GetNextKey();
		}
	}

	pKV->deleteThis();

	return true;
}

bool CMasterDlg::Startup( HWND hWnd )
{
	m_hWnd = hWnd;
	m_hLogWnd = GetDlgItem( hWnd, IDC_LOG );

	time_t t = time( NULL );
	struct tm *tmv = localtime( &t );
	char *pTimeString = asctime( tmv );
	char *pTerminalCR = strrchr( pTimeString, '\n' );
	if ( pTerminalCR )
	{
		*pTerminalCR = '\0';
	}
	Sys_VPrintf( "Service Started: %s\n", pTimeString );

	if ( !Sys_ParseCommandLineArg( "-chunkfile", g_szCenterChunkFile, sizeof( g_szCenterChunkFile ) ) )
		Sys_Error( "-chunkfile parameter is missing!" );
	GetGlobalInfoChunk_Init();

	if ( !Sys_ParseCommandLineArg( "-patchfile", g_szCenterPatchFile, sizeof( g_szCenterPatchFile ) ) )
		Sys_Error( "-patchfile parameter is missing!" );
	GetGlobalPatch_Init();

	NET_Init();
	m_MasterThread.Init( m_net_socket );
	// MySQL threads
	char const *szSuffix[ THREAD_COUNT ] = { "data", "vote" };
	for ( int k = 0; k < THREAD_COUNT; ++ k )
	{
		char chMysqlConnectionConfigFile[256] = {0};
		if ( !Sys_ParseCommandLineArg( CFmtStr( "-mysql%s", szSuffix[k] ), chMysqlConnectionConfigFile, sizeof( chMysqlConnectionConfigFile ) ) )
			chMysqlConnectionConfigFile[0] = 0;

		bool bInitResult = m_ReportingThreads[k].Init( chMysqlConnectionConfigFile );
		if ( !chMysqlConnectionConfigFile[0] || !bInitResult )
		{
#if DEBUG_ALLOW_NO_REPORTING
#else
			Sys_Error( "Failed to open connection specified in -mysql%s config!", szSuffix[k] );
#endif
		}
	}
	Master_Init();

	HICON hIcon = LoadIcon( g_hInstance, MAKEINTRESOURCE( IDI_MASTER ) );
	SetClassLongPtr( m_hWnd, GCLP_HICON, ( LONG_PTR )hIcon );

	Sys_AdrToString( m_net_local_adr, g_szCenterAddress, sizeof( g_szCenterAddress ) );

	char szText[256];
	V_snprintf( szText, sizeof ( szText ), "XLSP Master %s - L4D %s/%d (Build: "__DATE__" "__TIME__")", g_szCenterAddress, m_szL4DVersion, MASTER_SERVER_PROTOCOL_VERSION );	
	SetWindowText( m_hWnd, szText );

	LoadPortMappings();
	V_snprintf( g_szCenterInfo, sizeof( g_szCenterInfo ), "%s@%s<%s>%d", g_szCenterName, g_szCenterAddress, m_szL4DVersion, MASTER_SERVER_PROTOCOL_VERSION );

	if ( Sys_ParseCommandLineArg( "-fake" ) )
	{
		GenerateFakeServers();
	}

	// Output master data configuration
	KeyValuesDumpAsDevMsg( GetMasterData(), 1, 0 );

	// Output configuration settings
	Sys_Printf( "********* Configuration: version = %d, patch size = %d bytes (%d packets)\n",
		GetGlobalInfoChunk()->GetInt( "version" ),
		GetGlobalInfoPatch_Part( 1 )->GetInt( "patch/size" ),
		GetMasterData()->GetInt( "chunks/data_patch/chunks" )
		);

	ComputeStatistics();
	ResetProfilingTimer();

	// set the go signal and start the update timer
	m_bReadyForService = true;
	UINT_PTR timer = TIMERID_SERVICEMESSAGES;
	m_ServiceMessagesTimer = SetTimer( m_hWnd, timer, 100, NULL );
	SetTimer( m_hWnd, TIMERID_CONFIGPOLL, 60 * 1000, NULL );

	return true; 
}

void CMasterDlg::Shutdown()
{
	if ( m_ServiceMessagesTimer )
	{
		KillTimer( m_hWnd, TIMERID_SERVICEMESSAGES );
	}
	KillTimer( m_hWnd, TIMERID_CONFIGPOLL );

	FreeServers();
	m_MasterThread.Shutdown();
	for ( int k = 0; k < THREAD_COUNT; ++ k )
	{
		m_ReportingThreads[k].Shutdown();
	}
	NET_Shutdown();
	CloseLogFile();
}

void CMasterDlg::ClearLogWindow( void )
{
	SetWindowText( m_hLogWnd, "" );
}

void CMasterDlg::NET_Init()
{
	address_t	address;
	WORD wVersionRequested;  
	WSADATA wsaData; 
	int err;

	// find the port to run on
	wVersionRequested = MAKEWORD( 2, 0 ); 
	err = WSAStartup( wVersionRequested, &wsaData ); 
 	if ( err != 0 )
	{
		Sys_Error( "NET_Init: socket: %s %i", strerror( err ), err );
		return;
	}
	
	// open the socket
	m_net_socket = socket( PF_INET, SOCK_DGRAM, IPPROTO_UDP );
	if ( m_net_socket == INVALID_SOCKET )
	{
		err = WSAGetLastError();
		Sys_Error( "NET_Init: socket: %s %i", strerror( err ), err );
	}

	unsigned long opt =  1; // make it non-blocking
	ioctlsocket(m_net_socket, FIONBIO, (unsigned long*)&opt);

	address.sin_family = AF_INET;
	address.sin_addr.s_addr = INADDR_ANY;
	address.sin_port = htons( ( unsigned short )m_net_hostport );
	if ( bind( m_net_socket, ( LPSOCKADDR )&address, sizeof( address ) ) == SOCKET_ERROR )
	{
		err = WSAGetLastError();
		Sys_Error( "NET_Init: bind to %i failed: %s %i", m_net_hostport, strerror( errno ), err );
	}

	// determine local name and address
	NET_GetLocalAddress();
}

void CMasterDlg::NET_Shutdown()
{
	if ( m_net_socket )
	{
		closesocket ( m_net_socket );
	}
}

void CMasterDlg::Master_Init()
{
	OpenNewLogFile();
}

/*
===============
TimeoutServers
Free any game servers that haven't reported
===============
*/
void CMasterDlg::TimeoutServers( void )
{	
	static double tLastTimeOut = ( double )0;

	double current = Sys_FloatTime();

	// Don't do this too often.
	if ( ( current - tLastTimeOut ) < MIN_SERVER_TIMEOUT_INTERVAL )
		return;

	tLastTimeOut = current;

	sv_t *sv, **svp;
	for ( int h = 0; h < SERVER_HASH_SIZE; h++ )
	{
		svp = &m_pGameServers[ h ];
		while ( 1 )
		{
			sv = *svp;
			if ( !sv )
				break;
			if ( ( current - sv->time ) < SERVER_TIMEOUT )
			{
				svp = &sv->next;
				continue;
			}
			*svp = sv->next;
			free ( sv );
		}
	}
}

void CMasterDlg::RejectConnection( address_t *adr, const char *pszMessage )
{
	V_snprintf ( m_Reply, sizeof( m_Reply ), "%c%c%c%c%c\n%s\n", 255,255,255,255, A2A_PRINT, pszMessage );
	Sys_SendPacket( adr, ( unsigned char * )m_Reply, strlen( m_Reply )+1 );
}

/*
=================
GetChallenge

Returns a challenge number that can be used
in a subsequent client_connect command.
We do this to prevent denial of service attacks that
flood the server with invalid connection IPs.  With a
challenge, they must give a valid IP address.
=================
*/
void CMasterDlg::Packet_GetChallenge( void )
{
	int		i;
	int		oldest;
	int		oldestTime;
	int     n;

	int hXLSPPort = m_XLSPPortMapping.Find( m_packet_from );
	if ( !m_XLSPPortMapping.IsValidIndex( hXLSPPort ) )
	{
		// not a known xlsp title server
		return;
	}
	
	oldest = 0;
	oldestTime = 0x7fffffff;

    srand( ( unsigned )time( NULL ) );

	int bucket = m_packet_from.sin_addr.S_un.S_un_b.s_b4;

	// see if we already have a challenge for this ip
	for ( i = 0; i < MAX_CHALLENGES; i++ )
	{
		if ( Sys_CompareBaseAdr( m_packet_from, m_Challenges[bucket][i].adr ) )
			break;
		if ( m_Challenges[bucket][i].time < oldestTime )
		{
			oldestTime = m_Challenges[bucket][i].time;
			oldest = i;
		}
	}

	if ( i == MAX_CHALLENGES )
	{
		// overwrite the oldest
		m_Challenges[bucket][oldest].challenge = ( ( rand() << 16 ) | rand() ) & ~( 1<<31 );
		m_Challenges[bucket][oldest].adr = m_packet_from;
		m_Challenges[bucket][oldest].time = m_curtime;
		i = oldest;
	}
	// Issue a new Challenge #
	else if ( ( m_curtime - m_Challenges[bucket][i].time ) > HEARTBEAT_TIMEOUT )
	{
		m_Challenges[bucket][i].challenge = ( ( rand() << 16 ) | rand() ) & ~( 1<<31 );
		m_Challenges[bucket][i].adr = m_packet_from;
		m_Challenges[bucket][i].time = m_curtime;
	}

	V_snprintf( m_Reply, sizeof( m_Reply ), "%c%c%c%c%c\n",	255, 255, 255, 255, M2A_CHALLENGE );
	
	n = 6;
	*( unsigned int * )&m_Reply[n] = m_Challenges[bucket][i].challenge;
	n += sizeof( unsigned int );
	
	Sys_SendPacket( &m_packet_from, ( unsigned char * )m_Reply, n );
}

void CMasterDlg::FreeMods( void )
{
	modsv_t *p, *n;
	for ( int h = 0; h < MOD_HASH_SIZE; h++ )
	{
		p = m_pMods[h];
		while ( p )
		{
			n = p->next;
			free( p );
			p = n;
		}
		m_pMods[h] = NULL;
	}
}

modsv_t *CMasterDlg::FindMod( const char *pgamedir )
{
	modsv_t *p;
	int h;

	if ( !pgamedir || !pgamedir[0] )
		return NULL;

	h = HashMod( pgamedir );
	p = m_pMods[h];
	while ( p )
	{
		if ( !stricmp( pgamedir, p->gamedir ) )
			return p;

		p = p->next;
	}

	return NULL;
}

int CMasterDlg::HashMod( const char *pgamedir )
{
	// For now, supporting L4D only
	return 0;
}

// Loop through active server list and reset all mod counts
void CMasterDlg::ComputeModStatistics( void )
{
	modsv_t *s;
	sv_t *sv;
	int h;

	// First clear current mod counts;
	FreeMods();

	int sh;

	for ( sh = 0; sh < SERVER_HASH_SIZE; sh++ )
	{
		// Now go through game servers and find all of the mods.
		sv = m_pGameServers[ sh ];
		while ( sv )
		{
			s = FindMod( sv->gamedir.value );
			if ( !s )
			{
				// Add it
				h = HashMod( sv->gamedir.value );

				s = (modsv_t *)malloc( sizeof( modsv_t ) );
				memset( s, 0, sizeof( modsv_t ) );

				strcpy( s->gamedir, sv->gamedir.value );

				s->next = m_pMods[h];
				m_pMods[h] = s;
			}

			if ( sv->islan )
			{
				s->lan_servers++;
				s->lan_players += sv->players;
				s->lan_bots += sv->bots;
				if ( sv->bots )
				{
					s->lan_bots_servers++;
				}
			}
			else
			{
				s->ip_servers++;
				s->ip_players += sv->players;
				s->ip_bots += sv->bots;
				if ( sv->bots )
				{
					s->ip_bots_servers++;
				}
			}

			sv = sv->next;
		}
	}
}

int CMasterDlg::CheckChallenge( int challenge, address_t *adr )
{
	int i;

	int bucket = adr->sin_addr.S_un.S_un_b.s_b4;
	//int bucket = adr->sin_port & 0xff;

	// Don't care if it is a local address.
	for ( i=0 ; i < MAX_CHALLENGES ; i++ )
	{
		if ( Sys_CompareBaseAdr( *adr, m_Challenges[bucket][i].adr ) )
		{
			if ( challenge == m_Challenges[bucket][i].challenge )
			{
				return 0;
			}
			else
			{
				return 1;
			}
			break;
		}
	}

	if ( i >= MAX_CHALLENGES )
	{
		return 2;
	}

	return 0;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CMasterDlg::Packet_Heartbeat2( void )
{
	static char szSName[2048];
	
	sv_t	*sv;
	int		nPlayers;
	int		nMaxPlayers;
	int		nBots;
	int		challenge;
	char	gamedir[128];
	char	map[128];
//	char	version[128];
	char	privateKey[128];
	char	info[MAX_SINFO];
	int		nProtocol;

	// skip past \n
	m_msg_readcount++;

	V_strncpy( info, MSG_ReadString(), sizeof( info ) );
	if ( !info || !info[0] )
	{
		RejectConnection( &m_packet_from, "Outdated protocol." );
		return;
	}

	nProtocol = atoi( Info_ValueForKey( info, "protocol" ) );
	if ( nProtocol != MASTER_SERVER_PROTOCOL_VERSION )
	{
		RejectConnection( &m_packet_from, CFmtStr( "Outdated protocol. Got %d, Expected %d", nProtocol, MASTER_SERVER_PROTOCOL_VERSION ) );
		return;
	}

// We don't care about this on 360
//	V_strncpy( version, Info_ValueForKey( info, "version" ), sizeof( version ) );
//	if ( version[0] == 0 )
//	{
//		RejectConnection( &m_packet_from, "Outdated Version. Please update your server." );
//		return;
//	}

	challenge = atoi( Info_ValueForKey( info, "challenge" ) );
	int challenge_result = CheckChallenge( challenge, &m_packet_from );
	switch ( challenge_result )
	{
	case 1:
		RejectConnection( &m_packet_from, "Bad challenge." );
		return;
	case 2:
		RejectConnection( &m_packet_from, "No challenge for your address." );
		return;
	case 0:
	default:
		break;
	}

	nPlayers = atoi( Info_ValueForKey( info, "players" ) );
	nMaxPlayers = atoi( Info_ValueForKey( info, "max" ) );
	nBots = atoi( Info_ValueForKey( info, "bots" ) );
	bool bIsLan = atoi( Info_ValueForKey( info, "lan" ) ) != 0;
	bool bIsReserved = atoi( Info_ValueForKey( info, "reserved" ) ) != 0;

	V_strncpy( gamedir, Info_ValueForKey( info, "gamedir" ), sizeof( gamedir ) );
	V_strlower( gamedir );

	V_strncpy( map, Info_ValueForKey( info, "map" ), sizeof( map ) );
	V_strlower( map );

	V_strncpy( privateKey, Info_ValueForKey( info, "private" ), sizeof( privateKey ) );
	V_strlower( privateKey );

	//  find the server
	sv = FindServerByAddress( &m_packet_from );
	if ( !sv )
	{
		// resolve title server's heartbeat to xlsp SG/Port 
		int hXLSPPort = m_XLSPPortMapping.Find( m_packet_from );
		if ( !m_XLSPPortMapping.IsValidIndex( hXLSPPort ) )
		{
			// not a known server
			// all valid title servers have to be published into the port mappings
			return;
		}
		
		sv = (sv_t *)malloc( sizeof( *sv ) );
		memset( sv, 0, sizeof( *sv ) );

		// tag the game
		if ( !V_stricmp( gamedir, "left4dead2" ) )
		{
			sv->gameId = E_GAME_L4D;
		}
		else
		{
			sv->gameId = E_GAME_UNKNOWN;
		}

		sv->address = m_packet_from;
		sv->hXLSPPort = hXLSPPort;

		// Assign the unique id.
		sv->uniqueid = m_nUniqueID++;

		int hServerHash = HashServer( &m_packet_from );
		sv->next = m_pGameServers[hServerHash];
		m_pGameServers[hServerHash] = sv;
	}

	if ( sv->gameId == E_GAME_L4D )
	{
		// care about human metrics only, the server reports a different concept
		nMaxPlayers = 4;
	}

	SetCriteria( &sv->gamedir, gamedir );
	SetCriteria( &sv->map, map );
	SetCriteria( &sv->privateKey, privateKey );

	sv->islan = bIsLan;
	sv->bIsReserved = bIsReserved;
	sv->players = nPlayers;
	sv->maxPlayers = nMaxPlayers;
	sv->bots = nBots;

	// always null terminate
	V_strncpy( sv->info, info, sizeof( sv->info ) );
	sv->info_length = strlen( sv->info ) + 1;

	sv->time = m_curtime;
}

/*
===============
Packet_Shutdown
===============
*/
void CMasterDlg::Packet_Shutdown( void )
{
	sv_t	*sv, **svp;
	
	int hServerHash = HashServer( &m_packet_from );
	svp = &m_pGameServers[hServerHash];
	while ( 1 )
	{
		sv = *svp;
		if ( !sv )
			break;
		if ( Sys_CompareAdr( m_packet_from, sv->address ) )
		{
			*svp = sv->next;
			free ( sv );
			return;
		}
		else
		{
			svp = &sv->next;
		}
	}
}

/*
===============
Packet_Ping
===============
*/
void CMasterDlg::Packet_Ping( void )
{
	V_snprintf( m_Reply, sizeof( m_Reply ), "%c%c%c%c%c\r\n", 255,255,255,255, A2A_ACK );
	Sys_SendPacket( &m_packet_from, ( unsigned char * )m_Reply, strlen( m_Reply )+1 );	
}

/*
===============
PacketCommand
===============
*/
void CMasterDlg::PacketCommand( void )
{
	if ( m_packet_length > 1500 )
	{
		Sys_VPrintf( "Bad packet size: %i\n", m_packet_length );
		return;
	}

	//  skip command byte
	m_msg_readcount = 0;

	if  ( !m_bPureUDP )
	{
		// 360 uses VDP protocol to piggyback voice data across the network.
		// [cbGameData][GameData][VoiceData] 
		// skip past 2 byte header
		m_msg_readcount += 2;
	}

	if ( m_bShowPackets ) 
	{
		// show anonymous data as string
		char szAddress[64];
		Sys_AdrToString( m_packet_from, szAddress, sizeof( szAddress ) );

		char dataString[256];
		char *pDataString = dataString;
		for ( int i = 0; i < m_packet_length && i < 16; i++ )
		{	
			pDataString += sprintf( pDataString, "%2.2x ", m_PacketData[i] );
		}
		Sys_VPrintf( "%s :: %s\n", szAddress, dataString );
	}

	// read and skip past command byte
	// each command knows how to parse its data after the command byte
	unsigned char commandByte = m_PacketData[m_msg_readcount++];
	
	switch ( commandByte )
	{
	case A2S_GETCHALLENGE:
		Packet_GetChallenge();
		break;

	case S2M_HEARTBEAT2:
		Packet_Heartbeat2();
		break;

	case A2A_PING:
		Packet_Ping();
		break;	

	case S2M_SHUTDOWN:
		Packet_Shutdown();
		break;

	case A2M_GET_SERVERS_BATCH2:
		Packet_GetServersBatch2();
		break;

	case A2A_KV_CMD:
		Packet_KV_Cmd();
		break;

	default:
		char szAddress[64];
		Sys_AdrToString( m_packet_from, szAddress, sizeof( szAddress ) );
		Sys_VPrintf( "Unknown Packet Command (%d) from %s\n", commandByte, szAddress );
		break;
	}	
}

/*
===============
OpenNewLogFile
===============
*/
void CMasterDlg::OpenNewLogFile( void )
{
	time_t	t;
	struct	tm	*tmv;
	char	name[MAX_PATH];
	int		iTry;

	if ( !m_bGenerateLogs )
	{
		return;
	}
	
	t = time( NULL );
	tmv = localtime( &t );
	
	m_nCurrentDay = tmv->tm_mday;
	for( iTry = 0 ; iTry < 999; iTry++ )
	{
		V_snprintf( name, sizeof( name ), "MasterServer_%i_%i_%i_%i.log", ( int )tmv->tm_mon + 1, ( int )tmv->tm_mday, ( int )tmv->tm_year, iTry );
		m_pLogfile = fopen( name, "rt" );
		if ( !m_pLogfile )
			break;
	}
	if ( m_pLogfile )
	{
		Sys_Error( "Logfile creation failed" );
	}

	m_pLogfile = fopen( name, "wt" );
	if ( !m_pLogfile )
	{
		Sys_Error( "Logfile creation failed" );
	}

	Sys_VPrintf( "Logfile '%s' created.\n", name );
}

/*
===============
CheckForNewLogFile
===============
*/
void CMasterDlg::CheckForNewLogFile( void )
{
	struct	tm	*tmv;
	time_t ct;

	if ( !m_bGenerateLogs )
		return;
	
	time ( &ct );
	tmv = localtime ( &ct );

	if ( tmv->tm_mday == m_nCurrentDay )
		return;

	Sys_VPrintf( "Changing to new day logfile\n" );

	CloseLogFile();
	OpenNewLogFile();
}

void CMasterDlg::CloseLogFile( void )
{
	if ( m_pLogfile )
	{
		fclose( m_pLogfile );
		m_pLogfile = NULL;
	}
}

address_t CMasterDlg::Sys_StringToAdr( const char *s )
{
	address_t	a;
	int			b1, b2, b3, b4, p;

	b1 = b2 = b3 = b4 = p = 0;
	sscanf ( s, "%i.%i.%i.%i:%i", &b1, &b2, &b3, &b4, &p );

	a.sin_addr.S_un.S_un_b.s_b1 = ( unsigned char )b1;
	a.sin_addr.S_un.S_un_b.s_b2 = ( unsigned char )b2;
	a.sin_addr.S_un.S_un_b.s_b3 = ( unsigned char )b3;
	a.sin_addr.S_un.S_un_b.s_b4 = ( unsigned char )b4;
	a.sin_port = ntohs( ( unsigned short )p );
	a.sin_family = AF_INET;

	return a;
}

char *CMasterDlg::Sys_AdrToString( address_t a, char *pString, int nStringSize )
{
	V_snprintf( pString, nStringSize, "%i.%i.%i.%i:%i",
		a.sin_addr.S_un.S_un_b.s_b1,
		a.sin_addr.S_un.S_un_b.s_b2,
		a.sin_addr.S_un.S_un_b.s_b3,
		a.sin_addr.S_un.S_un_b.s_b4,
		ntohs( a.sin_port ) );

	return pString;
}

bool CMasterDlg::Sys_CompareAdr( address_t a, address_t b )
{
	if ( a.sin_addr.s_addr == b.sin_addr.s_addr && a.sin_port == b.sin_port )
		return true;
	return false;
}

bool CMasterDlg::Sys_CompareBaseAdr( address_t a, address_t b )
{
	if ( a.sin_addr.s_addr == b.sin_addr.s_addr )
		return true;
	return false;
}

void CMasterDlg::Sys_MessageBox( const char *pFormat, ... )
{
	char msg[4096];
	va_list	argptr;

	va_start( argptr, pFormat );
	vsprintf_s( msg, sizeof( msg ), pFormat, argptr );
	va_end( argptr );

	MessageBox( NULL, msg, "Warning!", MB_OK|MB_TASKMODAL|MB_TOPMOST );
}

void CMasterDlg::Sys_Error( const char *pFormat, ... )
{
	char szText[4096];
	va_list		argptr;

	NET_Shutdown();
	CloseLogFile();

	va_start( argptr, pFormat );
	vsprintf_s( szText, sizeof( szText ), pFormat, argptr );
	va_end( argptr );

	Sys_Printf( "\nSys_Error:\n" );
	Sys_Printf( szText );
	Sys_Printf( "\n" );

	Sys_MessageBox( szText );

	exit ( 1 );
}

void CMasterDlg::Sys_Warning( const char *pFormat, ... )
{
	char szText[4096];
	va_list		argptr;

	va_start( argptr, pFormat );
	vsprintf_s( szText, sizeof( szText ), pFormat, argptr );
	va_end( argptr );

	Sys_Printf( "WARNING: " );
	Sys_Printf( szText );
	Sys_Printf( "\n" );
}


/*
=============
NET_StringToAdr

localhost
idnewt
idnewt:28000
192.246.40.70
192.246.40.70:28000
=============
*/
bool CMasterDlg::NET_StringToSockaddr( const char *s, struct sockaddr *sadr )
{
	struct hostent	*h;
	char	*colon;
	char	copy[128];

	memset ( sadr, 0, sizeof( *sadr ) );

	( ( struct sockaddr_in * )sadr )->sin_family = AF_INET;	
	( ( struct sockaddr_in * )sadr )->sin_port = 0;

	strcpy ( copy, s );

	// strip off a trailing :port if present
	for ( colon = copy ; *colon ; colon++ )
	{
		if ( *colon == ':' )
		{
			*colon = 0;
			( ( struct sockaddr_in * )sadr )->sin_port = htons( ( short )atoi( colon+1 ) );	
		}
	}

	if ( copy[0] >= '0' && copy[0] <= '9' )
	{
		*( int * )&( ( struct sockaddr_in * )sadr )->sin_addr = inet_addr( copy );
		if ( ( ( struct sockaddr_in * )sadr )->sin_addr.s_addr == INADDR_NONE )
			return FALSE;
	}
	else
	{
		h = gethostbyname( copy );
		if ( !h )
			return FALSE;
		*( int * )&( ( struct sockaddr_in * )sadr )->sin_addr = *( int * )h->h_addr_list[0];
	}

	return TRUE;
}

void CMasterDlg::NET_GetLocalAddress( void )
{
	struct hostent	*h;
	char	buff[MAXHOSTNAMELEN];
	struct sockaddr_in	address;
	int		namelen;

	if ( m_strLocalIPAddress != "" )
	{
		bool success;
		success = NET_StringToSockaddr( ( LPCTSTR )m_strLocalIPAddress,( sockaddr* )( &address ) );
		if ( success == FALSE )
			Sys_Error( "cannot parse ip address on command line" );
		m_net_local_adr.sin_addr = address.sin_addr;
	}
	else
	{
		gethostname( buff, MAXHOSTNAMELEN );
		buff[MAXHOSTNAMELEN-1] = 0;

		h = gethostbyname( buff );
		if ( !h )
			Sys_Error ( "gethostbyname failed" );
		if ( h->h_addr_list[1] != NULL )
			Sys_Error ( "multiple local ip addresses found. must specify one on the command line." );
		*( int * )&m_net_local_adr.sin_addr = *( int * )h->h_addr_list[0];
	}

	namelen = sizeof( address );
	if ( getsockname ( m_net_socket, ( struct sockaddr * )&address, &namelen ) == SOCKET_ERROR )
		Sys_Error ( "NET_Init: getsockname:", strerror( errno ) );
	m_net_local_adr.sin_port = address.sin_port;

	char szAddress[64];
	Sys_AdrToString( m_net_local_adr, szAddress, sizeof( szAddress ) );
	Sys_VPrintf( "IP Address: %s\n", szAddress );
}

void CMasterDlg::Sys_VPrintf( char *pMsg, ... )
{
	char szText[4096];
	char szOrig[4096];
	char szTime[32];
	char szDate[64];
	va_list	argptr;

	va_start( argptr, pMsg );
	vsprintf_s( szOrig, sizeof( szOrig ), pMsg, argptr );
	va_end( argptr );

	// Add in the date and time
	_strtime( szTime );
	_strdate( szDate );
	V_snprintf( szText, sizeof( szText ), "%s %s: %s", szDate, szTime, szOrig );

	if ( m_pLogfile )
	{
		fprintf( m_pLogfile, "%s", szText );
	}

	Sys_Printf( "%s", szText );
}

void CMasterDlg::Sys_Printf( char *pMsg, ... )
{
	if ( !m_bShowTraffic )
		return;

	char szText[4096];
	va_list	argptr;
	
	va_start( argptr, pMsg );
	vsprintf_s( szText, sizeof( szText ), pMsg, argptr );
	va_end( argptr );
	
	// Move the selection to the end
	CHARRANGE cr = { -1, -2 };
	SendDlgItemMessage( m_hWnd, IDC_LOG, EM_EXSETSEL, 0, ( LPARAM )&cr );

	// Add the text and scroll it into view
	SendDlgItemMessage( m_hWnd, IDC_LOG, EM_REPLACESEL, 0, ( LONG )( LPSTR )szText );
	SendDlgItemMessage( m_hWnd, IDC_LOG, EM_SCROLLCARET, 0, 0L );
}

void CMasterDlg::Sys_SendPacket( address_t *to, byte *data, int len )
{
	int ret;

	DWORD nSend = 0;
	WSABUF buffers[2];
	int numBuffers;

	if ( m_bPureUDP )
	{
		buffers[0].len = len;
		buffers[0].buf = (char*)data;
		numBuffers = 1;
	}
	else
	{
		// 360 uses VDP protocol to piggyback voice data across the network.
		// [cbGameData][GameData][VoiceData] 
		buffers[0].len = 2;
		buffers[0].buf = (char*)&len;
		buffers[1].len = len;
		buffers[1].buf = (char*)data;
		numBuffers = 2;
	}

	ret = WSASendTo( m_net_socket, buffers, numBuffers, &nSend, 0, (struct sockaddr *)to, sizeof( *to ), NULL, NULL );
	if ( ret == SOCKET_ERROR )
	{
		errno = WSAGetLastError();
		Sys_VPrintf( "ERROR: Sys_SendPacket: ( %i ) %s\r\n", errno, strerror( errno ) );
	}
	else
	{
		m_fBytesSent += nSend;
	}
}

bool CMasterDlg::Sys_ParseCommandLineArg( const char *pKey, char *pValueBuff, int valueBuffSize )
{
	// Try to resolve via configuration file first
	if ( KeyValues *pValue = GetGlobalSettings()->FindKey( pKey ) )
	{
		if ( pValueBuff && valueBuffSize > 0 )
		{
			char const *szValue = pValue->GetString();
			// Check if value needs to resolve "#.../"
			if ( char const *szRelPath = StringAfterPrefix( szValue, "#.../" ) )
			{
				// Extract path:
				V_ExtractFilePath( g_szCenterChunkFile, pValueBuff, valueBuffSize );
				int nStrLen = Q_strlen( pValueBuff );
				Q_strncpy( pValueBuff + nStrLen, szRelPath, valueBuffSize - nStrLen );
			}
			else
			{
				Q_strncpy( pValueBuff, szValue, valueBuffSize );
			}
		}
		return true;
	}

	const char *pCmdLine = GetCommandLine();

	const char* pArg = V_stristr( pCmdLine, pKey );
	if ( !pArg )
	{
		return false;
	}

	if ( pValueBuff )
	{
		// caller wants next token
		pArg += strlen( pKey );
		if ( pArg[0] == ' ' )
		{
			// skip past space
			pArg++;
		}

		int i;
		for ( i=0; i<valueBuffSize; i++ )
		{
			pValueBuff[i] = *pArg;
			if ( *pArg == '\0' || *pArg == ' ' )
			{
				break;
			}
			pArg++;
		}
		pValueBuff[i] = '\0';
	}

	return true;
}

char *CMasterDlg::MSG_ReadString( void )
{
	char	*start;
	bool    bMore;
	
	start = ( char * )m_PacketData + m_msg_readcount;
	
	for ( ; m_msg_readcount < m_packet_length ; m_msg_readcount++ )
		if ( ( ( m_PacketData[m_msg_readcount] == '\r' ) ||
		     ( m_PacketData[m_msg_readcount] == '\n' ) )
		|| m_PacketData[m_msg_readcount] == 0 )
			break;
	
	bMore = m_PacketData[m_msg_readcount] != '\0';

	m_PacketData[m_msg_readcount] = 0;
	m_msg_readcount++;
	
	// skip any \r\n
	if ( bMore )
	{
		while ( m_PacketData[m_msg_readcount] == '\r' ||
			   m_PacketData[m_msg_readcount] == '\n' )
		{
		   m_msg_readcount++;
		};
	}

	return start;
}

unsigned char CMasterDlg::MSG_ReadByte( void )
{
	unsigned char *c;

	if ( m_msg_readcount >= m_packet_length )
	{
		Sys_Printf( "Overflow reading byte\n" );
		return ( unsigned char )-1;
	}

	c = ( unsigned char * )m_PacketData + m_msg_readcount;
	m_msg_readcount += sizeof( unsigned char );

	return *c;
}

unsigned short CMasterDlg::MSG_ReadShort( void )
{
	unsigned char *c;
	unsigned short r;

	if ( m_msg_readcount >= m_packet_length )
	{
		Sys_Printf( "Overflow reading short\n" );
		return ( unsigned short )-1;
	}

	c = ( unsigned char * )m_PacketData + m_msg_readcount;
	m_msg_readcount += sizeof( unsigned short );

	r = *( unsigned short * )c;

	return r;
}

unsigned int CMasterDlg::MSG_ReadLong( void )
{
	unsigned char *c;
	unsigned int r;

	if ( m_msg_readcount >= m_packet_length )
	{
		Sys_Printf( "Overflow reading int\n" );
		return ( unsigned int )-1;
	}

	c = ( unsigned char * )m_PacketData + m_msg_readcount;
	m_msg_readcount += sizeof( unsigned int );

	r = *( unsigned int * )c;

	return r;
}

void CMasterDlg::ResetProfilingTimer()
{
	m_fProfilingStartTime = Sys_FloatTime();
	m_fBytesProcessed = 0.0f;
	m_nInTransactions = 0;
	m_fBytesSent = 0.0f;
}

float CMasterDlg::GetBytesProcessed()
{
	return m_fBytesProcessed;
}

int CMasterDlg::GetInTransactions()
{
	return m_nInTransactions;
}

float CMasterDlg::GetOutBytesProcessed()
{
	return m_fBytesSent;
}

void CMasterDlg::ListServers() 
{
	search_criteria_t criteria;
	criteria.useempty = true;

	Sys_Printf( "\nActive Servers:\n" );
	Sys_Printf( "--------------------\n" );
	sv_t *pServer;
	int i = 1;
	for ( int h = 0; h < SERVER_HASH_SIZE; h++ )
	{
		for ( pServer = m_pGameServers[ h ]; pServer ; pServer = pServer->next, i++ )
		{
			if ( ServerMatchesCriteria( pServer, &criteria ) )
			{
				// skip empties
				continue;
			}

			char szAddress[64];
			Sys_AdrToString( pServer->address, szAddress, sizeof( szAddress ) );

			Sys_Printf( "%i: %s Game:%s Map:%s\n",
				i, szAddress, pServer->gamedir.value, pServer->map.value );
			Sys_Printf( "  Users:%6i Bots:%6i\n",
				pServer->players - pServer->bots, pServer->bots );
		}
	}

	Sys_Printf( "\nEmpty Servers:\n" );
	Sys_Printf( "--------------------\n" );
	i = 1;
	for ( int h = 0; h < SERVER_HASH_SIZE; h++ )
	{
		for ( pServer = m_pGameServers[ h ]; pServer ; pServer = pServer->next, i++ )
		{
			if ( !ServerMatchesCriteria( pServer, &criteria ) )
			{
				// skip non-empties
				continue;
			}

			char szAddress[64];
			Sys_AdrToString( pServer->address, szAddress, sizeof( szAddress ) );

			Sys_Printf( "%i: %s Game:%s Map:%s\n",
				i, szAddress, pServer->gamedir.value, pServer->map.value );
			Sys_Printf( "  Users:%6i Bots:%6i\n",
				pServer->players - pServer->bots, pServer->bots );
		}
	}

	Sys_Printf( "\nTotals By Game:\n" );
	Sys_Printf( "--------------------\n" );
	modsv_t *pModServer;
	i = 1;
	for ( int h = 0; h < MOD_HASH_SIZE; h++ )
	{
		for ( pModServer = m_pMods[ h ]; pModServer ; pModServer = pModServer->next, i++ )
		{
			Sys_Printf( "%i: %s\n",
				i, pModServer->gamedir );
			Sys_Printf( " Internet: Servers:%6i Users:%6i Bots:%6i BotServers:%6i\n",
				pModServer->ip_servers, pModServer->ip_players - pModServer->ip_bots, pModServer->ip_bots, pModServer->ip_bots_servers );
			Sys_Printf( " LAN:      Servers:%6i Users:%6i Bots:%6i BotServers:%6i\n",
				pModServer->lan_servers, pModServer->lan_players - pModServer->lan_bots, pModServer->lan_bots, pModServer->lan_bots_servers );
		}
	}
}

void CMasterDlg::ListPorts() 
{
	Sys_Printf( "\nXLSP Ports:\n" );
	Sys_Printf( "--------------------\n" );

	for ( int iIndex = m_XLSPPortMapping.FirstInorder(); iIndex != m_XLSPPortMapping.InvalidIndex(); iIndex = m_XLSPPortMapping.NextInorder( iIndex ) )
	{
		address_t address = m_XLSPPortMapping.Key( iIndex );
		xlspTitleServer_t *pTitleServer = &m_XLSPPortMapping[iIndex];

		char szAddress[64];
		Sys_AdrToString( address, szAddress, sizeof( szAddress ) );

		Sys_Printf( "%s:%d        %s\n", pTitleServer->SGName, pTitleServer->nXLSPPort, szAddress );
	}
}

bool CMasterDlg::MSG_ReadData( int nLength, void *nBuffer )
{
	char	*start;
	start = ( char * )m_PacketData + m_msg_readcount;
	
	// Read error
	if ( ( m_msg_readcount + nLength ) > m_packet_length )
	{
		nBuffer = NULL;
		return FALSE;
	}

	memcpy( nBuffer, start, nLength );
	m_msg_readcount += nLength;
	return TRUE;
}

/*
==================
unsigned char Nibble( char c )

Returns the 4 bit nibble for a hex character
==================
*/
unsigned char CMasterDlg::Nibble( char c )
{
	if ( ( c >= '0' ) &&
		 ( c <= '9' ) )
	{
		 return ( unsigned char )( c - '0' );
	}

	if ( ( c >= 'A' ) &&
		 ( c <= 'F' ) )
	{
		 return ( unsigned char )( c - 'A' + 0x0a );
	}

	if ( ( c >= 'a' ) &&
		 ( c <= 'f' ) )
	{
		 return ( unsigned char )( c - 'a' + 0x0a );
	}

	return 0x00;
}

/*
==================
HexConvert( char *pszInput, int nInputLength, unsigned char *pOutput )

Converts pszInput Hex string to nInputLength/2 binary
==================
*/
void CMasterDlg::HexConvert( char *pszInput, int nInputLength, unsigned char *pOutput )
{
	unsigned char *p;
	int i;
	char *pIn;

	p = pOutput;
	for ( i = 0; i < nInputLength; i+=2 )
	{
		pIn = &pszInput[i];

		*p = ( unsigned char )( Nibble( pIn[0] ) << 4 | Nibble( pIn[1] ) );		

		p++;
	}
}

void CMasterDlg::GenerateFakeServers( void )
{
	sv_t	*sv;
	address_t adr;
	int i, j;
	char szModName[32];
	int c;
	char value[32];
	char info[1024];
	char temp[1024];

	memset( &adr, 0, sizeof( address_t ) );

	for ( i = 0; i < NUM_FAKE; i++ )
	{
		sv = (sv_t *)malloc( sizeof( *sv ) );
		memset( sv, 0, sizeof( *sv ) );

		// Create a fake internet address
		int iIndex = rand() % m_XLSPPortMapping.Count();
		adr = m_XLSPPortMapping.Key( iIndex );

		sv->address = adr;
		sv->hXLSPPort = iIndex;

		// Assign the unique id.
		sv->uniqueid = m_nUniqueID++;

		sv->islan = true;

		sv->bIsReserved = rand() % 8 ? 0 : 1;

		V_snprintf( szModName, sizeof( szModName ), "%s%03i", ( int )( rand() %2 ) == 0 ? "mod" : "MOD", rand() % 10 );

		SetCriteria( &sv->gamedir, szModName );

		sv->maxPlayers = rand() % 30 + 2;
		sv->players = rand() % sv->maxPlayers;

		if ( sv->players )
		{
			sv->bots = rand() % sv->players;
		}
		else
		{
			sv->bots = 0;
		}

		V_snprintf( temp, sizeof( temp ), "map%03i", rand() % 10 );
		SetCriteria( &sv->map, temp );

		c = rand() % ARRAYSIZE( g_FakeInfoKeys );
		if ( !c )
		{
			 c = 1;
		}
		for ( j = 0; j < c; j++ )
		{
			V_snprintf( value, sizeof( value ), "%i", rand() % 100 );
			V_snprintf( info, sizeof( info ), "\\%s\\%s", g_FakeInfoKeys[ j ], value );
			V_strncat( sv->info, info, sizeof( sv->info ) );
		}
		sv->info_length = strlen( sv->info ) + 1;

		sv->time = ( int )( m_curtime - ( double )( rand() % 1000 ) );

		int hServerHash = HashServer( &sv->address );
		sv->next = m_pGameServers[hServerHash];
		m_pGameServers[hServerHash] = sv;
	}
}

void CMasterDlg::ComputeStatistics()
{
	ComputeModStatistics();

	m_nServerCount = 0;
	m_nUsers = 0;
	m_nLanServerCount = 0;
	m_nLanUsers = 0;
	m_nBotCount = 0;
	m_nLanBotCount = 0;
	m_nMaxSlots = 0;
	m_nEmpty = 0;
	
	for ( int h = 0; h < SERVER_HASH_SIZE; h++ )
	{
		for ( sv_t *sv = m_pGameServers[ h ]; sv; sv=sv->next )
		{
			if ( sv->islan )
			{
				m_nLanServerCount++;
				m_nLanUsers += ( sv->players - sv->bots );
			}
			else
			{
				m_nServerCount++;
				m_nUsers += ( sv->players - sv->bots );
			}

			if ( sv->bots )
			{
				if ( sv->islan )
				{
					m_nLanBotCount += sv->bots;
				}
				else
				{
					m_nBotCount += sv->bots;
				}
			}

			if ( sv->players != 0 )
			{
				m_nMaxSlots += sv->maxPlayers;
			}
			else
			{
				m_nEmpty++;
			}
		}
	}
	
	CheckForNewLogFile();
}

void CMasterDlg::FreeServers()
{
	sv_t *p, *n;
	for ( int h = 0; h < SERVER_HASH_SIZE; h++ )
	{
		p = m_pGameServers[h];
		while ( p )
		{
			n = p->next;
			free( p );
			p = n;
		}
		m_pGameServers[h] = NULL;
	}

	FreeMods();
}

bool CMasterDlg::IsVersionLessThan( const char *pszUser, const char *pszServer )
{
	// Turn 1.0.0.9 into 1009
	if ( VersionToInt( pszUser ) < VersionToInt( pszServer ) )
		return TRUE;

	return FALSE;
}

bool CMasterDlg::IsVersionEqualTo( const char *pszStringA, const char *pszStringB )
{
	if ( VersionToInt( pszStringA ) == VersionToInt( pszStringB ) )
		return TRUE;

	return FALSE;
}

int CMasterDlg::VersionToInt( const char *pszVersion )
{
	char szOut[ 32 ];
	const char *pIn;
	char *pOut;

	pIn = pszVersion;
	pOut = szOut;

	while ( *pIn )
	{
		if ( *pIn != '.' )
		{
			*pOut++ = *pIn;
		}
		pIn++;
	}
	*pOut = '\0';

	return atoi( szOut );
}

sv_t *CMasterDlg::FindServerByAddress( address_t *address )
{
	sv_t *p;

	if ( !address )
		return NULL;

	int hServerHash = HashServer( address );
	p = m_pGameServers[hServerHash];
	while ( p )
	{
		if ( Sys_CompareAdr( *address, p->address ) )
		{
			return p;
		}

		p = p->next;
	}

	return NULL;
}

int CMasterDlg::HashServer( address_t *address )
{
	// compute a hash value
	unsigned int c = 0;
	char *p;
	int i;

	p = ( char * )&address->sin_addr;
	for ( i = 0; i < 4; i++ )
	{
		c += ( *p << 1 );
		c ^= *p;
		p++;
	}

	p = ( char * )&address->sin_port;
	for ( i = 0; i < 2; i++ )
	{
		c += ( *p << 1 );
		c ^= *p;
		p++;
	}

	c = c % SERVER_HASH_SIZE;
	return c;
}

//-----------------------------------------------------------------------------
// Purpose: Execute a KV command query
//-----------------------------------------------------------------------------
void CMasterDlg::Packet_KV_Cmd( void )
{
	CKVCommand cmd;
	memset( &cmd, 0, sizeof( cmd ) );

	cmd.m_nCommand = A2A_KV_CMD;
	cmd.m_nVersion = m_PacketData[m_msg_readcount++];
	if ( cmd.m_nVersion != A2A_KV_VERSION )
		return;

	cmd.m_nHeader = MSG_ReadLong();
	cmd.m_nReplyId = MSG_ReadLong();
	cmd.m_nChallenge = MSG_ReadLong();
	cmd.m_nExtra = MSG_ReadLong();
	cmd.m_numBytes = MSG_ReadLong();

	if ( m_msg_readcount + cmd.m_numBytes > m_packet_length )
		return;

	CUtlBuffer buf( &m_PacketData[ m_msg_readcount ], cmd.m_numBytes, CUtlBuffer::READ_ONLY );
	buf.ActivateByteSwapping( !CByteswap::IsMachineBigEndian() );
	m_msg_readcount += cmd.m_numBytes;

	cmd.m_pKV = new KeyValues( "" );
	KeyValues::AutoDelete autodelete_pKV( cmd.m_pKV );
	if ( !cmd.m_pKV )
		return;
	if ( !cmd.m_pKV->ReadAsBinary( buf ) )
		return;

	switch ( cmd.m_nHeader )
	{
	case MAKE_4BYTES( 'X', '-', 'M', '1' ):
		// Xbox 360 -> Master server
		KV_Cmd_X360_to_Master_1( cmd );
		return;
	}
}

void CMasterDlg::KV_Cmd_X360_to_Master_1( CKVCommand &cmd )
{
	char const *szName = cmd.m_pKV->GetName();

	if ( !Q_stricmp( szName, "stat_agg" ) )
	{
		// Walk all aggregated values
		for ( KeyValues *kvValue = cmd.m_pKV->GetFirstValue(); kvValue; kvValue = kvValue->GetNextValue() )
		{
			switch ( kvValue->GetDataType() )
			{
			case KeyValues::TYPE_INT:
				{
					char const *szStatName = kvValue->GetName();
					int nValue = kvValue->GetInt();

					// Get current global stat value
					float flValue = GetGlobalStats()->GetFloat( szStatName, nValue );

					// Aggregate @ 10% rate
					const float flRate = 0.1f;
					flValue = ( flRate * nValue + flValue * (1.0f-flRate) );

					// Store new value
					GetGlobalStats()->SetFloat( szStatName, flValue );
					kvValue->SetInt( NULL, ( int ) flValue );
				}
				break;
			}
		}

		// Respond:
		// Master server -> Xbox 360
		cmd.m_nHeader = MAKE_4BYTES( 'M', '-', 'X', '1' );
		KV_Respond_Cmd( cmd );
	}
	else if ( !Q_stricmp( szName, "stat_query" ) )
	{
		// Walk all queried values
		for ( KeyValues *kvValue = cmd.m_pKV->GetFirstValue(); kvValue; kvValue = kvValue->GetNextValue() )
		{
			switch ( kvValue->GetDataType() )
			{
			case KeyValues::TYPE_INT:
				{
					char const *szStatName = kvValue->GetName();
					int nValue = kvValue->GetInt();

					// Get current global stat value
					float flValue = GetGlobalStats()->GetFloat( szStatName, nValue );
					kvValue->SetInt( NULL, ( int ) flValue );
				}
				break;
			}
		}

		// Respond:
		// Master server -> Xbox 360
		cmd.m_nHeader = MAKE_4BYTES( 'M', '-', 'X', '1' );
		KV_Respond_Cmd( cmd );
	}
	else if ( !Q_stricmp( szName, "data_chunk" ) )
	{
		// Do not respond in case of a requested version mismatch
		if ( cmd.m_pKV->GetInt( "version" ) != GetGlobalInfoChunk()->GetInt( "version" ) )
			return;

		// Send back XLSP master data info
		cmd.m_pKV = GetGlobalInfoChunk_Part( cmd.m_pKV->GetInt( "chunk" ) );

		// Respond:
		// Master server -> Xbox 360
		cmd.m_nHeader = MAKE_4BYTES( 'M', '-', 'X', '1' );
		KV_Respond_Cmd( cmd );
	}
	else if ( !Q_stricmp( szName, "data_patch" ) )
	{
		// Do not respond in case of a requested version mismatch
		if ( cmd.m_pKV->GetInt( "version" ) != GetGlobalInfoChunk()->GetInt( "version" ) )
			return;

		// Send back XLSP master data info
		cmd.m_pKV = GetGlobalInfoPatch_Part( cmd.m_pKV->GetInt( "chunk" ) );

		// Respond:
		// Master server -> Xbox 360
		cmd.m_nHeader = MAKE_4BYTES( 'M', '-', 'X', '1' );
		KV_Respond_Cmd( cmd );
	}
	else if ( !Q_stricmp( szName, "datarequest" ) )
	{
		// Store user data for reporting
		m_ReportingThreads[ THREAD_USERDATA ].AddReportingData( cmd.m_pKV );

		// Send back XLSP master data info
		cmd.m_pKV = GetMasterData();

		// Respond:
		// Master server -> Xbox 360
		cmd.m_nHeader = MAKE_4BYTES( 'M', '-', 'X', '1' );
		KV_Respond_Cmd( cmd );
	}
	else if ( !Q_stricmp( szName, "vote" ) )
	{
		// Store user data for reporting
		m_ReportingThreads[ THREAD_USERVOTE ].AddReportingData( cmd.m_pKV );

		// Respond:
		// Master server -> Xbox 360
		cmd.m_nHeader = MAKE_4BYTES( 'M', '-', 'X', '1' );
		KV_Respond_Cmd( cmd );
	}
}

void CMasterDlg::KV_Respond_Cmd( CKVCommand &cmd )
{
	CUtlBuffer buf( m_Reply, sizeof( m_Reply ) );

	buf.PutUnsignedInt( 0xFFFFFFFF );
	buf.PutUnsignedChar( cmd.m_nCommand );
	buf.PutUnsignedChar( cmd.m_nVersion );
	buf.PutUnsignedInt( cmd.m_nHeader );
	buf.PutUnsignedInt( cmd.m_nReplyId );
	buf.PutUnsignedInt( cmd.m_nChallenge );
	buf.PutUnsignedInt( cmd.m_nExtra );

	void *pvKVData = stackalloc( sizeof( m_Reply ) );
	CUtlBuffer bufKV( pvKVData, sizeof( m_Reply ) );
	bufKV.ActivateByteSwapping( !CByteswap::IsMachineBigEndian() );
	if ( !cmd.m_pKV->WriteAsBinary( bufKV ) )
		return;
	
	cmd.m_numBytes = bufKV.TellMaxPut();
	
	buf.PutUnsignedInt( cmd.m_numBytes );
	buf.Put( bufKV.Base(), cmd.m_numBytes );

	Sys_SendPacket( &m_packet_from, (unsigned char *)m_Reply, buf.TellMaxPut() );
}

//-----------------------------------------------------------------------------
// Purpose: Request IP address list, including search criteria
//-----------------------------------------------------------------------------
void CMasterDlg::Packet_GetServersBatch2( void )
{
	char info[ MAX_SINFO ];

	// skip past \n
	m_msg_readcount++;

	// Read batch Start point
	int truenextid = ( int )MSG_ReadLong();

	// get response challenge
	int challenge = ( int )MSG_ReadLong();

	strncpy( info, MSG_ReadString(), MAX_SINFO - 1 );
	info[ MAX_SINFO - 1 ] = 0;

	if ( info[0] )
	{
		// user requested some criteria
		// Read in and create criteria
		search_criteria_t criteria;
		memset( &criteria, 0, sizeof( criteria ) );

		const char *map;
		map = Info_ValueForKey( info, "map" );
		if ( map && map[0] )
		{
			criteria.usemap = 1;
			SetCriteria( &criteria.map, map );
		}

		const char *gamedir;
		gamedir = Info_ValueForKey( info, "gamedir" );
		if ( gamedir && gamedir[ 0 ] )
		{
			criteria.usegame = 1;
			SetCriteria( &criteria.gamedir, gamedir );
		}

		const char *param;
		param = Info_ValueForKey( info, "full" );
		if ( param && param[0] )
		{
			criteria.usefull = 1;
		}
		param = Info_ValueForKey( info, "empty" );
		if ( param && param[0] )
		{
			criteria.useempty = 1;
		}

		// always use private, servers must be rejected when the keys don't match
		// an empty query key should only match servers with an empty key
		// a provided key should only match servers with that same key
		const char *pPrivateString;
		pPrivateString = Info_ValueForKey( info, "private" );
		criteria.usePrivate = 1;
		SetCriteria( &criteria.privateKey, pPrivateString );

		Packet_BatchResponder( truenextid, challenge, &criteria );
	}
	else
	{
		Packet_BatchResponder( truenextid, challenge, NULL );
	}
}

//-----------------------------------------------------------------------------
// True if server matches criteria, false otherwise
//-----------------------------------------------------------------------------
bool CMasterDlg::ServerMatchesCriteria( sv_t *server, search_criteria_t *criteria )
{
	if ( !criteria )
		return true;

	if ( criteria->usegame )
	{
		if ( !CriteriaAreEqual( &criteria->gamedir, &server->gamedir ) )
			return false;
	}

	if ( criteria->usemap )
	{
		if ( !CriteriaAreEqual( &criteria->map, &server->map ) )
			return false;
	}

	if ( criteria->useempty )
	{
		// servers in a reserved state cannot be candidates, regardless of players or bots
		if ( server->bIsReserved )
			return false;
		if ( server->gameId == E_GAME_L4D )
		{
			// L4D rules
			if ( !( ( server->players == 0 ) || ( server->players - server->bots == 0 ) ) )
				return false;
		}
		else
		{
			if ( server->players != 0 )
				return false;
		}
	}

	if ( criteria->usefull )
	{
		if ( server->gameId == E_GAME_L4D )
		{
			// L4D rules
			if ( server->players - server->bots < 4 )
				return false;
		}
		else
		{
			if ( server->players != server->maxPlayers )
				return false;
		}
	}

	if ( criteria->usePrivate )
	{
		if ( !CriteriaAreEqual( &criteria->privateKey, &server->privateKey ) )
			return false;
	}

	// matches all specified criteria
	return true;
}

static bool s_bServerListSortFuncJitter;
static int s_nServerListSortFuncSeed = 0;
static int s_nServerListSortFuncStart = 0;
static void ServerListSortFunc_Seed()
{
	s_nServerListSortFuncSeed = 25 + rand() % 10;
	++s_nServerListSortFuncStart;
}
static bool ServerListSortFunc( sv_t* const &pLHS, sv_t* const &pRHS )
{
	// sort by SG name, want the same SGs together
	int sort = strcmp( 
					g_pMaster->m_XLSPPortMapping[pLHS->hXLSPPort].SGName, 
					g_pMaster->m_XLSPPortMapping[pRHS->hXLSPPort].SGName );
	if ( sort != 0 )
	{
		return sort < 0;
	}

	// sort by SG port
	// insert load balancing algorithm here, need a way to prefer ports over another
	// the heartbeat for each title server will encode a load metric about the machine
	// the ports can be sort accordingly

	int nLport = g_pMaster->m_XLSPPortMapping[pLHS->hXLSPPort].nXLSPPort;
	int nRport = g_pMaster->m_XLSPPortMapping[pRHS->hXLSPPort].nXLSPPort;

	//
	// We go by port MOD seed
	// preferring to start at given "start" offset
	//
	if ( s_bServerListSortFuncJitter )
	{
		int nLmodSeed = ( ( nLport % s_nServerListSortFuncSeed ) + s_nServerListSortFuncStart ) % s_nServerListSortFuncSeed;
		int nRmodSeed = ( ( nRport % s_nServerListSortFuncSeed ) + s_nServerListSortFuncStart ) % s_nServerListSortFuncSeed;
		sort = nLmodSeed - nRmodSeed;
		if ( sort != 0 )
		{
			return sort < 0;
		}
		//
		// If they seed the same, then sort by bare port numbers
		//
	}

	sort = nLport - nRport;
	return sort < 0;
}

//-----------------------------------------------------------------------------
// Purpose: Constructs response to old or new style search string
// Input  : truenextid - 
//			*criteria - 
//-----------------------------------------------------------------------------
void CMasterDlg::Packet_BatchResponder( int truenextid, int challenge, search_criteria_t *pCriteria )
{
	bool bSendInfo = ( truenextid & ( 1<<31 ) ) != 0;
	int nextid = truenextid & ~( 1<<31 );

	int nBytesWritten = 0;
	V_snprintf( m_Reply, sizeof( m_Reply ), "%c%c%c%c%c\n", 255,255,255,255, M2A_SERVER_BATCH );
	nBytesWritten += 6;

	// save and skip past id position
	int savepos = nBytesWritten;
	nBytesWritten += sizeof( int );
	
	// echo challenge back
	*(int *)&m_Reply[nBytesWritten] = challenge;
	nBytesWritten += sizeof( int );
	
	// add all matching servers to list
	// sort allows complex rules to provide caller in-order best choice

	// when info is requested, the list must be deterministic for proper continue pattern
	s_bServerListSortFuncJitter = ( bSendInfo == false );
	ServerListSortFunc_Seed();

	CUtlRBTree< sv_t*, int > sortedList( 0, 0, ServerListSortFunc );
	sv_t *pServer;
	for ( int hServerHash = 0; hServerHash < SERVER_HASH_SIZE; hServerHash++ )
	{
		pServer = m_pGameServers[hServerHash];
		for ( ; pServer ; pServer = pServer->next )
		{
			if ( !ServerMatchesCriteria( pServer, pCriteria ) )
			{
				continue;
			}

			sortedList.Insert( pServer );
		}
	}

	int nCurrent = 0;
	pServer = NULL;
	bool bNoMore = false;
	const char *pLastSGName = "";
	for ( int iIndex = sortedList.FirstInorder(); iIndex != sortedList.InvalidIndex(); iIndex = sortedList.NextInorder( iIndex ), nCurrent++ )
	{
		if ( nextid > nCurrent )
		{
			// iterate to prior stop point
			continue;
		}

		pServer = sortedList[iIndex];

		xlspTitleServer_t *pTitleServer = &m_XLSPPortMapping[pServer->hXLSPPort];

		// build a compact list, only emit SG name when it changes (order due to sorting)
		char szAddress[128];
		int addressLen = 0;
		if ( strcmp( pLastSGName, pTitleServer->SGName ) )
		{
			if ( pLastSGName[0] )
			{
				// add seperator after prior ports
				szAddress[addressLen++] = '\xFF';
				szAddress[addressLen++] = '\xFF';			
			}

			// name changed emit it
			addressLen += V_snprintf( szAddress + addressLen, sizeof( szAddress ) - addressLen, "%s\n", pTitleServer->SGName );
			pLastSGName = pTitleServer->SGName;
		}

		// add two byte port, lsb,msb
		szAddress[addressLen] = pTitleServer->nXLSPPort & 0xFF;
		szAddress[addressLen+1] = ( pTitleServer->nXLSPPort >> 8 ) & 0xFF;
		addressLen += 2;

		// leave room for address, info, and terminal
		int infoLen = bSendInfo ? pServer->info_length : 0;
		if ( nBytesWritten + addressLen + infoLen + 2 >= sizeof( m_Reply ) )
		{
			bNoMore = true;
			break;
		}

		memcpy( &m_Reply[nBytesWritten], szAddress, addressLen );
		nBytesWritten += addressLen;

		if ( infoLen )
		{
			memcpy( &m_Reply[nBytesWritten], pServer->info, infoLen );
			nBytesWritten += infoLen;
		}
	}

	// add terminal port
	m_Reply[nBytesWritten++] = '\x00';
	m_Reply[nBytesWritten++] = '\x00';

	if ( bNoMore ) 
	{
		// terminated without iterating all servers
		// write the index so caller can continue
		truenextid = nCurrent;
	}
	else
	{
		// iterated all servers
		// 0 is end of list id marker
		truenextid = 0;
	}

	if ( bSendInfo )
	{
		truenextid |= ( 1<<31 );
	}

	// put continue or end-of-list id back
	*(int *)&m_Reply[savepos] = truenextid;

	Sys_SendPacket( &m_packet_from, (unsigned char *)m_Reply, nBytesWritten );
}

CMasterThread::CMasterThread()
{
	m_bThreadShouldExit = false;
}

CMasterThread::~CMasterThread()
{
	Shutdown();
}

bool CMasterThread::Init( SOCKET socketReceive )
{
	m_ListenSocket = socketReceive;
	return Start();
}

bool CMasterThread::Start( unsigned nBytesStack )
{
	Shutdown();

	m_bThreadShouldExit = false;

	if ( CThread::Start( nBytesStack ) )
	{
		// Ahhh the perfect cross-platformness of the threads library.
#ifdef _WIN32
		SetPriority( THREAD_PRIORITY_HIGHEST );
#elif _LINUX
		//SetPriority( PRIORITY_MAX );
#endif
		return true;
	}
	else
	{
		return false;
	}
}

void CMasterThread::Shutdown()
{
	if ( !IsAlive() )
		return;
		
	m_bThreadShouldExit = true;
	
	Join(); // Wait for the thread to exit.

	for ( int i = 0; i < m_Packets.Count(); ++i )
	{
		delete m_Packets[ i ];
	}
	m_Packets.Purge();
}

void CMasterThread::GetQueuedPackets( CUtlVector< QueuedPacket_t * > &list )
{
	m_PacketsCS.Lock();
	list.CopyArray( m_Packets.Base(), m_Packets.Count() );
	m_Packets.RemoveAll();
	m_PacketsCS.Unlock();
}

int CMasterThread::Run()
{
	sockaddr_in sa;
	int fromlen = sizeof( sa );

	while ( !m_bThreadShouldExit )
	{
		FD_ZERO( &m_fdset );
		FD_SET( (SOCKET)m_ListenSocket, &m_fdset );

		struct timeval tv;
		tv.tv_sec = 0;
		tv.tv_usec = 10000;
		if ( select( 0, &m_fdset, NULL, NULL, &tv ) == SOCKET_ERROR )
		{
			return -1;
		}

		bool bGotPacket = true;
		while ( bGotPacket )
		{
			int nBytes = recvfrom ( m_ListenSocket, ( char * )m_IncomingData, sizeof( m_IncomingData ), 0, ( struct sockaddr * )&sa, &fromlen );
			if ( nBytes == -1 )
			{
				int err = WSAGetLastError();
				switch ( err )
				{
				case WSAEWOULDBLOCK:
					{
						bGotPacket = false;
					}
					break;
				case WSAECONNRESET:
				case WSAECONNREFUSED:
				case WSAEMSGSIZE:
				default:
					break;
				}
			}
			else if ( nBytes > 0 )
			{
				QueuedPacket_t *qp = new QueuedPacket_t();
				qp->m_From = sa;
				qp->m_Data.Set( m_IncomingData, nBytes );
				
				{
					m_PacketsCS.Lock();
					m_Packets.AddToTail( qp );
					m_PacketsCS.Unlock();
				}
			}
		}
	}
	return 1;
}

CReportingThread::CReportingThread()
{
	memset( &m_mysql, 0, sizeof( m_mysql ) );
	m_bMySqlConnected = false;
	m_pConfig = new KeyValues( "SqlConfig" );

	m_bThreadShouldExit = false;
}

CReportingThread::~CReportingThread()
{
	Shutdown();

	if ( m_pConfig )
		m_pConfig->deleteThis();
}

bool CReportingThread::Init( char const *chFileName )
{
	// Check if special flag is specified, otherwise don't run reporting thread
	if ( !chFileName || !*chFileName )
		return true;

	// Load the config settings
	CUtlBuffer fileBuffer;
	if ( !ReadFileToBuffer( chFileName, fileBuffer, true ) )
	{
		Error( "XLSPMaster: Failed to load SQL Configuration '%s'", chFileName );
		return false;
	}

	if ( !m_pConfig->LoadFromBuffer( "SqlConfig", fileBuffer ) )
	{
		Error( "XLSPMaster: Failed to unserialize SQL Configuration '%s'", chFileName );
		return false;
	}

	// Make sure the tabledef is correct
	if ( !m_pConfig->FindKey( "tabledef" )->GetFirstValue() )
	{
		Error( "XLSPMaster: SQL Configuration '%s' is missing tabledef", chFileName );
		return false;
	}

	// Init
	Msg( "MySQL Client API Version is %s\n", mysql_get_client_info() );
	if ( !mysql_init( &m_mysql ) )
	{
		Error( "mysql_init failed! %s\n", mysql_error( &m_mysql ) );
		return false;
	}

	my_bool bReconnect = true;
	mysql_options( &m_mysql, MYSQL_OPT_RECONNECT, &bReconnect );

	// Connect
	if ( !mysql_real_connect( &m_mysql,
		m_pConfig->GetString( "db/host" ),
		m_pConfig->GetString( "db/user" ),
		m_pConfig->GetString( "db/pwd" ),
		m_pConfig->GetString( "db/schema" ),
		m_pConfig->GetInt( "db/port" ),
		NULL, 0 ) )
	{
		mysql_close( &m_mysql );
		Error( "mysql_real_connect failed! %s\n", mysql_error( &m_mysql ) );
		return false;
	}
	mysql_options( &m_mysql, MYSQL_OPT_RECONNECT, &bReconnect );	// need to set it after connect too according to docs

	// Information
	Msg( "MySQL Server Version is %s\n", mysql_get_server_info( &m_mysql ) );

	m_bMySqlConnected = true;
	return Start();
}

bool CReportingThread::Start( unsigned int nBytesStack /* = 0 */ )
{
	Shutdown();

	m_bThreadShouldExit = false;

	return CThread::Start( nBytesStack );
}

void CReportingThread::Shutdown()
{
	if ( !IsAlive() )
		return;

	m_bThreadShouldExit = true;

	Join(); // Wait for the thread to exit.

	// Free pending report data
	for ( int i = 0; i < m_ReportData.Count(); ++i )
	{
		m_ReportData[ i ]->deleteThis();
	}
	m_ReportData.Purge();

	// Close mysql connection
	if ( m_bMySqlConnected )
	{
		mysql_close( &m_mysql );
		memset( &m_mysql, 0, sizeof( m_mysql ) );
		m_bMySqlConnected = false;
	}
}

void CReportingThread::AddReportingData( KeyValues *pData )
{
	if ( !m_bMySqlConnected )
		return;

	if ( m_ReportData.Count() > REPORT_QUEUE_BACKLOG_CRITICAL )
	{
#if DEBUG_OUTPUT_ENABLED
		Warning( "Backlog size critical! Dropping report data!\n" );
#endif
		return;
	}

	m_CS.Lock();
#if DEBUG_FAKE_DATA_ENABLED
	for ( int k = 0; k < REPORT_FAKE_DATA; ++ k )
#endif
	{
		KeyValues *pCopy = pData->MakeCopy();
		m_ReportData.AddToTail( pCopy );
	}
	m_CS.Unlock();
}

int CReportingThread::Run()
{
	char chQueryStart[4096];
	
	char *pchBuffer = chQueryStart;
	Q_snprintf( pchBuffer, 128, "INSERT INTO %s( ", m_pConfig->GetString( "db/table" ) );
	pchBuffer += Q_strlen( pchBuffer );

	for( KeyValues *val = m_pConfig->FindKey( "tabledef" )->GetFirstValue(); val; val = val->GetNextValue() )
	{
		Q_snprintf( pchBuffer, 128, "%s, ", val->GetString() );
		pchBuffer += Q_strlen( pchBuffer );
	}

	Q_snprintf( pchBuffer - 2, 128, " ) VALUES ( " );
	pchBuffer += Q_strlen( pchBuffer );
	char * const pchWriteValues = pchBuffer;

	for ( ; !m_bThreadShouldExit; ThreadSleep( 1000 ) )
	{
#if DEBUG_OUTPUT_ENABLED
		int numRowsReported = 0;
		float flReportStartTime = Plat_FloatTime();
		if ( m_ReportData.Count() > 0 )
		{
			Msg( "Reporting %d/%d data rows @ %.2f\n", m_ReportData.Count(), m_ReportData.NumAllocated(), flReportStartTime );
		}
#endif

		KeyValues *pData = NULL;

		do
		{
			m_CS.Lock();
			
			if ( pData )
			{
				m_ReportData.RemoveMultipleFromHead( 1 );
				pData->deleteThis();
			}

			if ( m_ReportData.Count() )
			{
				pData = m_ReportData.Head();
#if DEBUG_OUTPUT_ENABLED
				{
					static int s_nMaxCount = 0;
					if ( m_ReportData.Count() > s_nMaxCount )
					{
						s_nMaxCount = m_ReportData.Count();
						Msg( "Report backlog peaked at %d\n", s_nMaxCount );
					}
				}
#endif
			}
			else
			{
				pData = NULL;
			}

			m_CS.Unlock();
			if ( !pData )
				break;

			// Now submit the record
			pchBuffer = pchWriteValues;

			for( KeyValues *val = m_pConfig->FindKey( "tabledef" )->GetFirstValue(); val; val = val->GetNextValue() )
			{
				KeyValues *pField = pData->FindKey( val->GetNameSymbol() );
				switch( pField->GetDataType() )
				{
				case KeyValues::TYPE_INT:
					Q_snprintf( pchBuffer, 128, "%d, ", pField->GetInt() );
					break;
				case KeyValues::TYPE_FLOAT:
					Q_snprintf( pchBuffer, 128, "%.3f, ", pField->GetFloat() );
					break;
				case KeyValues::TYPE_UINT64:
					Q_snprintf( pchBuffer, 128, "%llu, ", pField->GetUint64() );
					break;
				case KeyValues::TYPE_STRING:
					*( pchBuffer ++ ) = '\'';
					if ( char const *szString = pField->GetString() )
						// mysql_real_escape_string( &m_mysql, pchBuffer, szString, Q_strlen( szString ) );
						mysql_escape_string( pchBuffer, szString, Q_strlen( szString ) );
					pchBuffer += Q_strlen( pchBuffer );
					Q_snprintf( pchBuffer, 128, "\', " );
					break;
				default:
					Q_snprintf( pchBuffer, 128, "%s, ", m_pConfig->GetString( CFmtStr( "defaultvalues/%s", val->GetString() ), "NULL" ) );
					break;
				}
				pchBuffer += Q_strlen( pchBuffer );
			}

			Q_snprintf( pchBuffer - 2, 128, " )" );
			pchBuffer += Q_strlen( pchBuffer );

			int iResult = mysql_real_query( &m_mysql, chQueryStart, pchBuffer - chQueryStart );
			if ( iResult )
			{
				// An error occurred
				Warning( "Error while submitting query (backlog = %d)! %s\n", m_ReportData.Count(), mysql_error( &m_mysql ) );
				
				// If we have too much data backlogged, then purge some backlog
				if ( m_ReportData.Count() > REPORT_QUEUE_BACKLOG_DISCARDABLE )
				{
#if DEBUG_OUTPUT_ENABLED
					int numPurged = 0;
#endif
					while( m_ReportData.Count() > REPORT_QUEUE_BACKLOG_NORMAL )
					{
						m_CS.Lock();
						for ( int k = 0; k < REPORT_QUEUE_DISCARD_BATCH; ++ k )
						{
							// purge data several items at a time not to create a stall for the main thread on CS
							m_ReportData[k]->deleteThis();
						}
						m_ReportData.RemoveMultipleFromHead( REPORT_QUEUE_DISCARD_BATCH );
						m_CS.Unlock();

#if DEBUG_OUTPUT_ENABLED
						numPurged += REPORT_QUEUE_DISCARD_BATCH;
#endif
					}

#if DEBUG_OUTPUT_ENABLED
					Warning( "Purged %d backlogged records! Normal backlog size = %d\n", numPurged, m_ReportData.Count() );
#endif
				}

				break;	// keep the data in the queue, sleep until next iteration and try to resubmit
			}

#if DEBUG_OUTPUT_ENABLED
			++ numRowsReported;
#endif
		}
		while( pData );

#if DEBUG_OUTPUT_ENABLED
		if ( numRowsReported > 0 )
		{
			float flEndTime = Plat_FloatTime();
			float flDuration = flEndTime - flReportStartTime;
			if ( flDuration > 0 )
			{
				Msg( "Report throughput is %.0f rows/sec [%d/%.2f] @%.2f\n", numRowsReported/flDuration, numRowsReported, flDuration, flEndTime );
			}
		}
#endif
	}

	return 1;
}

