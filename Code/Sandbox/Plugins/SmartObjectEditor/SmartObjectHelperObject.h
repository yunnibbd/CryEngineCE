// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "Objects/BaseObject.h"
#include "Objects/ObjectClassDescFactory.h"

class CEntityObject;
class CSmartObjectClass;

/*!
 *  CSmartObjectHelperObject is a simple helper object for specifying a position and orientation
 */
class CSmartObjectHelperObject : public CBaseObject
{
	friend class TObjectClassDesc<CSmartObjectHelperObject>;

public:
	//////////////////////////////////////////////////////////////////////////
	// Overrides from CBaseObject.
	//////////////////////////////////////////////////////////////////////////
	bool Init(CBaseObject* prev, const string& file);
	void Done();

	void Display(CObjectRenderHelper& objRenderHelper);

	void GetBoundSphere(Vec3& pos, float& radius);
	void GetBoundBox(AABB& box);
	void GetLocalBounds(AABB& box);
	bool HitTest(HitContext& hc);

	//////////////////////////////////////////////////////////////////////////
	//	const char* GetElementName() { return "Helper"; }
	//////////////////////////////////////////////////////////////////////////

	//	void IsFromGeometry( bool b ) { m_fromGeometry = b; }
	//	bool IsFromGeometry() { return m_fromGeometry; }

	CSmartObjectClass* GetSmartObjectClass() const                    { return m_pSmartObjectClass; }
	void               SetSmartObjectClass(CSmartObjectClass* pClass) { m_pSmartObjectClass = pClass; }

	CEntityObject*     GetSmartObjectEntity() const                   { return m_pEntity; }
	void               SetSmartObjectEntity(CEntityObject* pEntity)   { m_pEntity = pEntity; }

protected:
	//! Dtor must be protected.
	CSmartObjectHelperObject();
	~CSmartObjectHelperObject();

	void DeleteThis() { delete this; }

	float      m_innerRadius;
	float      m_outerRadius;

	//	bool m_fromGeometry;

	CSmartObjectClass* m_pSmartObjectClass;

	CEntityObject*     m_pEntity;
};

/*!
 * Class Description of SmartObjectHelper.
 */
class CSmartObjectHelperClassDesc : public TObjectClassDesc<CSmartObjectHelperObject>
{
public:
	ObjectType     GetObjectType()   { return OBJTYPE_OTHER; }
	const char*    ClassName()       { return "SmartObjectHelper"; }
	const char*    Category()        { return ""; }
};
