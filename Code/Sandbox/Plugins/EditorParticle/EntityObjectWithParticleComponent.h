// Copyright 2017-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "Objects/EntityObject.h"
#include "Objects/ObjectClassDescFactory.h"

class CEntityObjectWithParticleComponent : public CEntityObject
{
	friend class TObjectClassDesc<CEntityObjectWithParticleComponent>;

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
class CEntityObjectWithParticleComponentClassDesc : public TObjectClassDesc<CEntityObjectWithParticleComponent>
{
public:
	ObjectType          GetObjectType() { return OBJTYPE_ENTITY; }
	const char*         ClassName() { return "EntityWithParticleComponent"; }
	const char*         Category() { return "Particle Emitter"; }
	const char*         GetFileSpec() { return "*.pfx;*.pfx2"; }
	virtual const char* GetDataFilesFilterString() override { return GetFileSpec(); }
	// Disallow creation from the Create Object panel, only use the Asset Browser
	virtual bool        IsCreatable() const { return false; }
};
