
#include "tier0/platform.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <direct.h>
#include <io.h>
#include <time.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/utime.h>
#include "icommandline.h"
#include "tier1/strtools.h"
#include "tier1/UtlVector.h"
#include "tier1/UtlBuffer.h"
#include "tier1/UtlString.h"
#include "tier1/KeyValues.h"

#define XLSP_CONFIG_FILE	"platform\\scripts\\XLSPTitleServers_%s.360.txt"

FILE	*g_fpOutputConfig;
bool	g_bSpewOnly;

typedef struct sockaddr_in	address_t;

struct xlspAddress_t
{
	int		nPort;
	char	address[256];	
};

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

char *Sys_AdrToString( address_t a, char *pString, int nStringSize )
{
	V_snprintf( pString, nStringSize, "%i.%i.%i.%i:%i",
		a.sin_addr.S_un.S_un_b.s_b1,
		a.sin_addr.S_un.S_un_b.s_b2,
		a.sin_addr.S_un.S_un_b.s_b3,
		a.sin_addr.S_un.S_un_b.s_b4,
		ntohs( a.sin_port ) );

	return pString;
}

void NET_Init()
{
	WSADATA wsaData; 
	WORD wVersionRequested = MAKEWORD( 2, 0 ); 
	int err = WSAStartup( wVersionRequested, &wsaData ); 
	if ( err != 0 )
	{
		Error( "NET_Init: socket: %s %i", strerror( err ), err );
		return;
	}
}

bool NET_StringToSockaddr( const char *s, struct sockaddr *sadr )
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

// No IP or XLSP port can be duplicated
bool IsAddressUnique( CUtlVector< xlspAddress_t > &list, xlspAddress_t *pAddress )
{
	// check addresses
	for ( int i = 0; i < list.Count(); i++ )
	{
		// check address
		if ( !V_stricmp( list[i].address, pAddress->address ) )
		{
			return false;
		}

		// check xlsp port
		if ( list[i].nPort == pAddress->nPort )
		{
			return false;
		}
	}

	return true;
}

bool ArePortsNumericallyAscending( CUtlVector< xlspAddress_t > &list )
{
	for ( int i = 0; i < list.Count(); i++ )
	{
		if ( list[i].nPort != list[0].nPort + i )
		{
			return false;
		}
	}

	return true;
}

bool OpenOutputConfig( const char *pFilename )
{
	g_fpOutputConfig = fopen( pFilename, "wt" );
	if ( !g_fpOutputConfig )
	{
		return false;
	}

	return true;
}

void CloseOutputConfig()
{
	if ( g_fpOutputConfig )
	{
		fclose( g_fpOutputConfig );
		g_fpOutputConfig = NULL;
	}
}

void WriteToConfig( char *pFormat, ... )
{
	char      buffer[4096];
	va_list   arglist;

	va_start( arglist, pFormat );
	V_vsnprintf( buffer, sizeof( buffer ), pFormat, arglist );
	va_end( arglist );

	if ( g_bSpewOnly )
	{
		Msg( "%s", buffer );
		return;
	}

	if ( g_fpOutputConfig )
	{
		fprintf( g_fpOutputConfig, "%s", buffer );
	}
}

void EmitHeader( KeyValues *pHeaderKey, const char *pSGName, int nMasterPortStart, int nNumMasters, int nServerPortStart, int nNumServers )
{
	if ( !pHeaderKey )
	{
		return;
	}
	
	// emit the header
	pHeaderKey = pHeaderKey->GetFirstSubKey();
	while ( pHeaderKey )
	{
		const char *pKeyName = pHeaderKey->GetName();
		const char *pValue = pHeaderKey->GetString();

		KeyValues *pSubKey = pHeaderKey->GetFirstSubKey();
		if ( !pSubKey )
		{
			WriteToConfig( "%-24s %s\n", pKeyName, pValue );
		}
		else
		{
			WriteToConfig( "\n%s\n", pKeyName );	
			WriteToConfig( "{\n" );
			while ( pSubKey )
			{
				pKeyName = pSubKey->GetName();
				pValue = pSubKey->GetString();

				// UserData is generated, IS the only way to communicate to titles about the SG capabilities
				// Expected format is <SGName>**<MasterServerPortStart>_<NumMasterServers>_<TitleServerPortStart>_<NumTitleServers>
				char szString[256];
				if ( !V_stricmp( pKeyName, "UserData" ) )
				{
					V_snprintf( szString, sizeof( szString ), "%s**%d_%d_%d_%d", pSGName, nMasterPortStart, nNumMasters, nServerPortStart, nNumServers );
					pValue = szString;
				}

				WriteToConfig( "\t%-24s %s\n", pKeyName, pValue );
				pSubKey = pSubKey->GetNextKey();
			}
			WriteToConfig( "}\n" );
		}
		pHeaderKey = pHeaderKey->GetNextKey();
	}
}

