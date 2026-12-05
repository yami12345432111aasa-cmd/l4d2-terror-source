//========= Copyright � 1996-2008, Valve Corporation, All rights reserved. ============//
//
// Purpose: Tools for grabbing/dumping the stack at runtime
//
// $NoKeywords: $
//=============================================================================//

#ifndef TIER0_STACKTOOLS_H
#define TIER0_STACKTOOLS_H

#ifdef _WIN32
#pragma once
#endif

#if (defined( WIN32 ) || defined( _X360 )) && !defined( STEAM ) && !defined( _CERT )
//#	define ENABLE_RUNTIME_STACK_TRANSLATION //uncomment to enable runtime stack translation tools. All of which use on-demand loading of necessary dll's and pdb's
#endif

#if defined ENABLE_RUNTIME_STACK_TRANSLATION
#	include <map> //needed for CCallStackStatsGatherer
#	include <vector>
#endif

//-----------------------------------------------------------------------------
// dll export stuff stolen from dbg.h
//-----------------------------------------------------------------------------
#ifndef STATIC_TIER0
#	ifdef TIER0_DLL_EXPORT
#		define STACKTOOLS_INTERFACE DLL_EXPORT
#		define STACKTOOLS_OVERLOAD DLL_GLOBAL_EXPORT
#	else
#		define STACKTOOLS_INTERFACE DLL_IMPORT
#		define STACKTOOLS_OVERLOAD DLL_GLOBAL_IMPORT
#	endif
#else // BUILD_AS_DLL
#	define STACKTOOLS_INTERFACE extern
#	define STACKTOOLS_OVERLOAD
#endif // BUILD_AS_DLL



STACKTOOLS_INTERFACE int GetCallStack( void **pReturnAddressesOut, int iArrayCount, int iSkipCount );

//ONLY WORKS IF THE CRAWLED PORTION OF THE STACK DISABLES FRAME POINTER OMISSION (/Oy-)  "vpc /nofpo"
STACKTOOLS_INTERFACE int GetCallStack_Fast( void **pReturnAddressesOut, int iArrayCount, int iSkipCount );

//where we'll find our PDB's for win32.
STACKTOOLS_INTERFACE void SetStackTranslationSymbolSearchPath( const char *szSemicolonSeparatedList = NULL );
STACKTOOLS_INTERFACE void StackToolsNotify_LoadedLibrary( const char *szLibName );

//maximum output sample "tier0.dll!TranslateStackInfo - u:\Dev\L4D\src\tier0\stacktools.cpp(162) + 4 bytes"
enum TranslateStackInfo_StyleFlags_t
{
	TSISTYLEFLAG_NONE = 0,
	TSISTYLEFLAG_MODULENAME = (1<<0), //start with module			Sample: "tier0.dll!"
	TSISTYLEFLAG_SYMBOLNAME = (1<<1), //include the symbol name		Sample: "TranslateStackInfo"
	TSISTYLEFLAG_FULLPATH = (1<<2), //include full path				Sample: "u:\Dev\L4D\src\tier0\stacktools.cpp"
	TSISTYLEFLAG_SHORTPATH = (1<<3), //only include 2 directories	Sample: "\src\tier0\stacktools.cpp"
	TSISTYLEFLAG_LINE = (1<<4), //file line number					Sample: "(162)"
	TSISTYLEFLAG_LINEANDOFFSET = (1<<5), //file line + offset		Sample: "(162) + 4 bytes"
	TSISTYLEFLAG_LAST = TSISTYLEFLAG_LINEANDOFFSET,
	TSISTYLEFLAG_DEFAULT = (TSISTYLEFLAG_MODULENAME | TSISTYLEFLAG_SYMBOLNAME | TSISTYLEFLAG_FULLPATH | TSISTYLEFLAG_LINEANDOFFSET), //produces sample above
};

//Generates a formatted list of function information, returns number of translated entries
//On 360 this generates a string that can be decoded by VXConsole in print functions. Optimal path for translation because it's one way. Other paths require multiple transactions.
STACKTOOLS_INTERFACE int TranslateStackInfo( const void * const *pCallStack, int iCallStackCount, tchar *szOutput, int iOutBufferSize, const tchar *szEntrySeparator, TranslateStackInfo_StyleFlags_t style = TSISTYLEFLAG_DEFAULT );

