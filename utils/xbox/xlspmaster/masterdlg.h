#include "master.h"
#include "tier0/threadtools.h"
#include "tier1/utlstring.h" // utlbinaryblock
#include "tier1/mempool.h"
#include "mysql.h"

#define TIMERID_SERVICEMESSAGES	666
#define TIMERID_CONFIGPOLL		777
#define TIMERID_CONFIGRELOAD		888
#define MAX_INCOMING_UDP		4000

/*
Master server protocols
The first byte is the command code.
Followed by a \n, then any other parameters, each followed by a \n.
An empty parameter is acceptable.
*/

#define LAUNCHERONLY
#include "protocol.h"
#ifndef MAXHOSTNAMELEN
#define MAXHOSTNAMELEN 256
#endif

typedef struct sockaddr_in	address_t;

enum GameId_e
{
	E_GAME_UNKNOWN,
	E_GAME_L4D = 1,
};

// Tags a specific xlsp title server, used by the master server
// to provide routing for an xbox client as IPs are private and cannot
// pass across xslp boundary in any meaningful way.
struct xlspTitleServer_t
{
	char	SGName[64];
	int		nXLSPPort;
};

#define VALUE_LENGTH 64
struct string_criteria_t
{
	int		checksum;
	int		length;
	char	value[VALUE_LENGTH];
};

// MAX_CHALLENGES is made large to prevent a denial
//  of service attack that could cycle all of them
//  out before legitimate users connected
//-----------------------------------------------------------------------------
// Purpose: Define master server challenge response
//-----------------------------------------------------------------------------
struct challenge_t
{
	// Address where challenge value was sent to. 
	address_t    adr;       
	// To connect, adr IP address must respond with this #
	int			challenge; 
	// # is valid for only a short duration.
	int			time;      
};

//-----------------------------------------------------------------------------
// Purpose: Represents statistics for a mod
//-----------------------------------------------------------------------------
struct modsv_t
{
	// Next mod in chain
	modsv_t			*next;

	// Name of the mod
	char			gamedir[64];

	// Current number of players and servers
	int				ip_players;
	int				ip_servers;
	int				ip_bots;
	int				ip_bots_servers;
	int				lan_players;
	int				lan_servers;
	int				lan_bots;
	int				lan_bots_servers;
};

//-----------------------------------------------------------------------------
// Purpose: Represents a game server
//-----------------------------------------------------------------------------
struct sv_t
{
	// Next server in chain
	sv_t				*next;
	// IP address and port of the server
	address_t			address;
	int					hXLSPPort;

	int					islan;
	int					time;
	unsigned int		uniqueid;
	bool				bIsReserved;
	GameId_e			gameId;

	// Raw server info from heartbeat packet
	char				info[MAX_SINFO];
	int					info_length;

	// Queryable data
	int					players;
	int					maxPlayers;
	int					bots;
	string_criteria_t	gamedir;
	string_criteria_t	map;
	string_criteria_t	privateKey;
};

//-----------------------------------------------------------------------------
// Purpose: Allows user to restrict list of server IP addresses returned.
//-----------------------------------------------------------------------------
struct search_criteria_t
{
	search_criteria_t()
	{
		useempty = false;
		usefull = false;
		usemap = false;
		usegame = false;
		usePrivate = false;
	}

	int					useempty;
	int					usefull;

	int					usemap;
	string_criteria_t	map;

	int					usegame;
	string_criteria_t	gamedir;

	int					usePrivate;
	string_criteria_t	privateKey;
};

struct QueuedPacket_t
{
public:
	address_t		m_From;
	CUtlBinaryBlock m_Data;
private:
	DECLARE_FIXEDSIZE_ALLOCATOR_MT( QueuedPacket_t );
};

class CMasterThread : public CThread
{
public:
	CMasterThread();
	~CMasterThread();

	virtual bool Init( SOCKET socketReceive );
	virtual void Shutdown();
	virtual bool IsRunning() { return CThread::IsAlive(); }

