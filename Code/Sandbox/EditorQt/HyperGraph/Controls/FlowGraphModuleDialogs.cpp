// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "FlowGraphModuleDialogs.h"

#include "HyperGraph/FlowGraph.h"
#include "HyperGraph/FlowGraphManager.h"
#include "HyperGraph/FlowGraphModuleManager.h"
#include "IEditorImpl.h"

#include <algorithm>
#include <functional>

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QVBoxLayout>

namespace
{
struct SFlowDataTypeName
{
	EFlowDataTypes type;
	const char*    name;
};

constexpr SFlowDataTypeName flowDataTypes[] =
{
	{ eFDT_Any, "Any" },
	{ eFDT_Int, "Int" },
	{ eFDT_Float, "Float" },
	{ eFDT_String, "String" },
	{ eFDT_Vec3, "Vec3" },
	{ eFDT_EntityId, "EntityId" },
	{ eFDT_Bool, "Bool" }
};

void SetListButtonsEnabled(QListWidget* pList, QPushButton* pDelete, QPushButton* pEdit)
{
	const int selectedCount = pList->selectedItems().size();
	pDelete->setEnabled(selectedCount > 0);
	pEdit->setEnabled(selectedCount == 1);
}
}

CFlowGraphEditModuleDlg::CFlowGraphEditModuleDlg(IFlowGraphModule* pModule, QWidget* pParent)
	: QDialog(pParent)
	, m_pModule(pModule)
{
	CRY_ASSERT(m_pModule);
	setWindowTitle(tr("Edit Module Ports"));
	resize(720, 440);

	if (m_pModule)
	{
		const size_t inputCount = m_pModule->GetModuleInputPortCount();
		m_inputs.reserve(inputCount);
		for (size_t i = 0; i < inputCount; ++i)
			m_inputs.push_back(*m_pModule->GetModuleInputPort(i));

		const size_t outputCount = m_pModule->GetModuleOutputPortCount();
		m_outputs.reserve(outputCount);
		for (size_t i = 0; i < outputCount; ++i)
			m_outputs.push_back(*m_pModule->GetModuleOutputPort(i));
	}

	auto* pMainLayout = new QVBoxLayout(this);
	auto* pListsLayout = new QHBoxLayout();
	CreatePortList(tr("Inputs"), m_inputs, m_pInputList, *pListsLayout);
	CreatePortList(tr("Outputs"), m_outputs, m_pOutputList, *pListsLayout);
	pMainLayout->addLayout(pListsLayout);

	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	connect(pButtons, &QDialogButtonBox::accepted, this, &CFlowGraphEditModuleDlg::accept);
	connect(pButtons, &QDialogButtonBox::rejected, this, &CFlowGraphEditModuleDlg::reject);
	pMainLayout->addWidget(pButtons);

	RefreshControl();
}

QString CFlowGraphEditModuleDlg::GetDataTypeName(EFlowDataTypes type)
{
	for (const auto& entry : flowDataTypes)
	{
		if (entry.type == type)
			return QString::fromLatin1(entry.name);
	}
	return QString();
}

EFlowDataTypes CFlowGraphEditModuleDlg::GetDataType(const QString& itemType)
{
	for (const auto& entry : flowDataTypes)
	{
		if (itemType == QLatin1String(entry.name))
			return entry.type;
	}
	return eFDT_Void;
}

void CFlowGraphEditModuleDlg::FillDataTypes(QComboBox& comboBox)
{
	for (const auto& entry : flowDataTypes)
		comboBox.addItem(QString::fromLatin1(entry.name), static_cast<int>(entry.type));
}