STACKTOOLS_INTERFACE void PreloadStackInformation( void * const *pAddresses, int iAddressCount ); //caches data and reduces communication with VXConsole to speed up 360 decoding when using any of the Get***FromAddress() functions. Nop on PC.
STACKTOOLS_INTERFACE bool GetFileAndLineFromAddress( const void *pAddress, tchar *pFileNameOut, int iMaxFileNameLength, uint32 &iLineNumberOut, uint32 *pDisplacementOut = NULL );
STACKTOOLS_INTERFACE bool GetSymbolNameFromAddress( const void *pAddress, tchar *pSymbolNameOut, int iMaxSymbolNameLength, uint64 *pDisplacementOut = NULL );
STACKTOOLS_INTERFACE bool GetModuleNameFromAddress( const void *pAddress, tchar *pModuleNameOut, int iMaxModuleNameLength );


//Designed to be called by an instance of CCallStackStatsGatherer to dump it's data
STACKTOOLS_INTERFACE bool _CCallStackStatsGatherer_Internal_DumpStatsToFile( const char *szFileName, size_t CapturedCallStackLength, size_t iEntrySizeWithCallStack, size_t iEntryCount, void *pEntries, const char *szStructDescriptor, bool bAllowMemoryAllocations );

#ifdef ENABLE_RUNTIME_STACK_TRANSLATION

template <class STATSTRUCT, size_t CAPTUREDCALLSTACKLENGTH, template <typename T> class TEMPLATIZEDMEMORYALLOCATOR = std::allocator>
class CCallStackStatsGatherer
{
public:
	STATSTRUCT &GetEntry( void * const CallStack[CAPTUREDCALLSTACKLENGTH] ) //get the entry using some callstack grabbed a while ago. Assumes ALL invalid entries have been nullified
	{
		return GetEntry( GetEntryIndex( CallStack ) );
	}

	STATSTRUCT &GetEntry( void * const CallStack[CAPTUREDCALLSTACKLENGTH], uint32 iValidEntries ) //same as above, but does the work of nullifying invalid entries
	{
		void *CleanedCallStack[CAPTUREDCALLSTACKLENGTH];
		size_t i;
		for( i = 0; i < CAPTUREDCALLSTACKLENGTH; ++i )
		{
			CleanedCallStack[i] = CallStack[i];
		}

		for( ; i < CAPTUREDCALLSTACKLENGTH; ++i )
		{
			CleanedCallStack[i] = NULL;
		}
		return GetEntry( GetEntryIndex( CleanedCallStack ) );
	}

	//get the entry for the caller's current call stack. FORCEINLINED to hopefully make the skip count more predictable
	//absolutely requires everything to be built with Frame Pointer Omission disabled across the whole program to work. "vpc /nofpo"
	FORCEINLINE STATSTRUCT &GetEntryForCurrentCallStack( uint32 iSkipCalls = 0 )
	{
		void *CallStack[CAPTUREDCALLSTACKLENGTH];
		int iValidEntries = GetCallStack_Fast( CallStack, CAPTUREDCALLSTACKLENGTH, iSkipCalls );
		for( int i = iValidEntries; i < CAPTUREDCALLSTACKLENGTH; ++i )
		{
			CallStack[i] = NULL;
		}
		return GetEntry( GetEntryIndex( CallStack ) );
	}

	//get the entry index for the caller's current call stack. FORCEINLINED to hopefully make the skip count more predictable
	//absolutely requires everything to be built with Frame Pointer Omission disabled across the whole program to work. "vpc /nofpo"
	FORCEINLINE uint32 GetEntryIndexForCurrentCallStack( uint32 iSkipCalls = 0 )
	{
		void *CallStack[CAPTUREDCALLSTACKLENGTH];
		int iValidEntries = GetCallStack_Fast( CallStack, CAPTUREDCALLSTACKLENGTH, iSkipCalls );
		for( int i = iValidEntries; i < CAPTUREDCALLSTACKLENGTH; ++i )
		{
			CallStack[i] = NULL;
		}
		return GetEntryIndex( CallStack );
	}