	void GetQueuedPackets( CUtlVector< QueuedPacket_t * > &list );

private:
	// CThread Overrides
	virtual bool Start( unsigned int nBytesStack = 0 );
	virtual int Run();

	CUtlVector< QueuedPacket_t * > m_Packets;
	CThreadMutex	m_PacketsCS;
	SOCKET			m_ListenSocket;
	volatile bool	m_bThreadShouldExit;

	byte			m_IncomingData[ MAX_INCOMING_UDP ];
	fd_set			m_fdset;				// Master server file descriptor set.
};

class CReportingThread : public CThread
{
public:
	CReportingThread();
	~CReportingThread();

	virtual bool Init( char const *chFileName );
	virtual void Shutdown();
	virtual bool IsRunning() { return CThread::IsAlive(); }

	// Makes a copy of passed data to report
	void AddReportingData( KeyValues *pData );

private:
	// CThread Overrides
	virtual bool Start( unsigned int nBytesStack = 0 );
	virtual int Run();

	CUtlVector< KeyValues * > m_ReportData;
	CThreadMutex	m_CS;
	MYSQL			m_mysql;
	bool			m_bMySqlConnected;
	KeyValues		*m_pConfig;
	volatile bool	m_bThreadShouldExit;
};

class CKVCommand
{
public:
	int m_nCommand;
	int m_nVersion;
	int m_nHeader;
	int m_nReplyId;
	int m_nChallenge;
	int m_nExtra;
	int m_numBytes;
	KeyValues *m_pKV;
};

class CMasterDlg
{
public:
	CMasterDlg();
	~CMasterDlg();

	BOOL			DlgProc( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam );
	void			ServiceMessages( void );
	void			ConfigPoll();
	void			ConfigReload();

	CUtlMap< address_t, xlspTitleServer_t, int >	m_XLSPPortMapping;

private:
	int				VersionToInt( const char *pszVersion );
	bool			IsVersionLessThan( const char *pszUser, const char *pszServer );
	bool			IsVersionEqualTo( const char *pszStringA, const char *pszStringB );

	// Initialization and shutdown
	void			Master_Init( void );
	void			NET_Init( void );
	void			NET_GetLocalAddress( void );
	void			NET_Shutdown( void );
	bool			NET_StringToSockaddr( const char *s, struct sockaddr *sadr );
	bool			LoadPortMappings( void );

	// Logs
	void			CheckForNewLogFile( void );
	void			OpenNewLogFile( void );
	void			CloseLogFile( void );

	sv_t			*FindServerByAddress( address_t *adr );
	void			FreeServers( void );
	void			GenerateFakeServers( void );

	// Mod info
	modsv_t			*FindMod( const char *pszGameDir );
	int				HashMod( const char *pszGameDir );
	void			ComputeModStatistics( void );
	void			FreeMods( void );

	// Query Responses
	void			PacketCommand();
	void			Packet_GetChallenge( void );
	void			Packet_Heartbeat2( void );
	void			Packet_Shutdown( void );
	void			Packet_GetServersBatch2( void );
	void			Packet_KV_Cmd( void );
	void			Packet_Ping( void );
	void			Packet_BatchResponder( int truenextid, int challenge, search_criteria_t *criteria );

	// KV command processor
	void			KV_Cmd_X360_to_Master_1( CKVCommand &cmd );
	void			KV_Respond_Cmd( CKVCommand &cmd );

	inline bool		ServerMatchesCriteria( sv_t *server, search_criteria_t *criteria );

	void			RejectConnection( address_t *adr, const char *pszMessage );
	void			RequestRestart( address_t *adr );

	// Utils

