// Copyright 2017-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "EntityObjectWithComponent.h"

class CEntityObjectWithStaticMeshComponent : public CEntityObject
{
	friend class TObjectClassDesc<CEntityObjectWithStaticMeshComponent>;

public:
	// CEntityObject
	virtual bool Init(CBaseObject* prev, const string& file) override;
	virtual bool CreateGameObject() override;
	virtual bool ConvertFromObject(CBaseObject* object) override;
	// ~CEntityObject

protected:
	string m_file;
};

/*!
* Class Description of Entity with a default component
*/
class CEntityWithStaticMeshComponentClassDesc : public TObjectClassDesc<CEntityObjectWithStaticMeshComponent>
{
public:
	ObjectType          GetObjectType() { return OBJTYPE_ENTITY; }
	const char*         ClassName() { return "EntityWithStaticMeshComponent"; }
	const char*         Category() { return "Static Mesh Entity"; }
	const char*         GetFileSpec() { return "*.cgf"; }
	virtual const char* GetDataFilesFilterString() override { return GetFileSpec(); }
};
