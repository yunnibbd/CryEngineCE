// Copyright 2014-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "EntityObject.h"
#include <Objects/ObjectClassDescFactory.h>

class CSimpleEntity : public CEntityObject
{
	friend class TObjectClassDesc<CSimpleEntity>;

public:
	//////////////////////////////////////////////////////////////////////////
	bool   Init(CBaseObject* prev, const string& file);
	bool   ConvertFromObject(CBaseObject* object);

	void   Validate();
	bool   IsSimilarObject(CBaseObject* pObject);

	string GetGeometryFile() const;
	void   SetGeometryFile(const string& filename);

private:
	void OnFileChange(string filename);
};

/*!
 * Class Description of Entity
 */
class CSimpleEntityClassDesc : public TObjectClassDesc<CSimpleEntity>
{
public:
	ObjectType          GetObjectType()                     { return OBJTYPE_ENTITY; }
	const char*         ClassName()                         { return "SimpleEntity"; }
	const char*         Category()                          { return ""; }
	const char*         GetFileSpec()                       { return "*.cgf;*.chr;*.cga;*.cdf"; }
	virtual const char* GetDataFilesFilterString() override { return GetFileSpec(); }
};
