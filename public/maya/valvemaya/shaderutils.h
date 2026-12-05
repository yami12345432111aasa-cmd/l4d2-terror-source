//============ Copyright (c) Valve Corporation, All rights reserved. ==========
//
//=============================================================================

#ifndef SHADERUTILS_H
#define SHADERUTILS_H


#if defined( _WIN32 )
#pragma once
#endif



// Maya includes
#include <maya/MDagPath.h>
#include <maya/MDGModifier.h>
#include <maya/MObject.h>


// Valve includes
#include "valveMaya/Undo.h"


//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
namespace ValveMaya
{
	MStatus ApplyDefaultShader( const MObject &geoObj );

	MStatus ApplyDefaultShader( const MDagPath &mDagPath );

	MStatus ApplyCompDefaultShader( const MObject &geoObj, MDGModifier *pmDGModifier = NULL );

}


#endif // SHADERUTILS_H
