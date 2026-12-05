//========= Copyright Valve Corporation, All rights reserved. ============//
//
// This isn't a true Valve app system, it needs to be local to each DLL/EXE
// but it needs to be g_pFbx->Init() & g_pFbx->Shutdown()
//
//=============================================================================


// Valve includes
#include "fbxsystem/ifbxsystem.h"


// Local includes
#include "fbxsystem.h"


// Last include
#include "tier0/memdbgon.h"


//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
IFbxSystem *g_pFbx = 0;
CFbxSystem s_fbxSystem;


//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
void InitFbx()
{
	s_fbxSystem.Init();
}


//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
void ShutdownFbx()
{
	s_fbxSystem.Shutdown();
}


//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
CFbxSystem::CFbxSystem()
: m_pFbxManager( NULL )
{
}


//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
CFbxSystem::~CFbxSystem()
{
}


//-----------------------------------------------------------------------------
// Initialize the FBX SDK, hook up the pointer, FBX is started up on first use
// via CFbxSystem::GetFbxManager
//-----------------------------------------------------------------------------
InitReturnVal_t CFbxSystem::Init()
{
	g_pFbx = &s_fbxSystem;

	return INIT_OK;
}


//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
void CFbxSystem::Shutdown()
{
	if ( m_pFbxManager )
	{
		m_pFbxManager->Destroy();
		m_pFbxManager = NULL;
	}

	g_pFbx = NULL;
}


//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
FbxManager *CFbxSystem::GetFbxManager()
{
	if ( m_pFbxManager )
		return m_pFbxManager;

	m_pFbxManager = FbxManager::Create();
	if ( m_pFbxManager )
	{
		FbxIOSettings *pFbxIOSettings = FbxIOSettings::Create( m_pFbxManager, IOSROOT );
		if ( !pFbxIOSettings )
		{
			m_pFbxManager->Destroy();
			m_pFbxManager = NULL;
			Error( "Error! Cannot create FbxIOSettings\n" );
		}

		// TODO: This can be slow... and currently no FBX plug-ins exist (must be looking at all files to see if they are plug-ins)
		// TODO: Do we need FBX plug-ins? - sApplicationPath will be d:/dev/main/game/bin, for example (wherever studiomdl.exe is)
		// TODO: If we need plug-ins in the future, then we should put them in a specific directory under game/bin maybe?
		/*
		const FbxString sApplicationPath = FbxGetApplicationDirectory();
		pFbxManager->LoadPluginsDirectory( sApplicationPath.Buffer() );
		*/
	}
	else
	{
		Error( "Error! Cannot create FbxManager\n" );
	}

	return m_pFbxManager;
}
