// Copyright 2007-2021 Crytek GmbH / Crytek Group. All rights reserved.
#pragma once

#include "EntityObject.h"
#include <Objects/ObjectClassDescFactory.h>

//////////////////////////////////////////////////////////////////////////
class SANDBOX_API CCharacterAttachHelperObject : public CEntityObject
{
	friend class TObjectClassDesc<CCharacterAttachHelperObject>;

public:
	CCharacterAttachHelperObject();

	//////////////////////////////////////////////////////////////////////////
	// CEntity
	//////////////////////////////////////////////////////////////////////////
	virtual void  InitVariables() {}
	virtual void  Display(CObjectRenderHelper& objRenderHelper);

	virtual void  SetHelperScale(float scale);
	virtual float GetHelperScale() { return m_charAttachHelperScale; }
	//////////////////////////////////////////////////////////////////////////
private:
	static float m_charAttachHelperScale;
};

/*!
 * Class Description of Entity
 */
class CCharacterAttachHelperObjectClassDesc : public TObjectClassDesc<CCharacterAttachHelperObject>
{
public:
	virtual ObjectType     GetObjectType()              { return OBJTYPE_ENTITY; }
	virtual const char*    ClassName()                  { return "CharAttachHelper"; }
	virtual const char*    Category()                   { return "Misc"; }
	virtual const char*    GetTextureIcon()             { return "%EDITOR%/ObjectIcons/Magnet.bmp"; }
	virtual bool           IsCreatable() const override { return gEnv->pEntitySystem->GetClassRegistry()->FindClass("CharacterAttachHelper") != nullptr; }
};