bool MakeSecureGatewayConfig( KeyValues *pKV )
{
	const char *pKeyName = pKV->GetName();
	const char *pSGName = V_stristr( pKeyName, "**" );	
	if ( !pSGName )
	{
		Error( "MakeSecureGatewayConfig: Malformed SG Name '%s'", pKeyName );
	}
	pSGName += 2;

	if ( !g_bSpewOnly )
	{
		Msg( "\nSecureGateway: %s\n", pKeyName );
	}

	// determine all configs
	CUtlVector< KeyValues * > configList;
	KeyValues *pKey = pKV->GetFirstSubKey();
	while ( pKey )
	{
		const char *pKeyName = pKey->GetName();
		if ( !V_strnicmp( pKeyName, "config_", 7 ) )
		{
			configList.AddToTail( pKey );
		}

		pKey = pKey->GetNextKey();
	}

	if ( !configList.Count() )
	{
		Error( "MakeSecureGatewayConfig: Missing key '%s'", "Config_<???>" );
	}

	for ( int iConfig = 0; iConfig < configList.Count(); iConfig++ )
	{
		KeyValues* pOutputFileKey = configList[iConfig]->FindKey( "OutputFile" );
		if ( !pOutputFileKey )
		{
			Error( "MakeSecureGatewayConfig: Missing key '%s'", "OutputFile" );
		}
		const char *pOutputFilename = pOutputFileKey->GetString();

		if ( !g_bSpewOnly )
		{
			Msg( "Generating: %s\n\n", pOutputFilename );
		}

		KeyValues* pHeaderKey = pKV->FindKey( "Header" );
		if ( !pHeaderKey )
		{
			Error( "MakeSecureGatewayConfig: Missing key '%s'", "Header" );
		}

		KeyValues* pServersKey = pKV->FindKey( "Servers" );
		if ( !pServersKey )
		{
			Error( "MakeSecureGatewayConfig: Missing key '%s'", "Servers" );
		}

		// get the service
		pKey = pServersKey->FindKey( "Service" );
		if ( !pKey )
		{
			Error( "MakeSecureGatewayConfig: Missing key '%s'", "Service" );
		}
		const char *pServiceString = pKey->GetString();

		// get the interface id
		pKey = pServersKey->FindKey( "InterfaceId" );
		if ( !pKey )
		{
			Error( "MakeSecureGatewayConfig: Missing key '%s'", "InterfaceId" );
		}
		int nInterfaceId = pKey->GetInt();

		// get the protocol
		pKey = pServersKey->FindKey( "Protocol" );
		if ( !pKey )
		{
			Error( "MakeSecureGatewayConfig: Missing key '%s'", "Protocol" );
		}
		const char *pProtocolString = pKey->GetString();

		// get the list of master servers
		KeyValues* pMasterServersKey = pServersKey->FindKey( "MasterServers" );
		if ( !pMasterServersKey )
		{
			Error( "MakeSecureGatewayConfig: Missing key '%s'", "MasterServers" );
		}

		CUtlVector< xlspAddress_t > masterServers;
		pMasterServersKey = pMasterServersKey->GetFirstSubKey();
		while ( pMasterServersKey )
		{
			const char *pKeyName = pMasterServersKey->GetName();
			const char *pValue = pMasterServersKey->GetString();

			xlspAddress_t xlspAddress;
			xlspAddress.nPort = atoi( pKeyName );

			address_t address;
			if ( !NET_StringToSockaddr( pValue, (sockaddr*)&address ) )
			{
				Error( "MakeSecureGatewayConfig: Failed to resolve '%s'", pValue );
			}
			Sys_AdrToString( address, xlspAddress.address, sizeof( xlspAddress.address ) );

			if ( !IsAddressUnique( masterServers, &xlspAddress ) )
			{
				Error( "MakeSecureGatewayConfig: Duplicate master server address '%s' or port '%d'", xlspAddress.address, xlspAddress.nPort );
			}

			masterServers.AddToTail( xlspAddress );
			pMasterServersKey = pMasterServersKey->GetNextKey();
		}

		if ( !ArePortsNumericallyAscending( masterServers ) )
		{
			Error( "MakeSecureGatewayConfig: Master server XLSP ports are not numerically ascending." );
		}

		// get the list of title servers
		KeyValues* pTitleServersKey = pServersKey->FindKey( "TitleServers" );
		if ( !pTitleServersKey )
		{
			Error( "MakeSecureGatewayConfig: Missing key '%s'", "TitleServers" );
		}

		CUtlVector< xlspAddress_t > titleServers;
		pTitleServersKey = pTitleServersKey->GetFirstSubKey();
		while ( pTitleServersKey )
		{
			const char *pKeyName = pTitleServersKey->GetName();
			const char *pValue = pTitleServersKey->GetString();

			xlspAddress_t xlspAddress;
			xlspAddress.nPort = atoi( pKeyName );

			address_t address;
			if ( !NET_StringToSockaddr( pValue, (sockaddr*)&address ) )
			{
				Error( "MakeSecureGatewayConfig: Failed to resolve '%s'", pValue );
			}
			Sys_AdrToString( address, xlspAddress.address, sizeof( xlspAddress.address ) );

			if ( !IsAddressUnique( titleServers, &xlspAddress ) )
			{
				Error( "MakeSecureGatewayConfig: Duplicate title server address '%s' or port '%d'", xlspAddress.address, xlspAddress.nPort );
			}

			titleServers.AddToTail( xlspAddress );
			pTitleServersKey = pTitleServersKey->GetNextKey();
		}
		if ( !ArePortsNumericallyAscending( titleServers ) )
		{
			Error( "MakeSecureGatewayConfig: Title server XLSP ports are not numerically ascending." );
		}

		int nServerPortStart = titleServers[0].nPort;
		int nNumServers = titleServers.Count();

		int nMasterPortStart = masterServers[0].nPort;
		int nNumMasters = masterServers.Count();

		if ( !g_bSpewOnly && !OpenOutputConfig( pOutputFilename ) )
		{
			Error( "MakeSecureGatewayConfig: Cannot open '%s'", pOutputFilename );
		}

		time_t t = time( NULL );
		struct tm *tmv = localtime( &t );
		char *pTimeString = asctime( tmv );

		WriteToConfig( "; AUTO GENERATED - %s\n", pTimeString );
		WriteToConfig( "\n" );

		EmitHeader( pHeaderKey, pSGName, nMasterPortStart, nNumMasters, nServerPortStart, nNumServers );
		EmitHeader( configList[iConfig]->FindKey( "Header" ), pSGName, nMasterPortStart, nNumMasters, nServerPortStart, nNumServers );

		WriteToConfig( "\n" );
		WriteToConfig( ";****************************************************************************************************\n" );	
		WriteToConfig( ";MASTER SERVERS\n" );	
		WriteToConfig( ";****************************************************************************************************\n" );	

		// emit the master servers
		for ( int i = 0; i < masterServers.Count(); i++ )
		{
			char *pAddress = masterServers[i].address;
			char *pPort = V_stristr( pAddress, ":" );
			*pPort = '\0';
			pPort++;
			WriteToConfig( "\nServer\n" );	
			WriteToConfig( "{\n" );	
			WriteToConfig( "\t%-24s %d\n", "Id", masterServers[i].nPort );	
			WriteToConfig( "\t%-24s %s\n", "Service", pServiceString );	
			WriteToConfig( "\t%-24s { InterfaceId %d Ip %s Port %s }\n", "Address", nInterfaceId, pAddress, pPort );	
			WriteToConfig( "\t%-24s %s\n", "Protocol", pProtocolString );	
			WriteToConfig( "}\n" );
		}

		WriteToConfig( "\n" );
		WriteToConfig( ";****************************************************************************************************\n" );	
		WriteToConfig( ";TITLE SERVERS\n" );	
		WriteToConfig( ";****************************************************************************************************\n" );	

		// emit the title servers
		for ( int i = 0; i < titleServers.Count(); i++ )
		{
			char *pAddress = titleServers[i].address;
			char *pPort = V_stristr( pAddress, ":" );
			*pPort = '\0';
			pPort++;
			WriteToConfig( "\nServer\n" );	
			WriteToConfig( "{\n" );	
			WriteToConfig( "\t%-24s %d\n", "Id", titleServers[i].nPort );	
			WriteToConfig( "\t%-24s %s\n", "Service", pServiceString );	
			WriteToConfig( "\t%-24s { InterfaceId %d Ip %s Port %s }\n", "Address", nInterfaceId, pAddress, pPort );	
			WriteToConfig( "\t%-24s %s\n", "Protocol", pProtocolString );	
			WriteToConfig( "}\n" );
		}
		
		CloseOutputConfig();

		if ( !g_bSpewOnly )
		{
			Msg( "MasterServers: %d\n", masterServers.Count() );
			Msg( "TitleServers: %d\n", titleServers.Count() );
			Msg( "Finished.\n\n" );
		}
	}

	return true;
}

