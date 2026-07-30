// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "FlowGraphTokensDialogs.h"

#include <algorithm>
#include <functional>

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

namespace
{
const char* const typeNames[] =
{
	"Void",
	"Int",
	"Float",
	"EntityId",
	"Vec3",
	"String",
	"Bool"
};

QString TypeName(EFlowDataTypes type)
{
	const int index = static_cast<int>(type);
	return index >= 0 && index < static_cast<int>(CRY_ARRAY_COUNT(typeNames))
		? QString::fromLatin1(typeNames[index]) : QString();
}
}

CFlowGraphTokensDlg::CFlowGraphTokensDlg(QWidget* pParent)
	: QDialog(pParent)
{
	setWindowTitle(tr("Graph Tokens"));
	resize(460, 360);
	auto* pLayout = new QVBoxLayout(this);
	m_pTokenList = new QListWidget(this);
	m_pTokenList->setSelectionMode(QAbstractItemView::ExtendedSelection);
	pLayout->addWidget(m_pTokenList);

	auto* pEditButtons = new QHBoxLayout();
	auto* pAdd = new QPushButton(tr("Add"), this);
	auto* pEdit = new QPushButton(tr("Edit"), this);
	auto* pDelete = new QPushButton(tr("Delete"), this);
	pEditButtons->addWidget(pAdd);
	pEditButtons->addWidget(pEdit);
	pEditButtons->addWidget(pDelete);
	pEditButtons->addStretch();
	pLayout->addLayout(pEditButtons);

	auto updateButtons = [this, pEdit, pDelete]()
	{
		const int count = m_pTokenList->selectedItems().size();
		pEdit->setEnabled(count == 1);
		pDelete->setEnabled(count > 0);
	};
	connect(m_pTokenList, &QListWidget::itemSelectionChanged, this, updateButtons);
	connect(m_pTokenList, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem*) { EditToken(); });
	connect(pAdd, &QPushButton::clicked, this, &CFlowGraphTokensDlg::AddToken);
	connect(pEdit, &QPushButton::clicked, this, &CFlowGraphTokensDlg::EditToken);
	connect(pDelete, &QPushButton::clicked, this, &CFlowGraphTokensDlg::DeleteTokens);
	updateButtons();

	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	connect(pButtons, &QDialogButtonBox::accepted, this, &CFlowGraphTokensDlg::accept);
	connect(pButtons, &QDialogButtonBox::rejected, this, &CFlowGraphTokensDlg::reject);
	pLayout->addWidget(pButtons);
}

void CFlowGraphTokensDlg::AddToken()
{
	STokenData token;
	token.type = eFDT_Bool;
	CFlowGraphNewTokenDlg dialog(&token, m_tokens, this);
	if (dialog.exec() == QDialog::Accepted && !token.name.empty() && token.type != eFDT_Void)
		m_tokens.push_back(token);
	RefreshControl();
}

void CFlowGraphTokensDlg::DeleteTokens()
{
	QList<int> rows;
	for (QListWidgetItem* pItem : m_pTokenList->selectedItems())
		rows.push_back(m_pTokenList->row(pItem));
	std::sort(rows.begin(), rows.end(), std::greater<int>());
	for (int row : rows)
	{
		if (row >= 0 && row < static_cast<int>(m_tokens.size()))
			m_tokens.erase(m_tokens.begin() + row);
	}
	RefreshControl();
}

void CFlowGraphTokensDlg::EditToken()
{
	const int row = m_pTokenList->currentRow();
	if (m_pTokenList->selectedItems().size() == 1 && row >= 0 && row < static_cast<int>(m_tokens.size()))
	{
		CFlowGraphNewTokenDlg dialog(&m_tokens[row], m_tokens, this);
		dialog.exec();
	}
	RefreshControl();
}

void CFlowGraphTokensDlg::RefreshControl()
{
	if (!m_pTokenList)
		return;
	std::sort(m_tokens.begin(), m_tokens.end(), [](const STokenData& lhs, const STokenData& rhs) { return lhs.name < rhs.name; });
	m_pTokenList->clear();
	for (const auto& token : m_tokens)
		m_pTokenList->addItem(QStringLiteral("%1 (%2)").arg(QString::fromUtf8(token.name.c_str()), TypeName(token.type)));
}

CFlowGraphNewTokenDlg::CFlowGraphNewTokenDlg(STokenData* pTokenData, const TTokens& tokenList, QWidget* pParent)
	: QDialog(pParent)
	, m_pTokenData(pTokenData)
	, m_tokens(tokenList)
{
	setWindowTitle(pTokenData && pTokenData->name.empty() ? tr("New Graph Token") : tr("Edit Graph Token"));
	auto* pLayout = new QVBoxLayout(this);
	auto* pForm = new QFormLayout();
	m_pName = new QLineEdit(this);
	m_pType = new QComboBox(this);
	for (int i = 1; i < static_cast<int>(CRY_ARRAY_COUNT(typeNames)); ++i)
		m_pType->addItem(QString::fromLatin1(typeNames[i]), i);
	if (m_pTokenData)
	{
		m_pName->setText(QString::fromUtf8(m_pTokenData->name.c_str()));
		m_pType->setCurrentIndex(m_pType->findData(static_cast<int>(m_pTokenData->type)));
	}
	pForm->addRow(tr("Name"), m_pName);
	pForm->addRow(tr("Type"), m_pType);
	pLayout->addLayout(pForm);

	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	connect(pButtons, &QDialogButtonBox::accepted, this, &CFlowGraphNewTokenDlg::accept);
	connect(pButtons, &QDialogButtonBox::rejected, this, &CFlowGraphNewTokenDlg::reject);
	pLayout->addWidget(pButtons);
}

void CFlowGraphNewTokenDlg::accept()
{
	if (!m_pTokenData)
		return;
	const QString name = m_pName->text().trimmed();
	if (name.isEmpty())
	{
		QMessageBox::warning(this, tr("Invalid Token"), tr("The token name cannot be empty."));
		return;
	}
	if (QString::fromUtf8(m_pTokenData->name.c_str()) != name && DoesTokenExist(name))
	{
		QMessageBox::warning(this, tr("Invalid Token"), tr("Token name already in use."));
		return;
	}
	m_pTokenData->name = name.toUtf8().constData();
	m_pTokenData->type = static_cast<EFlowDataTypes>(m_pType->currentData().toInt());
	QDialog::accept();
}

bool CFlowGraphNewTokenDlg::DoesTokenExist(const QString& tokenName) const
{
	for (const auto& token : m_tokens)
	{
		if (tokenName == QString::fromUtf8(token.name.c_str()))
			return true;
	}
	return false;
}