	STATSTRUCT &GetEntry( uint32 iIndex )
	{
		Assert( iIndex < m_StatEntries.size() );
		return m_StatEntries[iIndex].m_Stats;
	}

	uint32 GetEntryIndex( void * const CallStack[CAPTUREDCALLSTACKLENGTH] ) //index is unchanging, safe to keep and use later (designed for exactly that purpose)
	{
		std::pair<IndexMapIter_t, bool> indexMapIter;
		indexMapIter = m_IndexMap.insert( IndexMapEntry_t( IndexMapKey_t( CallStack ), StatIndex_t() ) );
		if( indexMapIter.first->second.m_Index == -1 )
		{
			indexMapIter.first->second.m_Index = m_StatEntries.size();

			m_StatEntries.push_back( StackAndStats_t() );

			for( size_t i = 0; i != CAPTUREDCALLSTACKLENGTH; ++i )
			{
				m_StatEntries[indexMapIter.first->second.m_Index].m_CallStack[i] = CallStack[i];
			}
		}

		return indexMapIter.first->second.m_Index;
	}

	typedef void *(&StackReference)[CAPTUREDCALLSTACKLENGTH];
	StackReference GetCallStackForIndex( uint32 iIndex )
	{
		return m_StatEntries[iIndex].m_CallStack;
	}

	void GetCallStackForIndex( uint32 iIndex, void *CallStackOut[CAPTUREDCALLSTACKLENGTH] )
	{
		for( size_t i = 0; i != CAPTUREDCALLSTACKLENGTH; ++i )
		{
			CallStackOut[i] = m_StatEntries[iIndex].m_CallStack[i];
		}
	}

	size_t NumEntries( void ) const
	{
		return m_StatEntries.size();
	}

	bool DumpToFile( const char *szFileName, const char *szStructDescriptor, bool bAllowMemoryAllocations = true )
	{
		return _CCallStackStatsGatherer_Internal_DumpStatsToFile( szFileName, CAPTUREDCALLSTACKLENGTH, sizeof StackAndStats_t, m_StatEntries.size(), &m_StatEntries[0], szStructDescriptor, bAllowMemoryAllocations );
	}

private:
#pragma pack(push)
#pragma pack(1)
	struct StackAndStats_t
	{
		void *m_CallStack[CAPTUREDCALLSTACKLENGTH];
		STATSTRUCT m_Stats;
	};
#pragma pack(pop)

	struct IndexMapKey_t
	{
		IndexMapKey_t( void * const CallStack[CAPTUREDCALLSTACKLENGTH] )
		{
			m_Hash = 0;
			for( int i = 0; i < CAPTUREDCALLSTACKLENGTH; ++i )
			{
				m_CallStack[i] = CallStack[i];
				m_Hash += (unsigned int)CallStack[i];
			}
		}
		bool operator<( const IndexMapKey_t &key ) const
		{
			if( m_Hash != key.m_Hash )
				return m_Hash < key.m_Hash;

			//only here if there's a hash match. Do a full check. Extremely likely to be the exact same call stack. But not 100% guaranteed.
			for( int i = 0; i < CAPTUREDCALLSTACKLENGTH; ++i )
			{
				if( m_CallStack[i] == key.m_CallStack[i] )
				{
					continue;
				}

				return m_CallStack[i] < key.m_CallStack[i];
			}

			return false; //exact same call stack
		}

		unsigned int m_Hash;
		void *m_CallStack[CAPTUREDCALLSTACKLENGTH];
	};

	struct StatIndex_t
	{
		StatIndex_t( void ) : m_Index((unsigned int)-1) {};
		unsigned int m_Index;
	};

	typedef std::vector<StackAndStats_t, TEMPLATIZEDMEMORYALLOCATOR<StackAndStats_t> > StatVector_t;
	typedef std::map< IndexMapKey_t, StatIndex_t, std::less<IndexMapKey_t>, TEMPLATIZEDMEMORYALLOCATOR<std::pair<const IndexMapKey_t, StatIndex_t> > > IndexMap_t;
	typedef typename IndexMap_t::iterator IndexMapIter_t;
	typedef typename IndexMap_t::value_type IndexMapEntry_t;

