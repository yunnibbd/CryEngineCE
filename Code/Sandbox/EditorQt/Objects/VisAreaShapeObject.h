// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "ShapeObject.h"
#include <Objects/ObjectClassDescFactory.h>

//////////////////////////////////////////////////////////////////////////
class C3DEngineAreaObjectBase : public CShapeObject
{
public:
	C3DEngineAreaObjectBase();
	virtual void       Done();
	virtual XmlNodeRef Export(const string& levelPath, XmlNodeRef& xmlNode);
	virtual bool       CreateGameObject();
	virtual void       Validate()
	{
		CBaseObject::Validate();
	}

protected:
	struct IVisArea* m_area;
	struct IRamArea* m_RamArea;
};

/** Represent Visibility Area, visibility areas can be connected with portals.
 */
class CVisAreaShapeObject : public C3DEngineAreaObjectBase
{
	friend class TObjectClassDesc<CVisAreaShapeObject>;

public:
	CVisAreaShapeObject();

	//////////////////////////////////////////////////////////////////////////
	// Overrides from CBaseObject.
	//////////////////////////////////////////////////////////////////////////
	virtual void InitVariables() override;
	virtual void SetWorldPos(const Vec3& pos, int flags = 0) override;
	virtual void CreateInspectorWidgets(CInspectorWidgetCreator& creator) override;
	//////////////////////////////////////////////////////////////////////////

	virtual void OnShapeChange(IVariable* pVariable) override;

protected:
	virtual void UpdateGameArea();

	// Visibility area in 3d engine.
	CVariable<Vec3>  mv_vAmbientColor;
	CVariable<bool>  mv_bAffectedBySun;
	CVariable<bool>  mv_bIgnoreSkyColor;
	CVariable<float> mv_fViewDistRatio;
	CVariable<bool>  mv_bSkyOnly;
	CVariable<bool>  mv_bOceanIsVisible;
	CVariable<bool>  mv_bIgnoreGI;
	CVariable<bool>  mv_bIgnoreOutdoorAO;
};

/** Represent Portal Area.
    Portal connect visibility areas, visibility between vis areas are only done with portals.
 */
class CPortalShapeObject : public CVisAreaShapeObject
{
	friend class TObjectClassDesc<CPortalShapeObject>;

public:
	CPortalShapeObject();
	void InitVariables();

protected:
	virtual int  GetMaxPoints() const { return 4; }
	virtual void UpdateGameArea();

	CVariable<bool>  mv_bUseDeepness;
	CVariable<bool>  mv_bDoubleSide;
	CVariable<bool>  mv_bPortalBlending;
	CVariable<float> mv_fPortalBlendValue;
};

/** Represent Occluder Area.
   Areas that occlude objects behind it.
 */
class COccluderPlaneObject : public C3DEngineAreaObjectBase
{
	friend class TObjectClassDesc<COccluderPlaneObject>;

public:
	COccluderPlaneObject();

	void InitVariables();

protected:
	virtual int  GetMinPoints() const { return 2; }
	virtual int  GetMaxPoints() const { return 2; }
	virtual void UpdateGameArea();

	CVariable<bool>  mv_bUseInIndoors;
	CVariable<bool>  mv_bDoubleSide;
	CVariable<float> mv_fViewDistRatio;
};

/** Represent Occluder Plane.
   Areas that occlude objects behind it.
 */
class COccluderAreaObject : public C3DEngineAreaObjectBase
{
	friend class TObjectClassDesc<COccluderAreaObject>;

public:
	COccluderAreaObject();

	void InitVariables();

protected:
	virtual int  GetMinPoints() const { return 4; }
	virtual int  GetMaxPoints() const { return 4; }
	virtual void UpdateGameArea();

	CVariable<bool>  mv_bUseInIndoors;
	CVariable<float> mv_fViewDistRatio;
};

/*!
 * Class Description of CVisAreaShapeObject.
 */
class CVisAreaShapeObjectClassDesc : public TObjectClassDesc<CVisAreaShapeObject>
{
public:
	ObjectType     GetObjectType()   { return OBJTYPE_VOLUME; }
	const char*    ClassName()       { return "VisArea"; }
	const char*    Category()        { return "Area"; }
};

/*!
 * Class Description of CPortalShapeObject.
 */
class CPortalShapeObjectClassDesc : public TObjectClassDesc<CPortalShapeObject>
{
public:
	ObjectType     GetObjectType()   { return OBJTYPE_VOLUME; }
	const char*    ClassName()       { return "Portal"; }
	const char*    Category()        { return "Area"; }
};

/*!
 * Class Description of COccluderPlaneObject.
 */
class COccluderPlaneObjectClassDesc : public TObjectClassDesc<COccluderPlaneObject>
{
public:
	ObjectType     GetObjectType()   { return OBJTYPE_VOLUME; }
	const char*    ClassName()       { return "OccluderPlane"; }
	const char*    Category()        { return "Area"; }
};

/*!
 * Class Description of COccluderAreaObject.
 */
class COccluderAreaObjectClassDesc : public TObjectClassDesc<COccluderAreaObject>
{
public:
	ObjectType     GetObjectType()   { return OBJTYPE_VOLUME; }
	const char*    ClassName()       { return "OccluderArea"; }
	const char*    UIName()          { return "Occluder"; }
	const char*    Category()        { return "Area"; }
};
