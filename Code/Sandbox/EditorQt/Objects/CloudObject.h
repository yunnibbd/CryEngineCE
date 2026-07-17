// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.
#pragma once

#include <Objects/BaseObject.h>
#include <Objects/ObjectClassDescFactory.h>
#include <Util/Variable.h>

class CCloudObject : public CBaseObject
{
	friend class TObjectClassDesc<CCloudObject>;

public:
	//////////////////////////////////////////////////////////////////////////
	// Overrides from CBaseObject.
	//////////////////////////////////////////////////////////////////////////
	void          Display(CObjectRenderHelper& objRenderHelper);
	void          GetLocalBounds(AABB& box);
	bool          HitTest(HitContext& hc);

	virtual float GetCreationOffsetFromTerrain() const override { return 0.f; }

	virtual void  CreateInspectorWidgets(CInspectorWidgetCreator& creator) override;

	//////////////////////////////////////////////////////////////////////////
	// Cloud parameters.
	//////////////////////////////////////////////////////////////////////////
	CVariable<int>   mv_spriteRow;
	CVariable<float> m_width;
	CVariable<float> m_height;
	CVariable<float> m_length;
	CVariable<float> m_angleVariations;
	CVariable<float> mv_sizeSprites;
	CVariable<float> mv_randomSizeValue;

protected:
	CCloudObject();

	void DeleteThis() { delete this; }
	void OnSizeChange(IVariable* pVar);

	bool m_bNotSharedGeom;
	bool m_bIgnoreNodeUpdate;
};

/*!
 * Class Description of CCloudObject.
 */
class CCloudObjectClassDesc : public TObjectClassDesc<CCloudObject>
{
public:
	ObjectType     GetObjectType()   { return OBJTYPE_CLOUD; }
	const char*    ClassName()       { return "CloudVolume"; }
	const char*    Category()        { return ""; }
	const char*    GetFileSpec()     { return ""; }
};