bool MakeXLSPFiles( const char *pCenterName )
{
	if ( !g_bSpewOnly )
	{
		Msg( "\nMaking XLSP Files....\n" );
	}

	char exeName[MAX_PATH];
	if ( !::GetModuleFileName( ( HINSTANCE )GetModuleHandle( NULL ), exeName, sizeof( exeName ) ) )
	{
		Error( "MakeXLSPFiles: Failed to get module name" );
		return false;
	}
	V_StripFilename( exeName );
	V_strncat( exeName, "\\..\\", sizeof( exeName ) );

	char szResolvedConfigName[MAX_PATH];
	V_snprintf( szResolvedConfigName, sizeof( szResolvedConfigName ), XLSP_CONFIG_FILE, pCenterName );

	char szConfig[MAX_PATH];
	V_ComposeFileName( exeName, szResolvedConfigName, szConfig, sizeof( szConfig ) );

	CUtlBuffer xlspBuffer;
	if ( !ReadFileToBuffer( szConfig, xlspBuffer, true ) )
	{
		Error( "XLSPMaster: Failed to load XLSP Configuration '%s'", szConfig );
		return false;
	}

	KeyValues *pKV = new KeyValues( "XLSPTitleServers" );
	if ( !pKV->LoadFromBuffer( "XLSPTitleServers", xlspBuffer ) )
	{
		Error( "XLSPMaster: Failed to unserialize XLSP Configuration '%s'", szConfig );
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
		Error( "XLSPMaster: Missing key '%s' in XLSP Configuration '%s'", "SecureGateway_<xxx>", szConfig );
	}

	// iterate all SGs
	for ( int i = 0; i < sgList.Count(); i++ )
	{
		MakeSecureGatewayConfig( sgList[i] );
	}

	pKV->deleteThis();
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Usage
//-----------------------------------------------------------------------------
void Usage( void )
{
	Msg( "usage: xlspmakefiles <DataCenterName> [options]\n" );
	Msg( "options:\n" );
	Msg( "-debug    Spew only, don't write files\n" );

	exit( -1 );
}

//-----------------------------------------------------------------------------
//	main
//
//-----------------------------------------------------------------------------
int main( int argc, char* argv[] )
{
	CommandLine()->CreateCmdLine( argc, argv );

	g_bSpewOnly = CommandLine()->FindParm( "-d" ) || CommandLine()->FindParm( "-debug" );

	if ( !g_bSpewOnly )
	{
		Msg( "\nXLSPMakeFiles - Valve XLSP Make Files ( Build: %s %s )\n", __DATE__, __TIME__ );
		Msg( "( C ) Copyright 1996-2008, Valve Corporation, All rights reserved.\n\n" );
	}

	if ( CommandLine()->ParmCount() < 2 || CommandLine()->FindParm( "?" ) || CommandLine()->FindParm( "-h" ) || CommandLine()->FindParm( "-help" ) )
	{
		Usage();
	}

	NET_Init();
	MakeXLSPFiles( argv[1] );

	return 0;
}