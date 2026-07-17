// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <StdAfx.h>
#include <CrySerialization/IArchive.h>
#include "Serialization/PropertyTreeLegacy/IDrawContext.h"
#include "Serialization/PropertyTreeLegacy/PropertyTreeLegacy.h"

#include "IEditor.h"
#include "IEditorClassFactory.h"
#include "LevelEditor/Tools/EditTool.h"
#include "LevelEditor/Tools/EditToolClassDesc.h"
#include "LevelEditor/LevelEditorSharedState.h"

namespace Serialization
{
struct SEditToolButton;

DECLARE_SHARED_POINTERS(SEditToolButton)

// Serialization for edit tool buttons. This supports standard edit tool button features such as current tool highlight
struct SEditToolButton
{
	string         icon;
	// Tool associated with this button.
	IEditToolClassDesc* m_toolClassDesc;
	SEditToolFactory    m_toolFactory;
	string         m_userDataKey;
	bool           m_bNeedDocument;
	int            buttonflags;
	void*          m_userData;
	PropertyTreeLegacy*  tree;
	CEditTool*     m_activeTool;

	explicit SEditToolButton(const char* icon)
		: icon(icon)
		, m_toolClassDesc(nullptr)
		, m_toolFactory()
		, m_bNeedDocument(false)
		, buttonflags(0)
		, m_userData(nullptr)
		, tree(nullptr)
		, m_activeTool(nullptr)
	{
	}

	virtual ~SEditToolButton() {}

	virtual const char* Icon() const
	{
		return icon.c_str();
	}

	virtual SEditToolButtonPtr Clone() const
	{
		SEditToolButton* editToolButton = new SEditToolButton(icon.c_str());
		// this could be trouble later if data are not meant to be shared
		* editToolButton = *this;
		return SEditToolButtonPtr(editToolButton);
	}

	void SetToolName(const string& sEditToolName, const char* userDataKey, void* userData)
	{
		IClassDesc* pClass = GetIEditor()->GetClassFactory()->FindClass(sEditToolName);
		if (!pClass)
		{
			return;
		}
		if (pClass->SystemClassID() != ESYSTEM_CLASS_EDITTOOL)
		{
			return;
		}
		IEditToolClassDesc* pToolClassDesc = GetEditToolClassDesc(pClass);
		if (pToolClassDesc)
		{
			m_toolClassDesc = pToolClassDesc;
			m_toolFactory = SEditToolFactory();
		}
		else
		{
			return;
		}

		m_userData = userData;
		if (userDataKey)
			m_userDataKey = userDataKey;

		// Now we can determine if we can be checked or not, since we have a valid tool class
		DetermineCheckedState();
	}

	void SetToolFactory(SEditToolFactory toolFactory, const char* userDataKey = nullptr, void* userData = nullptr)
	{
		m_toolClassDesc = nullptr;
		m_toolFactory = toolFactory;
		SetToolUserData(userDataKey, userData);
		DetermineCheckedState();
	}

	template<typename T>
	void SetToolClass(const char* userDataKey = nullptr, void* userData = nullptr)
	{
		SetToolFactory(MakeEditToolFactory<T>(), userDataKey, userData);
	}

	void SetToolUserData(const char* userDataKey, void* userData)
	{

		m_userData = userData;
		if (userDataKey)
			m_userDataKey = userDataKey;
	}

	bool HasTool() const
	{
		return m_toolClassDesc != nullptr || m_toolFactory.IsValid();
	}

	bool IsToolInstance(const CEditTool* pTool) const
	{
		if (pTool == nullptr)
			return false;
		if (m_toolClassDesc)
			return m_toolClassDesc->IsToolInstance(pTool);
		if (m_toolFactory.IsValid())
			return m_toolFactory.IsToolInstance(pTool);
		return false;
	}

	CEditTool* CreateTool() const
	{
		if (m_toolClassDesc)
			return m_toolClassDesc->CreateEditTool();
		if (m_toolFactory.IsValid())
			return m_toolFactory.CreateEditTool();
		return nullptr;
	}

	void DetermineCheckedState()
	{
		if (!HasTool())
		{
			buttonflags &= ~BUTTON_PRESSED;
			buttonflags |= BUTTON_DISABLED;
			return;
		}

		// Check tool state.
		CEditTool* tool = GetIEditor()->GetLevelEditorSharedState()->GetEditTool();
		const bool isCurrentTool = IsToolInstance(tool);

		buttonflags &= ~BUTTON_DISABLED;

		if (!isCurrentTool)
		{
			if (buttonflags & BUTTON_PRESSED)
			{
				buttonflags &= ~BUTTON_PRESSED;
				if (tree)
					tree->repaint();
			}
		}
		else
		{
			if (!(buttonflags & BUTTON_PRESSED))
			{
				buttonflags |= BUTTON_PRESSED;
				if (tree)
					tree->repaint();
			}
		}
	}

	// workaround for propertytree not being available at creation time
	void SetPropertyTree(PropertyTreeLegacy* ptree)
	{
		tree = ptree;
	}

	void OnClicked()
	{
		if (!HasTool() || (m_bNeedDocument && !GetIEditor()->IsDocumentReady()))
		{
			buttonflags &= ~BUTTON_PRESSED;
			return;
		}

		if (buttonflags & BUTTON_PRESSED)
		{
			CEditTool* tool = GetIEditor()->GetLevelEditorSharedState()->GetEditTool();
			if (m_activeTool && tool == m_activeTool)
			{
				m_activeTool = nullptr;
				GetIEditor()->GetLevelEditorSharedState()->SetEditTool(m_activeTool);
			}
			return;
		}
		else
		{
			m_activeTool = CreateTool();
			if (!m_activeTool)
				return;

			if (m_userData)
				m_activeTool->SetUserData(m_userDataKey, m_userData);

			// Must be last function, can delete this.
			GetIEditor()->GetLevelEditorSharedState()->SetEditTool(m_activeTool);
		}
	}

	int GetButtonFlags()
	{
		return buttonflags;
	}
};

inline bool Serialize(Serialization::IArchive& ar, SEditToolButton& button, const char* name, const char* label)
{
	if (ar.isEdit())
		return ar(Serialization::SStruct::forEdit(button), name, label);
	else
		return false;
}

inline SEditToolButton EditToolButton(const char* icon = "")
{
	return SEditToolButton(icon);
}

}
