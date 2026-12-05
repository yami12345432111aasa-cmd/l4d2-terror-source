// master.h : main header file for the HLMASTER application

#include "tier0/platform.h"
#include <winsock2.h>
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdarg.h>
#include <time.h>
#include <richedit.h>
#include <direct.h>
#include <io.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "resource1.h"
#include "strtools.h"
#include "UtlBuffer.h"
#include "UtlString.h"
#include "UtlMap.h"
#include "utlrbtree.h"
#include "fmtstr.h"
#include "checksum_crc.h"
#include "info_key.h"
#include "proto_oob.h"
#include "KeyValues.h"

#define PEER_HEARTBEAT					1
#define PEER_SHUTDOWN					2
#define PEER_HEARTBEAT2					3

#define SERVER_HASH_SIZE				2019

#define MOD_HASH_SIZE					1	// supporting L4D only now

#define L4D_VERSION						"1.0.1.0"
#define MASTER_SERVER_PROTOCOL_VERSION	7

#define HEARTBEAT_TIMEOUT				15

#define	MAX_CHALLENGES					( 32 )		// 4K of challenges should be plenty
#define	SERVER_TIMEOUT					( 10*60 )   // Server's time out after this much time w/o a heartbeat
#define MIN_SERVER_TIMEOUT_INTERVAL		( 1*60 )	// Check timeout no faster than this

#define MAX_SINFO						2048

#define XLSP_CONFIG_FILE				"platform\\scripts\\XLSPTitleServers_%s.360.txt"

extern bool ReadFileToBuffer( const char *pSourceName, CUtlBuffer &buffer, bool bText );
extern bool MakeXLSPFiles();

extern HINSTANCE g_hInstance;
