//========= Copyright Valve Corporation, All rights reserved. ============//
//
//=============================================================================


#ifndef IFBXSYSTEM_H
#define IFBXSYSTEM_H


#if COMPILER_MSVC
#pragma once
#endif


// FBX includes
#include <fbxsdk.h>


// Valve includes
#include "appframework/iappsystem.h"
#include "tier0/dbg.h"


//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
void InitFbx();
void ShutdownFbx();


//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
abstract_class IFbxSystem : public IAppSystem
{
public:
	virtual InitReturnVal_t Init() = 0;
	virtual void Shutdown() = 0;
	virtual FbxManager *GetFbxManager() = 0;

};


//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
extern IFbxSystem *g_pFbx;


#endif // IFBXSYSTEM_H