#include "tier0/platform.h"
#ifdef WIN32
#include <winsock2.h>
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <richedit.h>
#include <direct.h>
#include <io.h>
#endif

#ifdef LINUX
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#endif

#include <stdio.h>
#include <stdarg.h>
#include <time.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "icommandline.h"
#include "strtools.h"
#include "utlbuffer.h"
#include "utlstring.h"
#include "utlmap.h"
#include "fmtstr.h"
#include "checksum_crc.h"
#include "info_key.h"
#include "proto_oob.h"
#include "keyvalues.h"
#include "bitbuf.h"

#ifndef MAXHOSTNAMELEN
#define MAXHOSTNAMELEN 256
#endif

#ifndef INVALID_SOCKET
#define INVALID_SOCKET (-1)
#endif

#ifndef SOCKET_ERROR
#define SOCKET_ERROR (-1)
#endif

#define MAX_SINFO 2048

typedef struct sockaddr_in	address_t;

#ifdef _WIN32 
typedef int socklen_t;
#endif

fd_set			g_fdset;				// Master server file descriptor set.
int				g_net_socket;			// Master server socket
int				g_net_hostport;			// Port # this master is listening on
address_t		g_packet_from;			// Address of message we just received
int				g_packet_length;		// Amount of data we received
int				g_curtime;
CUtlString		g_strLocalIPAddress;	// Can be provided on cmd line if on dual nic machine
bool			g_bPureUDP;
char			g_Outgoing[1400];		// Outgoing buffer, limit to max UDP size
byte			g_Incoming[65536];		// Incoming data
int				g_msg_readcount;		// # of bytes of message we have parsed

#ifdef LINUX

#define closesocket(sock) close(sock)

typedef const struct sockaddr *LPSOCKADDR;
typedef int SOCKET;

struct WSABUF
{
	int len;
	char *buf;
};

extern int errno;
int WSAGetLastError()
{
	return errno;
}

int WSASendTo( int sock, WSABUF *buffers, int numBuffers, DWORD *nSent, int flags, LPSOCKADDR pTo, int iToLen, void *ignore1, void *ignore2) 
{
	int buflen = 0;
	for (int i = 0; i < numBuffers; i++)
	{
		buflen += buffers[i].len;	
	}
	char *buf = new char[buflen];
	int pos = 0;
	for (int i = 0; i < numBuffers; i++)
	{
		memcpy(buf+pos, buffers[i].buf, buffers[i].len);
		pos += buffers[i].len;
	}

	int result = 0;
	ssize_t nBytesSent = sendto(sock, buf, buflen, flags, pTo, iToLen);
	if (nBytesSent < 0)
	{
		result = -1;
	}
	delete [] buf;
	return result;
}

#endif

