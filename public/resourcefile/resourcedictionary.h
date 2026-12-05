//===== Copyright c 1996-2008, Valve Corporation, All rights reserved. ======//
//
// Purpose: Describes our resource format. Resource files consist of two files:
// The first is a resource descriptor file containing various blocks of
// arbitrary data, including a resource dictionary describing raw data which
// is stored in a second, parallel file.
//
// $NoKeywords: $
//===========================================================================//

#ifndef RESOURCEDICTIONARY_H
#define RESOURCEDICTIONARY_H
#pragma once

#include "resourcefile/resourcefile.h"



//-----------------------------------------------------------------------------
// Compression type
//-----------------------------------------------------------------------------
enum ResourceCompressionType_t
{
	RESOURCE_COMPRESSION_NONE = 0,
//	RESOURCE_COMPRESSION_ZIP,
};

//-----------------------------------------------------------------------------
// A resource dictionary
//-----------------------------------------------------------------------------
enum ResourceDictionaryVersion_t
{
	RESOURCE_DICT_VERSION = 1,
};

struct ResourceDictionary_t
{
	uint16 m_nVersion;				// see ResourceDictionaryVersion_t
	uint16 m_nCompressionType;		// See ResourceCompressionType_t, describes the compression type if the entire data file is compressed
	uint32 m_nUncompressedLength;	// Number of uncompressed bytes (assumes the uncompressed data file is <4G)
	uint32 m_nPageSize;				// If paging is used, what's the page size? 0 == no paging
};


//-----------------------------------------------------------------------------
// A resource id
//-----------------------------------------------------------------------------
typedef uint32 ResourceId_t;


//-----------------------------------------------------------------------------
// Resource types
//-----------------------------------------------------------------------------
enum ResourceType_t
{
	RESOURCE_TYPE_NONE = 0,
	RESOURCE_TYPE_STRING,
	RESOURCE_TYPE_TEXTURE,
	RESOURCE_TYPE_MATERIAL,
	RESOURCE_TYPE_SHADER,
	RESOURCE_TYPE_STATIC_PROP,
	RESOURCE_TYPE_WORLD,
};


//-----------------------------------------------------------------------------
// Locations where we need to fix up resource references
//-----------------------------------------------------------------------------
struct ResourceReferenceInfo_t
{
	uint32 m_nOffset;	// relative to the start location of the resource, requires individual resources are <
};


//-----------------------------------------------------------------------------
// Info for a particular resource
//-----------------------------------------------------------------------------
struct ResourceInfo_t
{
	ResourceId_t m_nResourceId;
};


//-----------------------------------------------------------------------------
// A resource group. All resources in the group share these properties in common
//-----------------------------------------------------------------------------
struct ResourceGroup_t
{
	uint32 m_nResourceType;			// See ResourceType_t
	uint16 m_nVersion;				// A type-dependent version
	uint16 m_nCompressionType;		// See ResourceCompressionType_t, describes a compression type for all resources in the group
	uint32 m_nFlags;				// Flags used by the async file system etc to 
};

#endif // RESOURCEDICTIONARY_H
