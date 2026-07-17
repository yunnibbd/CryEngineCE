// Copyright 2004-2026 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "Objects/BaseObject.h"

#include <type_traits>

//! Typed object factory for incrementally replacing CObjectClassDesc's MFC
//! compatibility creator. The returned object starts with a zero reference count;
//! CObjectManager immediately adopts it in CBaseObjectPtr.
template<typename T>
// MFC-COMPAT: this is the single typed bridge derived from the legacy descriptor API.
class TObjectClassDesc : public CObjectClassDesc
{
public:
	static_assert(std::is_base_of<CBaseObject, T>::value, "T must derive from CBaseObject");

	static T* CreateInstance()
	{
		return new T();
	}

	CBaseObject* Create() override
	{
		return CreateInstance();
	}
};
