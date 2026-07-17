// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.
#pragma once

#include "EntityObject.h"
#include <Objects/ObjectClassDescFactory.h>

// forward declaration.
struct IAIObject;

/*!
 *	CAIAnchor is an special tag point,that registered with AI, and tell him what to do when AI is idle.
 *
 */
class CAIAnchor : public CEntityObject
{
	friend class TObjectClassDesc<CAIAnchor>;

public:
	//////////////////////////////////////////////////////////////////////////
	// Overrides from CBaseObject.
	//////////////////////////////////////////////////////////////////////////
	virtual bool  Init(CBaseObject* prev, const string& file);
	virtual void  InitVariables() {}
	virtual void  Display(CObjectRenderHelper& objRenderHelper);
	virtual bool  HitTest(HitContext& hc);
	virtual void  GetLocalBounds(AABB& box);
	virtual void  SetScale(const Vec3& scale) {} // Ignore scale
	virtual void  SetHelperScale(float scale) { m_helperScale = scale; }
	virtual float GetHelperScale()            { return m_helperScale; }
	//////////////////////////////////////////////////////////////////////////

protected:
	//! Ctor must be protected.
	CAIAnchor();

	float GetRadius();

	void  DeleteThis() { delete this; }

	static float m_helperScale;
};

/*!
 * Class Description of TagPoint.
 */
class CAIAnchorClassDesc : public TObjectClassDesc<CAIAnchor>
{
public:
	ObjectType     GetObjectType()              { return OBJTYPE_AIPOINT; }
	const char*    ClassName()                  { return "AIAnchor"; }
	const char*    Category()                   { return "AI"; }
	virtual bool   IsCreatable() const override { return gEnv->pEntitySystem->GetClassRegistry()->FindClass("AIAnchor"); }
};