	StatVector_t m_StatEntries;
	IndexMap_t m_IndexMap;
};

#else

template<class _Ty> class CNullAllocator { CNullAllocator( void ) { } };

template <class STATSTRUCT, size_t CAPTUREDCALLSTACKLENGTH, template <typename T> class TEMPLATIZEDMEMORYALLOCATOR = CNullAllocator>
class CCallStackStatsGatherer
{
public:
	CCallStackStatsGatherer( void )
	{
		for( size_t i = 0; i != CAPTUREDCALLSTACKLENGTH; ++i )
			m_SingleCallStack[i] = NULL;
	}
	STATSTRUCT &GetEntry( void * const CallStack[CAPTUREDCALLSTACKLENGTH] ) { return m_SingleEntry; }
	STATSTRUCT &GetEntry( void * const CallStack[CAPTUREDCALLSTACKLENGTH], uint32 iValidEntries ) { return m_SingleEntry; }
	FORCEINLINE STATSTRUCT GetEntryForCurrentCallStack( uint32 iSkipCalls = 0 ) { return m_SingleEntry; }
	FORCEINLINE uint32 GetEntryIndexForCurrentCallStack( uint32 iSkipCalls = 0 ) { return 0; }
	STATSTRUCT &GetEntry( uint32 iIndex ) { return m_SingleEntry; }
	uint32 GetEntryIndex( void * const CallStack[CAPTUREDCALLSTACKLENGTH] ) { return 0; }
	typedef void *(&StackReference)[CAPTUREDCALLSTACKLENGTH];
	StackReference GetCallStackForIndex( uint32 iIndex ) { return m_SingleCallStack; }
	void GetCallStackForIndex( uint32 iIndex, void *CallStackOut[CAPTUREDCALLSTACKLENGTH] )
	{
		for( size_t i = 0; i != CAPTUREDCALLSTACKLENGTH; ++i )
			CallStackOut[i] = NULL;
	}
	size_t NumEntries( void ) const { return 1; }
	bool DumpToFile( const char *szFileName, const char *szStructDescriptor, bool bAllowMemoryAllocations = true ) { return false; }

private:
	STATSTRUCT m_SingleEntry; //the class is disabled, we'll always return this same struct
	void *m_SingleCallStack[CAPTUREDCALLSTACKLENGTH];
};

#endif



//Encodes data so that every byte's most significant bit is a 1. Ensuring no null terminators.
//This puts the encoded data in the 128-255 value range. Leaving all standard ascii characters for control.
//Returns string length (not including the written null terminator as is standard). 
//Or if the buffer is too small. Returns negative of necessary buffer size (including room needed for null terminator)
STACKTOOLS_INTERFACE int EncodeBinaryToString( const void *pToEncode, int iDataLength, char *pEncodeOut, int iEncodeBufferSize );

//Decodes a string produced by EncodeBinaryToString(). Safe to decode in place if you don't mind trashing your string, binary byte count always less than string byte count.
//Returns:
//	>= 0 is the decoded data size
//	INT_MIN (most negative value possible) indicates an improperly formatted string (not our data)
//	all other negative values are the negative of how much dest buffer size is necessary.
STACKTOOLS_INTERFACE int DecodeBinaryFromString( const char *pString, void *pDestBuffer, int iDestBufferSize, char **ppParseFinishOut = NULL );




// 360<->VXConsole specific communication definitions
#define XBX_CALLSTACKDECODEPREFIX ":CSDECODE["

enum StackTranslation_BinaryHandler_Command_t
{
	ST_BHC_LOADEDLIBARY,
	ST_BHC_GETTRANSLATIONINFO,
};

#pragma pack(push)
#pragma pack(1)
struct FullStackInfo_t
{
	const void *pAddress;
	char szModuleName[24];
	char szFileName[MAX_PATH/2];
	char szSymbol[64];
	uint32 iLine;
	uint32 iSymbolOffset;

};
#pragma pack(pop)

#endif //#ifndef TIER0_STACKTOOLS_H
