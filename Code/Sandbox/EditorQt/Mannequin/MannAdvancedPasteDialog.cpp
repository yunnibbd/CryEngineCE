// Copyright 2014-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "MannAdvancedPasteDialog.h"

#include <QDialogButtonBox>
#include <QGroupBox>
#include <QLabel>
#include <QVBoxLayout>

namespace
{
CTagSelectionControl* PrepareTagControl(QWidget* pParent, CTagSelectionControl& tagControl,
	const CTagDefinition* pTagDef, const TagState& defaultTagState)
{
	tagControl.setParent(pParent);
	tagControl.SetTagDef(pTagDef);
	tagControl.SetTagState(defaultTagState);
	return &tagControl;
}
}

CMannAdvancedPasteDialog::CMannAdvancedPasteDialog(const IAnimationDatabase& database, FragmentID fragmentID, const SFragTagState& tagState)
	: CEditorDialog(QStringLiteral("MannequinAdvancedPaste"))
	, m_database(database)
	, m_fragmentID(fragmentID)
	, m_tagState(tagState)
{
	const stack_string fragmentName = m_database.GetFragmentDefs().GetTagName(m_fragmentID);
	setWindowTitle(QString::fromLocal8Bit(stack_string().Format("Pasting fragments in '%s'", fragmentName.c_str()).c_str()));

	auto* pGlobalGroup = new QGroupBox(tr("Global Tags"), this);
	auto* pGlobalLayout = new QVBoxLayout(pGlobalGroup);
	pGlobalLayout->addWidget(PrepareTagControl(pGlobalGroup, m_globalTagsSelectionControl, &m_database.GetTagDefs(), m_tagState.globalTags));

	auto* pFragmentGroup = new QGroupBox(tr("Fragment Tags"), this);
	auto* pFragmentLayout = new QVBoxLayout(pFragmentGroup);
	pFragmentLayout->addWidget(PrepareTagControl(pFragmentGroup, m_fragTagsSelectionControl, m_database.GetTagDefs().GetSubTagDefinition(m_fragmentID), m_tagState.fragmentTags));

	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	auto* pLayout = new QVBoxLayout(this);
	pLayout->addWidget(new QLabel(tr("Add tags to the copied selection?"), this));
	pLayout->addWidget(pGlobalGroup, 1);
	pLayout->addWidget(pFragmentGroup, 1);
	pLayout->addWidget(pButtons);

	connect(pButtons, &QDialogButtonBox::accepted, this, [this]()
	{
		m_tagState.globalTags = m_globalTagsSelectionControl.GetTagState();
		m_tagState.fragmentTags = m_fragTagsSelectionControl.GetTagState();
		done(IDOK);
	});
	connect(pButtons, &QDialogButtonBox::rejected, this, [this]() { done(IDCANCEL); });

	resize(520, 620);
}

int CMannAdvancedPasteDialog::DoModal()
{
	return exec();
}
