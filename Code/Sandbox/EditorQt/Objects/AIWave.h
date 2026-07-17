// Copyright 2009-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "EntityObject.h"
#include <Objects/ObjectClassDescFactory.h>

class CAIWaveObject : public CEntityObject
{
	friend class TObjectClassDesc<CAIWaveObject>;

public:
	virtual void InitVariables() {}

	void         SetName(const string& newName);

protected:
	//! Ctor must be protected.
	CAIWaveObject();

	void DeleteThis() { delete this; }
};

class CAIWaveObjectClassDesc : public TObjectClassDesc<CAIWaveObject>
{
public:
	ObjectType     GetObjectType()   { return OBJTYPE_ENTITY; }
	const char*    ClassName()       { return "Entity::AIWave"; }
	const char*    Category()        { return ""; }
};
