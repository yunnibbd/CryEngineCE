// Copyright 2018-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "EntityObjectWithComponent.h"

class CEntityObjectWithAnimatedMeshComponent : public CEntityObject
{
	friend class TObjectClassDesc<CEntityObjectWithAnimatedMeshComponent>;

public:
	// CEntityObject
	virtual bool Init(CBaseObject* prev, const string& file) override;
	virtual bool CreateGameObject() override;
	// ~CEntityObject

protected:
	string m_file;
};

/*!
 * Class Description of Entity with a default component
 */
class CEntityObjectWithAnimatedMeshComponentDesc : public TObjectClassDesc<CEntityObjectWithAnimatedMeshComponent>
{
public:
	ObjectType          GetObjectType()                     { return OBJTYPE_ENTITY; }
	const char*         ClassName()                         { return "EntityWithAnimatedMeshComponent"; }
	const char*         Category()                          { return ""; }
	const char*         GetFileSpec()                       { return "*.cga;*.cdf"; }
	virtual const char* GetDataFilesFilterString() override { return GetFileSpec(); }
};
