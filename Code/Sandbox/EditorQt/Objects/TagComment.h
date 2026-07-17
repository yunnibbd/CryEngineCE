// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "EntityObject.h"
#include <Objects/ObjectClassDescFactory.h>

/*!
 *	CTagComment is an object that represent text commentary added to named 3d position in world.
 *
 */
class CTagComment : public CEntityObject
{
	friend class TObjectClassDesc<CTagComment>;

public:
	//////////////////////////////////////////////////////////////////////////
	// Overrides from CEntityObject.
	//////////////////////////////////////////////////////////////////////////
	virtual void InitVariables()             {}
	bool         IsScalable() const override { return false; }
	virtual void Serialize(CObjectArchive& ar);

protected:
	//! Ctor must be protected.
	CTagComment();
};

/*!
 * Class Description of CTagComment.
 */
class CTagCommentClassDesc : public TObjectClassDesc<CTagComment>
{
public:
	ObjectType     GetObjectType()              { return OBJTYPE_TAGPOINT; }
	const char*    ClassName()                  { return "Comment"; }
	const char*    Category()                   { return "Misc"; }
	virtual bool   IsCreatable() const override { return gEnv->pEntitySystem->GetClassRegistry()->FindClass("Comment") != nullptr; }
};