void CFlowGraphEditModuleDlg::CreatePortList(const QString& title, TPorts& ports, QListWidget*& pList, QLayout& parentLayout)
{
	auto* pGroup = new QGroupBox(title, this);
	auto* pLayout = new QVBoxLayout(pGroup);
	pList = new QListWidget(pGroup);
	pList->setSelectionMode(QAbstractItemView::ExtendedSelection);
	pList->setDragDropMode(QAbstractItemView::InternalMove);
	pList->setDefaultDropAction(Qt::MoveAction);
	pLayout->addWidget(pList);

	auto* pButtonLayout = new QHBoxLayout();
	auto* pAdd = new QPushButton(tr("Add"), pGroup);
	auto* pEdit = new QPushButton(tr("Edit"), pGroup);
	auto* pDelete = new QPushButton(tr("Delete"), pGroup);
	pButtonLayout->addWidget(pAdd);
	pButtonLayout->addWidget(pEdit);
	pButtonLayout->addWidget(pDelete);
	pLayout->addLayout(pButtonLayout);
	parentLayout.addWidget(pGroup);

	const bool input = (&ports == &m_inputs);
	connect(pAdd, &QPushButton::clicked, this, [this, &ports, pList, input]() { AddPort(ports, *pList, input); });
	connect(pEdit, &QPushButton::clicked, this, [this, &ports, pList]() { EditPort(ports, *pList); });
	connect(pDelete, &QPushButton::clicked, this, [this, &ports, pList]() { DeletePorts(ports, *pList); });
	connect(pList, &QListWidget::itemDoubleClicked, this, [this, &ports, pList](QListWidgetItem*) { EditPort(ports, *pList); });
	connect(pList, &QListWidget::itemSelectionChanged, this, [pList, pDelete, pEdit]() { SetListButtonsEnabled(pList, pDelete, pEdit); });
	SetListButtonsEnabled(pList, pDelete, pEdit);
}

void CFlowGraphEditModuleDlg::ApplyListOrder(QListWidget& list, TPorts& ports)
{
	if (list.count() != static_cast<int>(ports.size()))
		return;

	TPorts ordered;
	ordered.reserve(ports.size());
	for (int row = 0; row < list.count(); ++row)
	{
		const int sourceIndex = list.item(row)->data(Qt::UserRole).toInt();
		if (sourceIndex >= 0 && sourceIndex < static_cast<int>(ports.size()))
			ordered.push_back(ports[sourceIndex]);
	}
	if (ordered.size() == ports.size())
		ports.swap(ordered);
}

void CFlowGraphEditModuleDlg::AddPort(TPorts& ports, QListWidget& list, bool input)
{
	ApplyListOrder(list, ports);
	IFlowGraphModule::SModulePortConfig port;
	port.input = input;
	port.type = eFDT_Any;
	CFlowGraphNewModuleInputDlg dialog(&port, &ports, this);
	if (dialog.exec() == QDialog::Accepted)
		ports.push_back(port);
	RefreshControl();
}

void CFlowGraphEditModuleDlg::DeletePorts(TPorts& ports, QListWidget& list)
{
	ApplyListOrder(list, ports);
	QList<int> rows;
	for (QListWidgetItem* pItem : list.selectedItems())
		rows.push_back(list.row(pItem));
	std::sort(rows.begin(), rows.end(), std::greater<int>());
	for (int row : rows)
	{
		if (row >= 0 && row < static_cast<int>(ports.size()))
			ports.erase(ports.begin() + row);
	}
	RefreshControl();
}

void CFlowGraphEditModuleDlg::EditPort(TPorts& ports, QListWidget& list)
{
	ApplyListOrder(list, ports);
	const int row = list.currentRow();
	if (list.selectedItems().size() == 1 && row >= 0 && row < static_cast<int>(ports.size()))
	{
		CFlowGraphNewModuleInputDlg dialog(&ports[row], &ports, this);
		dialog.exec();
	}
	RefreshControl();
}

void CFlowGraphEditModuleDlg::RefreshList(QListWidget& list, const TPorts& ports)
{
	list.clear();
	for (int index = 0; index < static_cast<int>(ports.size()); ++index)
	{
		const auto& port = ports[index];
		auto* pItem = new QListWidgetItem(QStringLiteral("%1 (%2)")
			.arg(QString::fromUtf8(port.name.c_str()), GetDataTypeName(port.type)), &list);
		pItem->setData(Qt::UserRole, index);
	}
}

void CFlowGraphEditModuleDlg::RefreshControl()
{
	RefreshList(*m_pInputList, m_inputs);
	RefreshList(*m_pOutputList, m_outputs);
}

