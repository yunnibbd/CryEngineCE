// Copyright 2017-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "EntityObject.h"
#include <Objects/ObjectClassDescFactory.h>

class CProximityTrigger : public CEntityObject
{
	friend class TObjectClassDesc<CProximityTrigger>;

public:
	CProximityTrigger();
	virtual void Display(CObjectRenderHelper& objRenderHelper) override;

protected:
	void DeleteThis() { delete this; }
};

class CProximityTriggerClassDesc : public TObjectClassDesc<CProximityTrigger>
{
public:
	ObjectType          GetObjectType()              { return OBJTYPE_ENTITY; }
	const char*         ClassName()                  { return "Entity::ProximityTrigger"; }
	const char*         Category()                   { return ""; }
	virtual const char* GetTextureIcon()             { return "%EDITOR%/ObjectIcons/proximitytrigger.bmp"; }
	virtual bool        IsCreatable() const override { return gEnv->pEntitySystem->GetClassRegistry()->FindClass("ProximityTrigger") != nullptr; }
};
