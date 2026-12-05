//============ Copyright (c) Valve Corporation, All rights reserved. ============

#ifndef IRENDERABLESYSTEM
#define IRENDERABLESYSTEM

#ifdef _WIN32
#pragma once
#endif

#include "appframework/iappsystem.h"

//---------------------------------------------------------------------------------------------------------------------------------------------------
// Forward declarations
//---------------------------------------------------------------------------------------------------------------------------------------------------
class IRenderable;

abstract_class IRenderableSystem : public IAppSystem
{
public:
	// If material cannot load, it will still return the error material. You can find out if you have that material by calling IMaterial2::IsErrorMaterial()
	virtual IRenderable *CreateRenderable( void ) = 0;
};

#endif // IRENDERABLESYSTEM
