//====== Copyright � 1996-2004, Valve Corporation, All rights reserved. =======
//
// Defines enumerations used by DMEChannel and using classes
//
//=============================================================================

#ifndef DMECHANNELENUMS_H
#define DMECHANNELENUMS_H
#ifdef _WIN32
#pragma once
#endif

//-----------------------------------------------------------------------------
// different channel modes of operation
//-----------------------------------------------------------------------------
enum ChannelMode_t
{
	CM_OFF,
	CM_PASS,
	CM_RECORD,
	CM_PLAY,
};

enum PlayMode_t
{
	PM_HOLD,
	PM_LOOP,
};

enum RecordOperationType_t
{
	RECORD_OPERATION_INVALID,
	RECORD_OPERATION_ATTRIBUTE,
	RECORD_OPERATION_REVEAL,
	RECORD_OPERATION_PROCEDURAL,
	RECORD_OPERATION_PASTE,
	RECORD_OPERATION_PASTE_REVERSE,
	RECORD_OPERATION_BLEND,


};

#endif // DMECHANNELENUMS_H