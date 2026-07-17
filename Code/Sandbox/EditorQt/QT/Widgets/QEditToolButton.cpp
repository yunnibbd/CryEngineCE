// Copyright 2014-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "QEditToolButton.h"
#include "IEditorImpl.h"
#include "LogFile.h"

#include <CryIcon.h>

#include <IEditorClassFactory.h>
#include <LevelEditor/LevelEditorSharedState.h>
#include <LevelEditor/Tools/EditToolClassDesc.h>
#include <RecursionLoopGuard.h>

#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>


QEditToolButton::QEditToolButton(QWidget* parent)
	: QToolButton(parent)
	, m_toolClassDesc(nullptr)
	, m_toolFactory()
	, m_bNeedDocument(false)
	, m_ignoreClick(false)
	, m_userData(nullptr)
{
	setCheckable(true);
	connect(this, SIGNAL(toggled(bool)), this, SLOT(OnClicked(bool)));
	GetIEditorImpl()->GetLevelEditorSharedState()->signalEditToolChanged.Connect(this, &QEditToolButton::DetermineCheckedState);
}

QEditToolButton::~QEditToolButton()
{
	GetIEditorImpl()->GetLevelEditorSharedState()->signalEditToolChanged.DisconnectObject(this);
}

void QEditToolButton::SetToolName(const string& sEditToolName)
{
	IClassDesc* pClass = GetIEditorImpl()->GetClassFactory()->FindClass(sEditToolName);
	if (!pClass)
	{
		Warning("Editor Tool %s not registered.", (const char*)sEditToolName);
		return;
	}
	if (pClass->SystemClassID() != ESYSTEM_CLASS_EDITTOOL)
	{
		Warning("Class name %s is not a valid Edit Tool class.", (const char*)sEditToolName);
		return;
	}
	IEditToolClassDesc* pToolClassDesc = GetEditToolClassDesc(pClass);
	if (pToolClassDesc)
	{
		m_toolClassDesc = pToolClassDesc;
		m_toolFactory = SEditToolFactory();
		DetermineCheckedState();
		return;
	}

	Warning("Edit Tool class %s does not provide a typed descriptor.", (const char*)sEditToolName);
}

void QEditToolButton::SetToolFactory(SEditToolFactory toolFactory)
{
	m_toolClassDesc = nullptr;
	m_toolFactory = toolFactory;
	DetermineCheckedState();
}

bool QEditToolButton::HasTool() const
{
	return m_toolClassDesc != nullptr || m_toolFactory.IsValid();
}

bool QEditToolButton::IsToolInstance(const CEditTool* pTool) const
{
	if (pTool == nullptr)
		return false;
	if (m_toolClassDesc)
		return m_toolClassDesc->IsToolInstance(pTool);
	if (m_toolFactory.IsValid())
		return m_toolFactory.IsToolInstance(pTool);
	return false;
}

CEditTool* QEditToolButton::CreateTool() const
{
	if (m_toolClassDesc)
		return m_toolClassDesc->CreateEditTool();
	if (m_toolFactory.IsValid())
		return m_toolFactory.CreateEditTool();
	return nullptr;
}

void QEditToolButton::DetermineCheckedState()
{
	RECURSION_GUARD(m_ignoreClick);

	if (!HasTool())
	{
		if (isChecked())
			setChecked(false);
		return;
	}

	// Check tool state.
	CEditTool* tool = GetIEditorImpl()->GetLevelEditorSharedState()->GetEditTool();
	const bool isCurrentTool = IsToolInstance(tool);

	if (!isCurrentTool)
	{
		if (isChecked())
			setChecked(false);
	}
	else
	{
		if (!isChecked())
			setChecked(true);
	}
}

void QEditToolButton::OnClicked(bool bChecked)
{
	RECURSION_GUARD(m_ignoreClick);

	if (!HasTool() || m_bNeedDocument && !GetIEditorImpl()->IsDocumentReady())
	{
		if (isChecked())
			setChecked(false);
		return;
	}

	CEditTool* tool = GetIEditorImpl()->GetLevelEditorSharedState()->GetEditTool();
	if (!bChecked)
	{
		if (IsToolInstance(tool))
		{
			GetIEditorImpl()->GetLevelEditorSharedState()->SetEditTool(nullptr);
		}
		return;
	}
	else
	{
		CEditTool* pNewTool = CreateTool();
		if (!pNewTool)
			return;

		// Must be last function, can delete this.
		GetIEditorImpl()->GetLevelEditorSharedState()->SetEditTool(pNewTool);
	}
}

//////////////////////////////////////////////////////////////////////////
QEditToolButtonPanel::QEditToolButtonPanel(LayoutType layoutType, QWidget* pParent)
	: QWidget(pParent)
	, m_layoutType(layoutType)
{
	QLayout* pLayout = nullptr;
	switch (m_layoutType)
	{
	case LayoutType::Grid:
		pLayout = new QGridLayout(this);
		break;

	case LayoutType::Vertical:
		pLayout = new QVBoxLayout(this);
		break;

	case LayoutType::Horizontal:
		pLayout = new QHBoxLayout(this);
		break;
	}

	pLayout->setSpacing(3);
	pLayout->setContentsMargins(3, 4, 4, 6);
	pLayout->setSizeConstraint(QLayout::SetNoConstraint);
}

QEditToolButtonPanel::~QEditToolButtonPanel()
{
	ClearButtons();
}

void QEditToolButtonPanel::AddButton(const SButtonInfo& button)
{
	SButton b;
	b.info = button;
	m_buttons.push_back(b);

	b.pButton = new QEditToolButton(this);
	b.pButton->setText(button.name.c_str());
	b.pButton->setToolTip(button.toolTip.c_str());
	b.pButton->setIcon(CryIcon(button.icon.c_str()));
	b.pButton->setIconSize(QSize(24, 24));
	b.pButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
	b.pButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
	b.pButton->SetNeedDocument(b.info.bNeedDocument);

	if (m_layoutType == LayoutType::Grid)
	{
		int index = m_buttons.size() - 1;
		QGridLayout* grid = (QGridLayout*)layout();
		int column = index % 2;
		int row = index / 2;
		grid->addWidget(b.pButton, row, column);
	}
	else
	{
		layout()->addWidget(b.pButton);
	}

	if (b.info.toolFactory.IsValid())
	{
		b.pButton->SetToolFactory(b.info.toolFactory);
	}
	else if (!b.info.toolClassName.empty())
	{
		b.pButton->SetToolName(b.info.toolClassName);
	}
}

void QEditToolButtonPanel::AddButton(string name, string toolClass)
{
	SButtonInfo bi;
	bi.name = name;
	bi.toolClassName = toolClass;
	AddButton(bi);
}

void QEditToolButtonPanel::ClearButtons()
{
	for (int i = 0; i < m_buttons.size(); i++)
	{
		delete m_buttons[i].pButton;
		m_buttons[i].pButton = 0;
	}
	m_buttons.clear();
}

void QEditToolButtonPanel::UncheckAll()
{
	for (int i = 0; i < m_buttons.size(); i++)
	{
		m_buttons[i].pButton->setChecked(false);
	}
}

void QEditToolButtonPanel::EnableButton(string buttonName, bool enable)
{
	for (int i = 0; i < m_buttons.size(); i++)
	{
		SButton& b = m_buttons[i];

		if (strcmp(b.info.name, buttonName) == 0 && b.pButton)
			b.pButton->setEnabled(enable);
	}
}
