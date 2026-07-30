// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"

#include "ItemDescriptionDlg.h"
#include "SmartObjectLibrary.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTextEdit>
#include <QVBoxLayout>

namespace
{
QString ToQString(const string& value)
{
	return QString::fromLocal8Bit(value.c_str());
}

string ToString(const QString& value)
{
	const QByteArray bytes = value.toLocal8Bit();
	return string(bytes.constData());
}
}

CItemDescriptionDlg::CItemDescriptionDlg(QWidget* pParent, bool bEditName,
	bool bAllowAnyName, bool bLocation, bool bTemplate)
	: CEditorDialog(QStringLiteral("SmartObjectItemDescription"), pParent)
	, m_sItemCaption("&Item:")
	, m_sItemEdit("")
	, m_sDescription("")
	, m_sCaption("Item/Description Editor")
	, m_bEditName(bEditName)
	, m_bAllowAnyName(bAllowAnyName)
	, m_bLocation(bLocation)
	, m_bTemplate(bTemplate)
	, m_pItemLabel(new QLabel(this))
	, m_pItemEdit(new QLineEdit(this))
	, m_pLocationLabel(new QLabel(tr("&Location:"), this))
	, m_pLocationEdit(new QLineEdit(this))
	, m_pTemplateLabel(new QLabel(tr("&Template:"), this))
	, m_pTemplateCombo(new QComboBox(this))
	, m_pDescriptionEdit(new QTextEdit(this))
	, m_pOkButton(nullptr)
{
	m_pItemLabel->setBuddy(m_pItemEdit);
	m_pLocationLabel->setBuddy(m_pLocationEdit);
	m_pTemplateLabel->setBuddy(m_pTemplateCombo);
	m_pDescriptionEdit->setAcceptRichText(false);
	m_pDescriptionEdit->setMinimumHeight(100);

	auto* pForm = new QFormLayout;
	pForm->addRow(m_pItemLabel, m_pItemEdit);
	pForm->addRow(m_pLocationLabel, m_pLocationEdit);
	pForm->addRow(m_pTemplateLabel, m_pTemplateCombo);
	pForm->addRow(tr("&Description (optional):"), m_pDescriptionEdit);

	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	m_pOkButton = pButtons->button(QDialogButtonBox::Ok);

	auto* pLayout = new QVBoxLayout;
	pLayout->addLayout(pForm);
	pLayout->addWidget(pButtons);
	setLayout(pLayout);

	connect(m_pItemEdit, &QLineEdit::textChanged, this, [this]() { UpdateOkState(); });
	connect(m_pLocationEdit, &QLineEdit::textChanged, this, [this]() { UpdateOkState(); });
	connect(m_pTemplateCombo, &QComboBox::currentTextChanged, this, [this]() { UpdateOkState(); });
	connect(m_pDescriptionEdit, &QTextEdit::textChanged, this, [this]() { UpdateOkState(); });
	connect(pButtons, &QDialogButtonBox::accepted, this, &CItemDescriptionDlg::AcceptValues);
	connect(pButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	resize(520, bTemplate ? 300 : 260);
}

int CItemDescriptionDlg::DoModal()
{
	LoadValues();
	return exec();
}

void CItemDescriptionDlg::LoadValues()
{
	setWindowTitle(ToQString(m_sCaption));
	m_pItemLabel->setText(ToQString(m_sItemCaption));
	m_pItemEdit->setText(ToQString(m_sItemEdit));
	m_pItemEdit->setEnabled(m_bEditName);
	m_pLocationLabel->setVisible(m_bLocation);
	m_pLocationEdit->setVisible(m_bLocation);
	m_pLocationEdit->setText(ToQString(m_sLocation));
	m_pTemplateLabel->setVisible(m_bTemplate);
	m_pTemplateCombo->setVisible(m_bTemplate);
	m_pDescriptionEdit->setPlainText(ToQString(m_sDescription));

	if (m_bTemplate)
	{
		m_pTemplateCombo->clear();
		m_pTemplateCombo->addItem(QString());
		int selectedIndex = m_sTemplate.empty() ? 0 : -1;
		for (const auto& classTemplate : CSOLibrary::GetClassTemplates())
		{
			const bool isSelectedTemplate = stricmp(classTemplate.name, m_sTemplate.c_str()) == 0;
			const QString templateName = isSelectedTemplate
				? ToQString(m_sTemplate)
				: QString::fromLocal8Bit(classTemplate.name);
			m_pTemplateCombo->addItem(templateName);
			if (isSelectedTemplate)
				selectedIndex = m_pTemplateCombo->count() - 1;
		}
		if (selectedIndex < 0)
		{
			m_pTemplateCombo->addItem(ToQString(m_sTemplate));
			selectedIndex = m_pTemplateCombo->count() - 1;
		}
		m_pTemplateCombo->setCurrentIndex(selectedIndex);
	}

	UpdateOkState();
	m_pItemEdit->setFocus();
	m_pItemEdit->setCursorPosition(m_pItemEdit->text().size());
}

void CItemDescriptionDlg::StoreValues()
{
	m_sItemEdit = ToString(m_pItemEdit->text());
	m_sDescription = ToString(m_pDescriptionEdit->toPlainText());
	if (m_bLocation)
	{
		m_sLocation = ToString(m_pLocationEdit->text());
		ValidateLocation(m_sLocation);
	}
	if (m_bTemplate)
		m_sTemplate = ToString(m_pTemplateCombo->currentText());
}

void CItemDescriptionDlg::UpdateOkState()
{
	const string item = ToString(m_pItemEdit->text());
	string location = ToString(m_pLocationEdit->text());
	const bool validItem = m_bAllowAnyName || ValidateItem(item.c_str());
	const bool validLocation = !m_bLocation || ValidateLocation(location);
	m_pOkButton->setEnabled(validItem && validLocation);
}

void CItemDescriptionDlg::AcceptValues()
{
	UpdateOkState();
	if (!m_pOkButton->isEnabled())
		return;
	StoreValues();
	accept();
}

bool CItemDescriptionDlg::ValidateItem(const char* item)
{
	if (!item || !item[0])
		return false;

	char c = item[0];
	if (c < 'A' || c > 'Z' && c < 'a' && c != '_' || c > 'z')
		return false;

	for (int i = 1; item[i]; ++i)
	{
		c = item[i];
		if (c < '0' || c > '9' && c < 'A' || c > 'Z' && c < 'a' && c != '_' || c > 'z')
			return false;
	}
	return true;
}

bool CItemDescriptionDlg::ValidateLocation(string& location)
{
	std::string normalized(location.c_str());
	const size_t first = normalized.find_first_not_of(" /\\");
	if (first == std::string::npos)
	{
		location.clear();
		return true;
	}
	const size_t last = normalized.find_last_not_of(" /\\");
	normalized = normalized.substr(first, last - first + 1);
	std::replace(normalized.begin(), normalized.end(), '\\', '/');
	location = normalized.c_str();

	size_t tokenStart = 0;
	while (tokenStart < normalized.size())
	{
		const size_t separator = normalized.find('/', tokenStart);
		const std::string token = normalized.substr(tokenStart, separator - tokenStart);
		tokenStart = separator == std::string::npos ? normalized.size() : separator + 1;
		if (token.empty())
			continue;

		char c = token[0];
		if (c < '0' || c > '0' && c < 'A' || c > 'Z' && c < 'a' && c != '_' || c > 'z')
			return false;
		for (size_t i = 1; i < token.size(); ++i)
		{
			c = token[i];
			if (c != ' ' && c < '0' || c > '9' && c < 'A' || c > 'Z' && c < 'a' && c != '_' || c > 'z')
				return false;
		}
		if (c == ' ')
			return false;
	}
	return true;
}