	void			Sys_MessageBox( const char *pFormat, ... );
	void			Sys_Error( const char *pFormat, ... );
	void			Sys_Warning( const char *pFormat, ... );
	void			Sys_VPrintf( char *msg, ... );  // Print if we are showing traffic:  i.e. verbose
	void			Sys_Printf( char *msg, ... );   // Print message unconditionally
	bool			Sys_ParseCommandLineArg( const char *pKey, char *pValueBuff = NULL, int valueBuffSize = 0 );
	address_t		Sys_StringToAdr( const char *s );
	char			*Sys_AdrToString( address_t a, char *pString, int nStringSize );
	bool			Sys_CompareAdr( address_t a, address_t b );
	bool			Sys_CompareBaseAdr( address_t a, address_t b );

	unsigned char	Nibble( char c );
	void			HexConvert( char *pszInput, int nInputLength, unsigned char *pOutput );
	
	bool			MSG_ReadData( int nLength, void *nBuffer );
	char			*MSG_ReadString( void );
	unsigned char	MSG_ReadByte( void );
	unsigned short	MSG_ReadShort( void );
	unsigned int	MSG_ReadLong( void );

	void			Sys_SendPacket( address_t *to, byte *data, int len );

	float			GetOutBytesProcessed( void );
	int				GetInTransactions( void );
	float			GetBytesProcessed( void );	
	void			ResetProfilingTimer( void );
	void			ComputeStatistics( void );

	void			TimeoutServers( void );
	int				CheckChallenge( int challenge, address_t *adr );

	fd_set			m_fdset;				// Master server file descriptor set.
	int				m_net_socket;			// Master server socket
	int				m_net_hostport;			// Port # this master is listening on
	address_t		m_net_local_adr;		// IP address of this master
	address_t		m_packet_from;			// Address of message we just received
	int				m_packet_length;		// Amount of data we received

	int				m_curtime;

	CUtlString		m_strLocalIPAddress;	// Can be provided on cmd line if on dual nic machine
	
	// Server lists
	sv_t			*m_pGameServers[ SERVER_HASH_SIZE ];	// Game servers being tracked by this master.
	modsv_t			*m_pMods[ MOD_HASH_SIZE ];

	challenge_t		m_Challenges[256][MAX_CHALLENGES];	// to prevent spoofed IPs from connecting

	// Send/Receive buffers
	char			m_Reply[1400];					// Outgoing buffer, limit to max UDP size
	byte			m_PacketData[MAX_INCOMING_UDP];	// Incoming data
	int				m_msg_readcount;				// # of bytes of message we have parsed

	unsigned int	m_nUniqueID;			// Incrementing server ID counter for batch query
	
	// Profiling vars ( per cycle )
	float			m_fProfilingCycleTime;			// Time of each cycle ( e.g., 1 min ).
	double			m_fProfilingStartTime;			// Cycle Start time
	int				m_nInTransactions;				// # of requests we've parsed
	float			m_fBytesSent;					// # of outgoing bytes
	float			m_fBytesProcessed;				// # of incoming bytes

	// Log File
	FILE			*m_pLogfile;
	int				m_nCurrentDay;
	bool			m_bGenerateLogs;

	bool			m_bShowPackets;
	bool			m_bShowTraffic;
	bool			m_bReadyForService;
	bool			m_bPureUDP;
	
	bool			Startup( HWND hWnd );
	void			Shutdown( void );

	void			ListServers();
	void			ListPorts();
	void			ClearLogWindow( void );

	int				HashServer( address_t *address );

	char			m_szL4DVersion[32];

	int				m_nUsers;
	int				m_nServerCount;
	int				m_nBotCount;
	int				m_nLanServerCount;
	int				m_nLanUsers;
	int				m_nLanBotCount;
	int				m_nMaxSlots;
	int				m_nEmpty;

	HWND			m_hWnd;
	HWND			m_hLogWnd;

	UINT_PTR		m_ServiceMessagesTimer;

	CMasterThread	m_MasterThread;

	enum ReportingThreadType_t { THREAD_USERDATA, THREAD_USERVOTE, THREAD_COUNT };
	CReportingThread m_ReportingThreads[THREAD_COUNT];
};

extern CMasterDlg *g_pMaster;