char *Sys_AdrToString( address_t *pAddress, char *pString, int nStringSize )
{
#ifdef WIN32
	V_snprintf( pString, nStringSize, "%i.%i.%i.%i:%i",
		pAddress->sin_addr.S_un.S_un_b.s_b1,
		pAddress->sin_addr.S_un.S_un_b.s_b2,
		pAddress->sin_addr.S_un.S_un_b.s_b3,
		pAddress->sin_addr.S_un.S_un_b.s_b4,
		ntohs( pAddress->sin_port ) );
#elif LINUX
	V_snprintf( pString, nStringSize, "%s:%i",
		inet_ntoa(pAddress->sin_addr), ntohs( pAddress->sin_port ) );
#endif

	return pString;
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

	if ( copy[0] >= '1' && copy[0] <= '9' )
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

void NET_Init()
{
#ifdef WIN32
	WSADATA wsaData; 
	WORD wVersionRequested = MAKEWORD( 2, 0 ); 
	int err = WSAStartup( wVersionRequested, &wsaData ); 
	if ( err != 0 )
	{
		Error( "NET_Init: socket: %s %i", strerror( err ), err );
		return;
	}
#else
	int err;
#endif

	// open the socket
	g_net_socket = socket( PF_INET, SOCK_DGRAM, IPPROTO_UDP );
	if ( g_net_socket == INVALID_SOCKET )
	{
		err = WSAGetLastError();
		Error( "NET_Init: socket: %s %i", strerror( err ), err );
		
	}

	address_t address;
	address.sin_family = AF_INET;
	address.sin_addr.s_addr = INADDR_ANY;
	address.sin_port = htons( ( unsigned short )g_net_hostport );
	if ( bind( g_net_socket, ( LPSOCKADDR )&address, sizeof( address ) ) == SOCKET_ERROR )
	{
		err = WSAGetLastError();
		Error( "NET_Init: bind to %i failed: %s %i", g_net_hostport, strerror( errno ), err );
	}
}

void NET_Shutdown()
{
	if ( g_net_socket )
	{
		closesocket ( g_net_socket );
	}
}

void Sys_SendPacket( address_t *to, byte *data, int len )
{
	int ret;

	DWORD nSend = 0;
	WSABUF buffers[2];
	int numBuffers;

	if ( g_bPureUDP )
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

	ret = WSASendTo( g_net_socket, buffers, numBuffers, &nSend, 0, ( LPSOCKADDR )to, sizeof( *to ), NULL, NULL );
	if ( ret == SOCKET_ERROR )
	{
		errno = WSAGetLastError();
		Msg( "ERROR: Sys_SendPacket: ( %i ) %s\r\n", errno, strerror( errno ) );
	}
}

bool Sys_GetPacket( unsigned int timeout )
{
	unsigned long startTime = Plat_MSTime();
	
	g_msg_readcount = 0;

	while ( 1 )
	{
		if ( Plat_MSTime() - startTime >= timeout )
		{
			break;
		}

		FD_ZERO( &g_fdset );
		FD_SET( (SOCKET)g_net_socket, &g_fdset );

		struct timeval tv;
		tv.tv_sec = 0;
		tv.tv_usec = 10000;
		if ( select( 0, &g_fdset, NULL, NULL, &tv ) == SOCKET_ERROR )
		{
			continue;
		}

		if ( !FD_ISSET( g_net_socket, &g_fdset ) )
		{
			continue;
		}

		socklen_t fromlen = sizeof( g_packet_from );
		g_packet_length = recvfrom ( g_net_socket, ( char * )g_Incoming, sizeof( g_Incoming ), 0, (struct sockaddr *)&g_packet_from, &fromlen );
		if ( g_packet_length == -1 )
		{
			int err = WSAGetLastError();
			Msg( "ERROR: GetPacketCommand: %s\n", strerror( err ) );
			return false;
		}
		g_Incoming[g_packet_length] = 0;

		if ( !g_bPureUDP )
		{
			g_msg_readcount = 2;
		}

		return true;
	}

	// no data, timeout
	return false;
}

static int s_count = 0;
bool MasterPing( address_t *pMasterAdr, bool bStressTest )
{
	char szAddress[64];
	Sys_AdrToString( pMasterAdr, szAddress, sizeof( szAddress ) );

	bf_write outbuf( "Ping", g_Outgoing, sizeof( g_Outgoing ) );

	outbuf.WriteByte( A2A_PING );
	outbuf.WriteByte( '\n' );
	outbuf.WriteLong( 0 );

	// request ping
	Sys_SendPacket( pMasterAdr, (unsigned char *)g_Outgoing, outbuf.GetNumBytesWritten() );

	if ( bStressTest )
	{
		if ( !( ++s_count % 1000 ) )
		{
			Msg( "%d pings at %f\n", s_count, Plat_FloatTime() );
		}
		return true;
	}

	// wait for reply
	if ( !Sys_GetPacket( 3000 ) )
	{
		Msg( "No response from Master: %s\n", szAddress );
		return false;
	}

	bf_read inbuf( g_Incoming, sizeof( g_Incoming ) );
	if ( !g_bPureUDP )
	{
		// skip past VDP protocol
		inbuf.ReadByte();
		inbuf.ReadByte();
	}

	int oobId = inbuf.ReadLong();
	if ( oobId != 0xFFFFFFFF )
	{
		Msg( "Unexpected repsonse from Master: %s\n", szAddress );
	}	

	unsigned char commandByte = inbuf.ReadByte();
	if ( commandByte != A2A_ACK )
	{
		Msg( "Unexpected repsonse '%c' from Master: %s\n", commandByte, szAddress );
	}
	
	Msg( "Ping ACK received from Master %s\n", szAddress );

	return true;
}

bool MasterList( address_t *pMasterAdr, bool bStressTest )
{
	int startID = 0;

	bool bPrintDetails = CommandLine()->CheckParm( "-details" ) || CommandLine()->CheckParm( "-d" );
	bool bEmpty = CommandLine()->CheckParm( "-empty" ) || CommandLine()->CheckParm( "-e" );
	bool bFull = CommandLine()->CheckParm( "-full" ) || CommandLine()->CheckParm( "-f" );
	bool bTotals = CommandLine()->CheckParm( "-totals" ) || CommandLine()->CheckParm( "-t" );

	// alternate protocol, requesting details requires parsing out info
	bool bDetails = bPrintDetails || bTotals;

	int nHumans = 0;
	int	nBots = 0;
	int nServers = 0;

	while ( 1 )
	{
		char szAddress[64];
		Sys_AdrToString( pMasterAdr, szAddress, sizeof( szAddress ) );

		bf_write outbuf( "RequestBatch", g_Outgoing, sizeof( g_Outgoing ) );

		outbuf.WriteByte( A2M_GET_SERVERS_BATCH2 );
		outbuf.WriteByte( '\n' );

		outbuf.WriteLong( ( bDetails ? ( 1<<31 ) : 0 ) | startID );	// start id with full info request
		outbuf.WriteLong( 0 );						// challenge

		// build list criteria
		char info[MAX_SINFO];
		info[0] = '\0';
		
		if ( bTotals )
		{
		}
		else if ( bEmpty )
		{
			Info_SetValueForKey( info, "empty", "1", MAX_SINFO );
			Info_SetValueForKey( info, "private", "L4D360-rc3", MAX_SINFO );	
		}
		else if ( bFull )
		{
			Info_SetValueForKey( info, "full", "1", MAX_SINFO );
			Info_SetValueForKey( info, "private", "L4D360-rc3", MAX_SINFO );	
		}	
	
		outbuf.WriteString( info );
		outbuf.WriteByte( '\n' );

		// request list
		Sys_SendPacket( pMasterAdr, (unsigned char *)g_Outgoing, outbuf.GetNumBytesWritten() );

		if ( bStressTest )
		{
			if ( !( ++s_count % 1000 ) )
			{
				Msg( "%d list req at %f\n", s_count, Plat_FloatTime() );
			}
			return true;
		}

		if ( !bTotals )
		{
			Msg( "\nServers: (startID:%d)\n", startID );
		}
		else
		{
			Msg( "Servers: %4d Humans: %4d Bots: %4d\n", nServers, nHumans, nBots );
		}

		// wait for reply
		if ( !Sys_GetPacket( 3000 ) )
		{
			Msg( "No response from Master: %s\n", szAddress );
			return false;
		}

		bf_read inbuf( g_Incoming, sizeof( g_Incoming ) );
		if ( !g_bPureUDP )
		{
			// skip past VDP protocol
			inbuf.ReadByte();
			inbuf.ReadByte();
		}

		int oobId = inbuf.ReadLong();
		if ( oobId != 0xFFFFFFFF )
		{
			Msg( "Unexpected repsonse from Master: %s\n", szAddress );
		}	

		unsigned char commandByte = inbuf.ReadByte();
		if ( commandByte != M2A_SERVER_BATCH )
		{
			Msg( "Unexpected repsonse '%c' from Master: %s\n", commandByte, szAddress );
		}
		
		// skip past \n
		inbuf.ReadByte();

		int nextID = inbuf.ReadLong();

		// skip past challenge
		inbuf.ReadLong();

		// first SG
		inbuf.ReadString( info, sizeof( info ), true );
		if ( !info[0] )
		{
			return true;
		}

		while ( 1 )
		{
			unsigned short nPort = inbuf.ReadWord();
			if ( !nPort )
			{
				// end of list
				break;
			}
			if ( nPort == 0xFFFF )
			{
				// end of current ports, seperator to new SG
				inbuf.ReadString( info, sizeof( info ), true );
				continue;
			}

			if ( bPrintDetails || !bTotals )
			{
				Msg( "%s:%d\n", info, nPort );
			}

			if ( bDetails )
			{
				char szServerInfo[MAX_SINFO];
				inbuf.ReadString( szServerInfo, sizeof( szServerInfo ), false );
				if ( bPrintDetails )
				{
					Msg( "%s\n", szServerInfo );
				}
				if ( bTotals )
				{
					// parse out details
					const char *pPlayers = Info_ValueForKey( szServerInfo, "players" );
					const char *pBots = Info_ValueForKey( szServerInfo, "bots" );
					nHumans += atoi( pPlayers ) - atoi( pBots );
					nBots += atoi( pBots );

					nServers++;
				}
			}
		}

		if ( !bDetails )
		{
			// mimics game code, which only gets one packet worth
			break;
		}

		startID = nextID & ~( 1<<31 );
		if ( !startID )
		{
			// end of list
			break;
		}
	}

	if ( bTotals )
	{
		float humansPerServer = nServers ? (float)nHumans/(float)nServers : 0;
		Msg( "%.2f Humans/Server\n", humansPerServer );
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Usage
//-----------------------------------------------------------------------------
void Usage( void )
{
	Msg( "usage: xlspmastertest <masterserver> [options]\n" );
	Msg( "options:\n" );
	Msg( "-ping          Ping Mode. Default\n" );
	Msg( "-list          List Mode.\n" );
	Msg( "  -totals        Summary of players.\n" );
	Msg( "  -empty         Empty servers only.\n" );
	Msg( "  -full          Full servers only.\n" );
	Msg( "  -details       Details. Spews info string\n" );
	Msg( "-udp           Send/Receive using UDP and not VDP. Debug compile only.\n" );
	Msg( "-stresstest    Infinite stress testing. Outgoing packets only.\n" );

	exit( -1 );
}

//-----------------------------------------------------------------------------
//	main
//
//-----------------------------------------------------------------------------
int main( int argc, char* argv[] )
{
	CommandLine()->CreateCmdLine( argc, argv );

	Msg( "\nXLSPMasterTest - Valve XLSP Master Test ( Build: %s %s )\n", __DATE__, __TIME__ );
	Msg( "( C ) Copyright 1996-2008, Valve Corporation, All rights reserved.\n\n" );

	if ( argc < 2 || CommandLine()->FindParm( "?" ) || CommandLine()->FindParm( "-h" ) || CommandLine()->FindParm( "-help" ) )
	{
		Usage();
	}

	// testing only, the expected default is for the master to be running behind XLSP, which sends VDP (UDP mangled) packets.
	g_bPureUDP = CommandLine()->CheckParm( "-udp" ) != 0;

	NET_Init();
	
	char addressString[128];
	const char *pColon = V_stristr( argv[1], ":" );
	if ( !pColon )
	{
		V_snprintf( addressString, sizeof( addressString ), "%s:%d", argv[1], PORT_MASTER );
	}
	else
	{
		V_strncpy( addressString, argv[1], sizeof( addressString ) );
	}

	address_t masterAdr;
	if ( !NET_StringToSockaddr( addressString, (sockaddr*)&masterAdr ) )
	{
		Msg( "Failed to resolve: %s\n", addressString );
		return false;
	}

	char szAddress[64];
	Sys_AdrToString( &masterAdr, szAddress, sizeof( szAddress ) );
	Msg( "Master Address: %s\n", szAddress );

	bool bStressTest = ( CommandLine()->CheckParm( "-stresstest" ) != NULL );
	do 
	{
		// default is to ping
		if ( CommandLine()->CheckParm( "-list" ) || CommandLine()->CheckParm( "-l" ) )
		{
			MasterList( &masterAdr, bStressTest );
		}
		else
		{
			MasterPing( &masterAdr, bStressTest );
		}
#ifdef _WIN32
		Sleep ( 1 );
#elif _LINUX
		usleep( 1 );
#endif
	}
	while ( bStressTest );

	NET_Shutdown();

	return 0;
}