void CFlowGraphEditModuleDlg::accept()
{
	ApplyListOrder(*m_pInputList, m_inputs);
	ApplyListOrder(*m_pOutputList, m_outputs);
	if (m_pModule)
	{
		m_pModule->RemoveModulePorts();
		for (const auto& input : m_inputs)
			m_pModule->AddModulePort(input);
		for (const auto& output : m_outputs)
			m_pModule->AddModulePort(output);

		GetIEditorImpl()->GetFlowGraphModuleManager()->CreateModuleNodes(m_pModule->GetName());
		if (CHyperFlowGraph* pGraph = GetIEditorImpl()->GetFlowGraphManager()->FindGraph(m_pModule->GetRootGraph()))
		{
			XmlNodeRef tempNode = gEnv->pSystem->CreateXmlNode("Graph");
			pGraph->Serialize(tempNode, false);
			pGraph->SetModified(true);
		}
	}
	QDialog::accept();
}

CFlowGraphNewModuleInputDlg::CFlowGraphNewModuleInputDlg(IFlowGraphModule::SModulePortConfig* pPort, TPorts* pOtherPorts, QWidget* pParent)
	: QDialog(pParent)
	, m_pPort(pPort)
	, m_pOtherPorts(pOtherPorts)
{
	setWindowTitle(pPort && pPort->input ? tr("Edit Module Input") : tr("Edit Module Output"));
	auto* pLayout = new QVBoxLayout(this);
	auto* pForm = new QFormLayout();
	m_pName = new QLineEdit(this);
	m_pType = new QComboBox(this);
	CFlowGraphEditModuleDlg::FillDataTypes(*m_pType);
	if (m_pPort)
	{
		m_pName->setText(QString::fromUtf8(m_pPort->name.c_str()));
		m_pType->setCurrentIndex(m_pType->findData(static_cast<int>(m_pPort->type)));
	}
	pForm->addRow(tr("Name"), m_pName);
	pForm->addRow(tr("Type"), m_pType);
	pLayout->addLayout(pForm);
	auto* pButtons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	connect(pButtons, &QDialogButtonBox::accepted, this, &CFlowGraphNewModuleInputDlg::accept);
	connect(pButtons, &QDialogButtonBox::rejected, this, &CFlowGraphNewModuleInputDlg::reject);
	pLayout->addWidget(pButtons);
}

void CFlowGraphNewModuleInputDlg::accept()
{
	if (!m_pPort)
		return;

	const QString name = m_pName->text().trimmed();
	const EFlowDataTypes type = static_cast<EFlowDataTypes>(m_pType->currentData().toInt());
	if (type == eFDT_Void)
	{
		QMessageBox::critical(this, tr("Invalid Port Type"), tr("The port cannot have type Void."));
		return;
	}
	if (name.isEmpty())
	{
		QMessageBox::critical(this, tr("Invalid Port Name"), tr("The port name cannot be empty."));
		return;
	}
	static const QRegularExpression validXml(QStringLiteral("^[a-zA-Z][-a-zA-Z0-9_:.]*$"));
	if (!validXml.match(name).hasMatch())
	{
		QMessageBox::critical(this, tr("Invalid Port Name"), tr("The port name must start with a letter and may contain letters, numbers, '-', '_', ':' or '.'."));
		return;
	}

	const QStringList reservedInputs = { "Call", "Start", "Update", "Cancel", "GlobalController", "EntityId", "ContinuousInput", "ContinuousOutput" };
	const QStringList reservedOutputs = { "OnCalled", "Done", "Success", "Cancel" };
	const QStringList& reserved = m_pPort->input ? reservedInputs : reservedOutputs;
	for (const QString& value : reserved)
	{
		if (name.compare(value, Qt::CaseInsensitive) == 0)
		{
			QMessageBox::critical(this, tr("Invalid Port Name"), tr("A default port with that name already exists."));
			return;
		}
	}

	if (m_pOtherPorts)
	{
		for (const auto& port : *m_pOtherPorts)
		{
			if (&port != m_pPort && name.compare(QString::fromUtf8(port.name.c_str()), Qt::CaseInsensitive) == 0)
			{
				QMessageBox::critical(this, tr("Invalid Port Name"), tr("A port with that name already exists."));
				return;
			}
		}
	}

	m_pPort->name = name.toUtf8().constData();
	m_pPort->type = type;
	QDialog::accept();
}
