// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"

#include "EquipPackDialog.h"

#include "EquipPack.h"
#include "EquipPackLib.h"

#include <Controls/QuestionDialog.h>
#include <CryCore/StlUtils.h>
#include <CrySandbox/IEditorGame.h>
#include <CrySerialization/IArchive.h>
#include <CrySystem/XML/IXml.h>
#include <Dialogs/QStringDialog.h>
#include <FileDialogs/SystemFileDialog.h>
#include <IEditorMfcFree.h>
#include <QtViewPane.h>
#include <Serialization/QPropertyTreeLegacy/QPropertyTreeLegacy.h>

#include <QByteArray>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <functional>
#include <list>
#include <utility>

namespace
{
enum class EEquipmentTreeItemType
{
	Equipment,
	Category,
	Accessory
};

constexpr int EquipmentTreeItemTypeRole = Qt::UserRole;
constexpr int EquipmentSetupRole = Qt::UserRole + 1;
constexpr int EquipmentAccessoriesLoadedRole = Qt::UserRole + 2;
constexpr int EquipmentNameRole = Qt::UserRole + 3;
constexpr int EquipmentTypeRole = Qt::UserRole + 4;

QString ToQString(const string& value)
{
	return QString::fromUtf8(value.c_str());
}

string ToCryString(const QString& value)
{
	const QByteArray utf8 = value.toUtf8();
	return string(utf8.constData());
}

EEquipmentTreeItemType GetItemType(const QTreeWidgetItem* pItem)
{
	return static_cast<EEquipmentTreeItemType>(pItem->data(0, EquipmentTreeItemTypeRole).toInt());
}

void InitializeTreeItem(QTreeWidgetItem* pItem, EEquipmentTreeItemType type)
{
	pItem->setData(0, EquipmentTreeItemTypeRole, static_cast<int>(type));
	pItem->setFlags(pItem->flags() | Qt::ItemIsUserCheckable);
	pItem->setCheckState(0, Qt::Unchecked);
}

struct SAmmoProperty
{
	SAmmoProperty(const string& ammoName, int ammoAmount, bool isReadOnly)
		: name(ammoName)
		, amount(ammoAmount)
		, readOnly(isReadOnly)
	{
	}

	string name;
	int    amount;
	bool   readOnly;
};

struct SAmmoPropertyModel
{
	void Serialize(Serialization::IArchive& archive)
	{
		for (SAmmoProperty& property : properties)
		{
			const string label = property.readOnly ? string("!") + property.name : property.name;
			archive(property.amount, property.name.c_str(), label.c_str());
		}
	}

	std::vector<SAmmoProperty> properties;
};
}

class CEquipPackWidget final : public QWidget
{
public:
	CEquipPackWidget(const string& currentEquipPack, QWidget* pParent = nullptr);
	~CEquipPackWidget() override;

	void          SetCurrEquipPack(const string& value);
	const string& GetCurrEquipPack() const { return m_currentEquipPack; }

	void Save();
	void Reload();

	void SetAcceptCallback(std::function<void()> callback) { m_acceptCallback = std::move(callback); }
	void SetRejectCallback(std::function<void()> callback) { m_rejectCallback = std::move(callback); }

private:
	using TEquipmentList = std::list<SEquipment>;

	void BuildUi();
	bool InitializeEquipmentData();

	void UpdateEquipPacksList();
	void UpdateEquipPackParams();
	void UpdatePrimary();
	void UpdateSelectionButtons();
	void AddEquipmentListItem(const SEquipment& equipment);
	void StoreUsedEquipmentList();
	void SyncAmmoToPack();

	void           CreateAmmoProperties(CEquipPack* pEquipPack);
	SAmmoProperty* FindAmmoProperty(const string& name);
	SEquipment*    GetEquipment(const string& name);
	CEquipPack*    GetCurrentEquipPack() const;

	void OnAdd();
	void OnDelete();
	void OnRename();
	void OnInsert();
	void OnRemove();
	void OnMoveUp();
	void OnMoveDown();
	void OnImport();
	void OnExport();
	void OnUsedItemChanged(QTreeWidgetItem* pItem, int column);

	void SetChildCheckState(QTreeWidgetItem* pItem, bool checked, QTreeWidgetItem* pIgnoreItem = nullptr);
	void UpdateCheckState(QTreeWidgetItem* pItem);
	bool HasCheckedChild(const QTreeWidgetItem* pParentItem) const;

private:
	CEquipPackLib* m_pEquipPacks = nullptr;
	TEquipmentList m_availableEquipment;
	string         m_currentEquipPack = "Player_Default";
	std::vector<string> m_availableAmmo;
	SAmmoPropertyModel  m_ammoProperties;

	QComboBox*           m_pEquipPacksList = nullptr;
	QListWidget*         m_pAvailableEquipmentList = nullptr;
	QTreeWidget*         m_pUsedEquipmentTree = nullptr;
	QPropertyTreeLegacy* m_pAmmoPropertyTree = nullptr;
	QLineEdit*           m_pPrimaryEdit = nullptr;
	QPushButton*         m_pDeleteButton = nullptr;
	QPushButton*         m_pRenameButton = nullptr;
	QPushButton*         m_pInsertButton = nullptr;
	QPushButton*         m_pRemoveButton = nullptr;
	QPushButton*         m_pMoveUpButton = nullptr;
	QPushButton*         m_pMoveDownButton = nullptr;
	QPushButton*         m_pExportButton = nullptr;
	QDialogButtonBox*    m_pButtonBox = nullptr;

	bool                  m_initialized = false;
	bool                  m_updatingTree = false;
	std::function<void()> m_acceptCallback;
	std::function<void()> m_rejectCallback;
};

CEquipPackWidget::CEquipPackWidget(const string& currentEquipPack, QWidget* pParent)
	: QWidget(pParent)
	, m_pEquipPacks(&CEquipPackLib::GetRootEquipPack())
	, m_currentEquipPack(currentEquipPack)
{
	BuildUi();
	m_initialized = InitializeEquipmentData();
	if (m_initialized)
	{
		UpdateEquipPacksList();
	}
	else if (QPushButton* pOkButton = m_pButtonBox->button(QDialogButtonBox::Ok))
	{
		pOkButton->setEnabled(false);
	}
}

CEquipPackWidget::~CEquipPackWidget()
{
	m_pAmmoPropertyTree->detach();
}

void CEquipPackWidget::BuildUi()
{
	auto* pRootLayout = new QVBoxLayout(this);
	pRootLayout->setContentsMargins(8, 8, 8, 8);
	pRootLayout->setSpacing(6);

	auto* pPackLayout = new QHBoxLayout();
	m_pEquipPacksList = new QComboBox(this);
	pPackLayout->addWidget(m_pEquipPacksList, 1);

	auto* pAddButton = new QPushButton(tr("Add"), this);
	m_pDeleteButton = new QPushButton(tr("Delete"), this);
	m_pRenameButton = new QPushButton(tr("Rename"), this);
	auto* pImportButton = new QPushButton(tr("Import"), this);
	m_pExportButton = new QPushButton(tr("Export"), this);
	pPackLayout->addWidget(pAddButton);
	pPackLayout->addWidget(m_pDeleteButton);
	pPackLayout->addWidget(m_pRenameButton);
	pPackLayout->addStretch();
	pPackLayout->addWidget(pImportButton);
	pPackLayout->addWidget(m_pExportButton);
	pRootLayout->addLayout(pPackLayout);

	// Import and export were deliberately hidden in the legacy resource. Keep the
	// behavior while retaining the implementation for callers that expose it later.
	pImportButton->setVisible(false);
	m_pExportButton->setVisible(false);

	auto* pContentLayout = new QHBoxLayout();
	pContentLayout->setSpacing(10);

	auto* pEquipmentLayout = new QGridLayout();
	pEquipmentLayout->setColumnStretch(0, 1);
	pEquipmentLayout->setColumnStretch(2, 1);
	pEquipmentLayout->addWidget(new QLabel(tr("Available Equipment"), this), 0, 0);
	pEquipmentLayout->addWidget(new QLabel(tr("Used Equipment"), this), 0, 2);

	m_pAvailableEquipmentList = new QListWidget(this);
	m_pAvailableEquipmentList->setSortingEnabled(true);
	m_pAvailableEquipmentList->setSelectionMode(QAbstractItemView::SingleSelection);
	pEquipmentLayout->addWidget(m_pAvailableEquipmentList, 1, 0);

	auto* pTransferLayout = new QVBoxLayout();
	pTransferLayout->addStretch();
	m_pInsertButton = new QPushButton(QStringLiteral(">>"), this);
	m_pRemoveButton = new QPushButton(QStringLiteral("<<"), this);
	m_pInsertButton->setToolTip(tr("Add the selected equipment to this pack"));
	m_pRemoveButton->setToolTip(tr("Remove the selected equipment from this pack"));
	pTransferLayout->addWidget(m_pInsertButton);
	pTransferLayout->addWidget(m_pRemoveButton);
	pTransferLayout->addStretch();
	pEquipmentLayout->addLayout(pTransferLayout, 1, 1);

	m_pUsedEquipmentTree = new QTreeWidget(this);
	m_pUsedEquipmentTree->setHeaderHidden(true);
	m_pUsedEquipmentTree->setSelectionMode(QAbstractItemView::SingleSelection);
	m_pUsedEquipmentTree->setUniformRowHeights(true);
	pEquipmentLayout->addWidget(m_pUsedEquipmentTree, 1, 2);

	auto* pMoveLayout = new QHBoxLayout();
	pMoveLayout->addStretch();
	m_pMoveUpButton = new QPushButton(tr("Move Up"), this);
	m_pMoveDownButton = new QPushButton(tr("Move Down"), this);
	pMoveLayout->addWidget(m_pMoveUpButton);
	pMoveLayout->addWidget(m_pMoveDownButton);
	pEquipmentLayout->addLayout(pMoveLayout, 2, 2);

	auto* pPrimaryLayout = new QHBoxLayout();
	pPrimaryLayout->addWidget(new QLabel(tr("Primary:"), this));
	m_pPrimaryEdit = new QLineEdit(this);
	m_pPrimaryEdit->setReadOnly(true);
	pPrimaryLayout->addWidget(m_pPrimaryEdit, 1);
	pEquipmentLayout->addLayout(pPrimaryLayout, 3, 2);

	auto* pNote = new QLabel(tr("Note: Order the Used Equipment in the actor's preference. Topmost = primary item."), this);
	pNote->setWordWrap(true);
	pEquipmentLayout->addWidget(pNote, 4, 0, 1, 3);
	pContentLayout->addLayout(pEquipmentLayout, 2);

	auto* pAmmoLayout = new QVBoxLayout();
	pAmmoLayout->addWidget(new QLabel(tr("Ammunition"), this));
	m_pAmmoPropertyTree = new QPropertyTreeLegacy(this);
	m_pAmmoPropertyTree->setCompact(true);
	m_pAmmoPropertyTree->setExpandLevels(2);
	m_pAmmoPropertyTree->setValueColumnWidth(0.65f);
	m_pAmmoPropertyTree->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	pAmmoLayout->addWidget(m_pAmmoPropertyTree, 1);
	pContentLayout->addLayout(pAmmoLayout, 1);
	pRootLayout->addLayout(pContentLayout, 1);

	m_pButtonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	pRootLayout->addWidget(m_pButtonBox);

	connect(m_pEquipPacksList, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this, [this](int)
	{
		UpdateEquipPackParams();
	});
	connect(pAddButton, &QPushButton::clicked, this, [this]() { OnAdd(); });
	connect(m_pDeleteButton, &QPushButton::clicked, this, [this]() { OnDelete(); });
	connect(m_pRenameButton, &QPushButton::clicked, this, [this]() { OnRename(); });
	connect(m_pInsertButton, &QPushButton::clicked, this, [this]() { OnInsert(); });
	connect(m_pRemoveButton, &QPushButton::clicked, this, [this]() { OnRemove(); });
	connect(m_pMoveUpButton, &QPushButton::clicked, this, [this]() { OnMoveUp(); });
	connect(m_pMoveDownButton, &QPushButton::clicked, this, [this]() { OnMoveDown(); });
	connect(pImportButton, &QPushButton::clicked, this, [this]() { OnImport(); });
	connect(m_pExportButton, &QPushButton::clicked, this, [this]() { OnExport(); });
	connect(m_pAvailableEquipmentList, &QListWidget::currentRowChanged, this, [this](int)
	{
		UpdateSelectionButtons();
	});
	connect(m_pUsedEquipmentTree, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem*, QTreeWidgetItem*)
	{
		UpdateSelectionButtons();
	});
	connect(m_pUsedEquipmentTree, &QTreeWidget::itemChanged, this, [this](QTreeWidgetItem* pItem, int column)
	{
		OnUsedItemChanged(pItem, column);
	});
	connect(m_pAmmoPropertyTree, &QPropertyTreeLegacy::signalChanged, this, [this]() { SyncAmmoToPack(); });
	connect(m_pAmmoPropertyTree, &QPropertyTreeLegacy::signalContinuousChange, this, [this]() { SyncAmmoToPack(); });
	connect(m_pButtonBox, &QDialogButtonBox::accepted, this, [this]()
	{
		if (m_acceptCallback)
			m_acceptCallback();
	});
	connect(m_pButtonBox, &QDialogButtonBox::rejected, this, [this]()
	{
		if (m_rejectCallback)
			m_rejectCallback();
	});

	setMinimumSize(680, 400);
	UpdateSelectionButtons();
}

bool CEquipPackWidget::InitializeEquipmentData()
{
	IEquipmentSystemInterface* pEquipmentSystem = EditorMfcFree::GetEquipmentSystem();
	if (!pEquipmentSystem)
	{
		m_pEquipPacksList->setEnabled(false);
		m_pAvailableEquipmentList->setEnabled(false);
		m_pUsedEquipmentTree->setEnabled(false);
		m_pAmmoPropertyTree->setEnabled(false);
		return false;
	}

	m_availableEquipment.clear();
	m_availableAmmo.clear();

	IEquipmentSystemInterface::IEquipmentItemIteratorPtr pIterator = pEquipmentSystem->CreateEquipmentItemIterator("ItemGivable");
	IEquipmentSystemInterface::IEquipmentItemIterator::SEquipmentItem item;
	if (pIterator)
	{
		while (pIterator->Next(item))
		{
			SEquipment equipment;
			equipment.sName = item.name;
			equipment.sType = item.type;
			m_availableEquipment.push_back(equipment);
		}
	}
	else
	{
		CQuestionDialog::SWarning(tr("Warning"), tr("GetAvailableWeaponNames() returned null. Unable to retrieve weapons."), QDialogButtonBox::Ok, QDialogButtonBox::No, this);
		return false;
	}

	pIterator = pEquipmentSystem->CreateEquipmentItemIterator("Ammo");
	if (pIterator)
	{
		while (pIterator->Next(item))
		{
			m_availableAmmo.emplace_back(item.name);
		}
	}
	else
	{
		CQuestionDialog::SWarning(tr("Warning"), tr("Unable to retrieve ammunition names."), QDialogButtonBox::Ok, QDialogButtonBox::No, this);
	}

	return true;
}

void CEquipPackWidget::SetCurrEquipPack(const string& value)
{
	m_currentEquipPack = value;
	if (!m_initialized)
		return;

	const int index = m_pEquipPacksList->findText(ToQString(value), Qt::MatchExactly);
	if (index >= 0)
	{
		if (index == m_pEquipPacksList->currentIndex())
			UpdateEquipPackParams();
		else
			m_pEquipPacksList->setCurrentIndex(index);
	}
	else if (m_pEquipPacksList->count() > 0)
	{
		m_pEquipPacksList->setCurrentIndex(0);
		UpdateEquipPackParams();
	}
}

void CEquipPackWidget::UpdateEquipPacksList()
{
	const QSignalBlocker blocker(m_pEquipPacksList);
	m_pEquipPacksList->clear();

	for (const auto& equipPack : m_pEquipPacks->GetEquipmentPacks())
	{
		m_pEquipPacksList->addItem(ToQString(equipPack.first));
	}

	int currentIndex = m_pEquipPacksList->findText(ToQString(m_currentEquipPack), Qt::MatchExactly);
	if (currentIndex < 0 && m_pEquipPacksList->count() > 0)
		currentIndex = 0;

	m_pEquipPacksList->setCurrentIndex(currentIndex);
	m_pDeleteButton->setEnabled(currentIndex >= 0);
	m_pRenameButton->setEnabled(currentIndex >= 0);
	UpdateEquipPackParams();
}

void CEquipPackWidget::UpdateEquipPackParams()
{
	if (!m_initialized)
		return;

	const QScopedValueRollback<bool> treeUpdateGuard(m_updatingTree, true);
	m_pAvailableEquipmentList->clear();
	m_pUsedEquipmentTree->clear();
	m_pAmmoPropertyTree->detach();
	m_ammoProperties.properties.clear();

	const int currentIndex = m_pEquipPacksList->currentIndex();
	m_pExportButton->setEnabled(currentIndex >= 0);
	if (currentIndex < 0)
	{
		m_currentEquipPack.clear();
		m_pPrimaryEdit->clear();
		UpdateSelectionButtons();
		return;
	}

	m_currentEquipPack = ToCryString(m_pEquipPacksList->currentText());
	CEquipPack* pEquipPack = GetCurrentEquipPack();
	if (!pEquipPack)
		return;

	TEquipmentVec& usedEquipment = pEquipPack->GetEquip();
	for (const SEquipment& equipment : usedEquipment)
	{
		AddEquipmentListItem(equipment);
	}

	for (const SEquipment& equipment : m_availableEquipment)
	{
		if (std::find(usedEquipment.begin(), usedEquipment.end(), equipment) == usedEquipment.end())
			m_pAvailableEquipmentList->addItem(ToQString(equipment.sName));
	}

	UpdatePrimary();
	CreateAmmoProperties(pEquipPack);
	m_pAmmoPropertyTree->attach(Serialization::SStruct(m_ammoProperties));
	m_pAmmoPropertyTree->expandAll();

	if (m_pAvailableEquipmentList->count() > 0)
		m_pAvailableEquipmentList->setCurrentRow(0);
	UpdateSelectionButtons();
}

void CEquipPackWidget::AddEquipmentListItem(const SEquipment& equipment)
{
	const QScopedValueRollback<bool> guard(m_updatingTree, true);
	auto* pEquipmentItem = new QTreeWidgetItem(m_pUsedEquipmentTree, QStringList(ToQString(equipment.sName)));
	InitializeTreeItem(pEquipmentItem, EEquipmentTreeItemType::Equipment);
	pEquipmentItem->setData(0, EquipmentNameRole, ToQString(equipment.sName));
	pEquipmentItem->setData(0, EquipmentTypeRole, ToQString(equipment.sType));
	pEquipmentItem->setData(0, EquipmentSetupRole, ToQString(equipment.sSetup));
	pEquipmentItem->setData(0, EquipmentAccessoriesLoadedRole, false);

	IEquipmentSystemInterface* pEquipmentSystem = EditorMfcFree::GetEquipmentSystem();
	if (!pEquipmentSystem)
		return;

	IEquipmentSystemInterface::IEquipmentItemIteratorPtr pAccessoryIterator = pEquipmentSystem->CreateEquipmentAccessoryIterator(equipment.sName);
	if (!pAccessoryIterator)
		return;
	pEquipmentItem->setData(0, EquipmentAccessoriesLoadedRole, true);

	const QString setup = ToQString(equipment.sSetup);
	IEquipmentSystemInterface::IEquipmentItemIterator::SEquipmentItem accessoryItem;
	while (pAccessoryIterator->Next(accessoryItem))
	{
		QTreeWidgetItem* pAccessoryParent = pEquipmentItem;
		if (accessoryItem.type && accessoryItem.type[0])
		{
			const QString categoryName = QString::fromUtf8(accessoryItem.type);
			QTreeWidgetItem* pCategoryItem = nullptr;
			for (int i = 0; i < pEquipmentItem->childCount(); ++i)
			{
				QTreeWidgetItem* pChild = pEquipmentItem->child(i);
				if (GetItemType(pChild) == EEquipmentTreeItemType::Category && pChild->text(0).compare(categoryName, Qt::CaseInsensitive) == 0)
				{
					pCategoryItem = pChild;
					break;
				}
			}

			if (!pCategoryItem)
			{
				pCategoryItem = new QTreeWidgetItem(pEquipmentItem, QStringList(categoryName));
				InitializeTreeItem(pCategoryItem, EEquipmentTreeItemType::Category);
			}
			pAccessoryParent = pCategoryItem;
		}

		auto* pAccessoryItem = new QTreeWidgetItem(pAccessoryParent, QStringList(QString::fromUtf8(accessoryItem.name)));
		InitializeTreeItem(pAccessoryItem, EEquipmentTreeItemType::Accessory);

		const QString formattedName = QStringLiteral("|%1|").arg(QString::fromUtf8(accessoryItem.name));
		if (setup.contains(formattedName))
		{
			pAccessoryItem->setCheckState(0, Qt::Checked);
			pAccessoryParent->setCheckState(0, Qt::Checked);
			pEquipmentItem->setCheckState(0, Qt::Checked);
		}
	}
}

void CEquipPackWidget::CreateAmmoProperties(CEquipPack* pEquipPack)
{
	m_ammoProperties.properties.clear();
	for (const string& ammoName : m_availableAmmo)
		m_ammoProperties.properties.emplace_back(ammoName, 0, false);

	TAmmoVec notFoundAmmo;
	TAmmoVec& ammo = pEquipPack->GetAmmoVec();

	for (const SAmmo& ammoItem : ammo)
	{
		SAmmoProperty* pProperty = FindAmmoProperty(ammoItem.sName);
		if (!pProperty)
		{
			notFoundAmmo.push_back(ammoItem);
		}
		else
		{
			pProperty->amount = ammoItem.nAmount;
		}
	}

	if (!notFoundAmmo.empty())
	{
		QString message = tr("The following ammunition items in pack '%1' could not be found.\nDo you want to permanently remove them?\n\n")
		                    .arg(ToQString(pEquipPack->GetName()));
		for (const SAmmo& ammoItem : notFoundAmmo)
			message += QStringLiteral("'%1'\n").arg(ToQString(ammoItem.sName));

		if (CQuestionDialog::SQuestion(QString(), message, QDialogButtonBox::Yes | QDialogButtonBox::No, QDialogButtonBox::No, this) == QDialogButtonBox::Yes)
		{
			for (const SAmmo& ammoItem : notFoundAmmo)
				stl::find_and_erase(ammo, ammoItem);
			pEquipPack->SetModified(true);
		}
		else
		{
			for (const SAmmo& ammoItem : notFoundAmmo)
				m_ammoProperties.properties.emplace_back(ammoItem.sName, ammoItem.nAmount, true);
		}
		notFoundAmmo.clear();
	}

	for (const SAmmoProperty& property : m_ammoProperties.properties)
	{
		SAmmo ammoItem;
		ammoItem.sName = property.name;
		if (std::find(ammo.begin(), ammo.end(), ammoItem) == ammo.end())
		{
			ammoItem.nAmount = property.amount;
			pEquipPack->AddAmmo(ammoItem);
			notFoundAmmo.push_back(ammoItem);
		}
	}

	if (!notFoundAmmo.empty())
	{
		QString message = tr("The following ammunition items have been automatically added to pack '%1':\n\n")
		                    .arg(ToQString(pEquipPack->GetName()));
		for (const SAmmo& ammoItem : notFoundAmmo)
			message += QStringLiteral("'%1'\n").arg(ToQString(ammoItem.sName));
		CQuestionDialog::SWarning(QString(), message, QDialogButtonBox::Ok, QDialogButtonBox::No, this);
	}
}

SAmmoProperty* CEquipPackWidget::FindAmmoProperty(const string& name)
{
	const auto it = std::find_if(m_ammoProperties.properties.begin(), m_ammoProperties.properties.end(), [&name](const SAmmoProperty& property)
	{
		return property.name == name;
	});
	return it != m_ammoProperties.properties.end() ? &*it : nullptr;
}

CEquipPack* CEquipPackWidget::GetCurrentEquipPack() const
{
	return m_pEquipPacks->FindEquipPack(m_currentEquipPack);
}

SEquipment* CEquipPackWidget::GetEquipment(const string& name)
{
	for (SEquipment& equipment : m_availableEquipment)
	{
		if (equipment.sName == name)
			return &equipment;
	}
	return nullptr;
}

void CEquipPackWidget::UpdatePrimary()
{
	m_pPrimaryEdit->setText(m_pUsedEquipmentTree->topLevelItemCount() > 0
		? m_pUsedEquipmentTree->topLevelItem(0)->text(0)
		: QString());
}

void CEquipPackWidget::SyncAmmoToPack()
{
	if (!m_initialized)
		return;

	CEquipPack* pEquipPack = GetCurrentEquipPack();
	if (!pEquipPack)
		return;

	for (const SAmmoProperty& property : m_ammoProperties.properties)
	{
		SAmmo ammo;
		ammo.sName = property.name;
		ammo.nAmount = property.amount;
		pEquipPack->AddAmmo(ammo);
	}
}

void CEquipPackWidget::OnAdd()
{
	if (!m_initialized)
		return;

	QStringDialog dialog(tr("Enter name for new Equipment-Pack"), this);
	if (dialog.exec() != QDialog::Accepted)
		return;

	const string packName = dialog.GetString();
	if (packName.IsEmpty())
		return;

	if (!m_pEquipPacks->CreateEquipPack(packName))
	{
		CQuestionDialog::SWarning(tr("Warning"), tr("An Equipment-Pack with this name already exists."), QDialogButtonBox::Ok, QDialogButtonBox::No, this);
		return;
	}

	m_currentEquipPack = packName;
	UpdateEquipPacksList();
}

void CEquipPackWidget::OnDelete()
{
	if (!m_initialized)
		return;

	if (!GetCurrentEquipPack())
		return;

	if (CQuestionDialog::SQuestion(QString(), tr("Are you sure?"), QDialogButtonBox::Yes | QDialogButtonBox::No, QDialogButtonBox::No, this) == QDialogButtonBox::No)
		return;

	if (!m_pEquipPacks->RemoveEquipPack(m_currentEquipPack, true))
	{
		CQuestionDialog::SWarning(tr("Warning"), tr("Unable to delete Equipment-Pack."), QDialogButtonBox::Ok, QDialogButtonBox::No, this);
		return;
	}

	UpdateEquipPacksList();
}

void CEquipPackWidget::OnRename()
{
	if (!m_initialized)
		return;

	if (!GetCurrentEquipPack())
		return;

	QStringDialog dialog(tr("Enter new name for Equipment-Pack"), this);
	dialog.SetString(m_currentEquipPack.c_str());
	if (dialog.exec() != QDialog::Accepted)
		return;

	const string newName = dialog.GetString();
	if (newName.IsEmpty())
		return;

	if (!m_pEquipPacks->RenameEquipPack(m_currentEquipPack, newName))
	{
		CQuestionDialog::SWarning(tr("Warning"), tr("Unable to rename Equipment-Pack. The new name may already be in use."), QDialogButtonBox::Ok, QDialogButtonBox::No, this);
		return;
	}

	m_currentEquipPack = newName;
	UpdateEquipPacksList();
}

void CEquipPackWidget::OnInsert()
{
	if (!m_initialized)
		return;

	CEquipPack* pEquipPack = GetCurrentEquipPack();
	QListWidgetItem* pSelectedItem = m_pAvailableEquipmentList->currentItem();
	if (!pEquipPack || !pSelectedItem)
		return;

	SEquipment* pEquipment = GetEquipment(ToCryString(pSelectedItem->text()));
	if (!pEquipment || !pEquipPack->AddEquip(*pEquipment))
		return;

	AddEquipmentListItem(*pEquipment);
	const int selectedRow = m_pAvailableEquipmentList->row(pSelectedItem);
	delete m_pAvailableEquipmentList->takeItem(selectedRow);
	if (m_pAvailableEquipmentList->count() > 0)
		m_pAvailableEquipmentList->setCurrentRow(std::min(selectedRow, m_pAvailableEquipmentList->count() - 1));

	UpdatePrimary();
	UpdateSelectionButtons();
}

void CEquipPackWidget::OnRemove()
{
	if (!m_initialized)
		return;

	CEquipPack* pEquipPack = GetCurrentEquipPack();
	QTreeWidgetItem* pSelectedItem = m_pUsedEquipmentTree->currentItem();
	if (!pEquipPack || !pSelectedItem || pSelectedItem->parent())
		return;

	SEquipment equipment;
	equipment.sName = ToCryString(pSelectedItem->data(0, EquipmentNameRole).toString());
	equipment.sType = ToCryString(pSelectedItem->data(0, EquipmentTypeRole).toString());
	equipment.sSetup = ToCryString(pSelectedItem->data(0, EquipmentSetupRole).toString());
	if (!pEquipPack->RemoveEquip(equipment))
		return;

	if (!GetEquipment(equipment.sName))
		m_availableEquipment.push_back(equipment);
	m_pAvailableEquipmentList->addItem(pSelectedItem->text(0));
	delete m_pUsedEquipmentTree->takeTopLevelItem(m_pUsedEquipmentTree->indexOfTopLevelItem(pSelectedItem));
	UpdatePrimary();
	UpdateSelectionButtons();
}

void CEquipPackWidget::StoreUsedEquipmentList()
{
	if (!m_initialized || m_pEquipPacksList->currentIndex() < 0)
		return;

	CEquipPack* pEquipPack = GetCurrentEquipPack();
	if (!pEquipPack)
		return;

	TEquipmentVec storedEquipmentList;
	for (int i = 0; i < m_pUsedEquipmentTree->topLevelItemCount(); ++i)
	{
		QTreeWidgetItem* pEquipmentItem = m_pUsedEquipmentTree->topLevelItem(i);
		SEquipment storedEquipment;
		storedEquipment.sName = ToCryString(pEquipmentItem->data(0, EquipmentNameRole).toString());
		storedEquipment.sType = ToCryString(pEquipmentItem->data(0, EquipmentTypeRole).toString());
		storedEquipment.sSetup = ToCryString(pEquipmentItem->data(0, EquipmentSetupRole).toString());

		const bool accessoriesLoaded = pEquipmentItem->data(0, EquipmentAccessoriesLoadedRole).toBool();
		if (accessoriesLoaded && (pEquipmentItem->childCount() > 0 || storedEquipment.sSetup.IsEmpty()))
		{
			QString setup = QStringLiteral("|");
			if (pEquipmentItem->checkState(0) == Qt::Checked)
			{
				for (int childIndex = 0; childIndex < pEquipmentItem->childCount(); ++childIndex)
				{
					QTreeWidgetItem* pChild = pEquipmentItem->child(childIndex);
					if (pChild->checkState(0) != Qt::Checked)
						continue;

					if (GetItemType(pChild) == EEquipmentTreeItemType::Category)
					{
						for (int accessoryIndex = 0; accessoryIndex < pChild->childCount(); ++accessoryIndex)
						{
							QTreeWidgetItem* pAccessory = pChild->child(accessoryIndex);
							if (pAccessory->checkState(0) == Qt::Checked)
							{
								setup += pAccessory->text(0) + QLatin1Char('|');
								break;
							}
						}
					}
					else if (GetItemType(pChild) == EEquipmentTreeItemType::Accessory)
					{
						setup += pChild->text(0) + QLatin1Char('|');
					}
				}
			}

			storedEquipment.sSetup = setup != QStringLiteral("|") ? ToCryString(setup) : string();
		}
		storedEquipmentList.push_back(storedEquipment);
	}

	pEquipPack->GetEquip().swap(storedEquipmentList);
	pEquipPack->SetModified(true);
}

void CEquipPackWidget::OnMoveUp()
{
	if (!m_initialized)
		return;

	QTreeWidgetItem* pSelectedItem = m_pUsedEquipmentTree->currentItem();
	if (!pSelectedItem || pSelectedItem->parent())
		return;

	const int index = m_pUsedEquipmentTree->indexOfTopLevelItem(pSelectedItem);
	if (index <= 0)
		return;

	m_pUsedEquipmentTree->takeTopLevelItem(index);
	m_pUsedEquipmentTree->insertTopLevelItem(index - 1, pSelectedItem);
	m_pUsedEquipmentTree->setCurrentItem(pSelectedItem);
	StoreUsedEquipmentList();
	UpdatePrimary();
	UpdateSelectionButtons();
}

void CEquipPackWidget::OnMoveDown()
{
	if (!m_initialized)
		return;

	QTreeWidgetItem* pSelectedItem = m_pUsedEquipmentTree->currentItem();
	if (!pSelectedItem || pSelectedItem->parent())
		return;

	const int index = m_pUsedEquipmentTree->indexOfTopLevelItem(pSelectedItem);
	if (index < 0 || index >= m_pUsedEquipmentTree->topLevelItemCount() - 1)
		return;

	m_pUsedEquipmentTree->takeTopLevelItem(index);
	m_pUsedEquipmentTree->insertTopLevelItem(index + 1, pSelectedItem);
	m_pUsedEquipmentTree->setCurrentItem(pSelectedItem);
	StoreUsedEquipmentList();
	UpdatePrimary();
	UpdateSelectionButtons();
}

void CEquipPackWidget::OnImport()
{
	if (!m_initialized)
		return;

	CSystemFileDialog::RunParams params;
	params.title = tr("Import Equipment Pack");
	params.extensionFilters << CExtensionFilter(tr("Equipment Pack Files"), "eqp");

	const QString filePath = CSystemFileDialog::RunImportFile(params);
	if (filePath.isEmpty())
		return;

	const QByteArray encodedPath = filePath.toUtf8();
	XmlNodeRef root = XmlHelpers::LoadXmlFromFile(encodedPath.constData());
	if (root)
	{
		m_pEquipPacks->Serialize(root, true);
		UpdateEquipPacksList();
	}
}

void CEquipPackWidget::OnExport()
{
	if (!m_initialized)
		return;

	CSystemFileDialog::RunParams params;
	params.title = tr("Export Equipment Pack");
	params.extensionFilters << CExtensionFilter(tr("Equipment Pack Files"), "eqp");

	const QString filePath = CSystemFileDialog::RunExportFile(params);
	if (filePath.isEmpty())
		return;

	XmlNodeRef root = XmlHelpers::CreateXmlNode("EquipPackDB");
	m_pEquipPacks->Serialize(root, false);
	const QByteArray encodedPath = filePath.toUtf8();
	XmlHelpers::SaveXmlNode(root, encodedPath.constData());
}

void CEquipPackWidget::UpdateSelectionButtons()
{
	m_pInsertButton->setEnabled(m_initialized && m_pEquipPacksList->currentIndex() >= 0 && m_pAvailableEquipmentList->currentItem());

	QTreeWidgetItem* pSelectedItem = m_pUsedEquipmentTree->currentItem();
	const bool isEquipment = m_initialized && pSelectedItem && !pSelectedItem->parent();
	m_pRemoveButton->setEnabled(isEquipment);

	const int selectedIndex = isEquipment ? m_pUsedEquipmentTree->indexOfTopLevelItem(pSelectedItem) : -1;
	m_pMoveUpButton->setEnabled(selectedIndex > 0);
	m_pMoveDownButton->setEnabled(selectedIndex >= 0 && selectedIndex < m_pUsedEquipmentTree->topLevelItemCount() - 1);
}

void CEquipPackWidget::OnUsedItemChanged(QTreeWidgetItem* pItem, int column)
{
	if (!m_initialized || m_updatingTree || !pItem || column != 0)
		return;

	const QScopedValueRollback<bool> guard(m_updatingTree, true);
	const bool checked = pItem->checkState(0) == Qt::Checked;
	if (!checked && pItem->childCount() > 0)
	{
		SetChildCheckState(pItem, false);
	}
	else if (checked && pItem->childCount() == 0)
	{
		QTreeWidgetItem* pParent = pItem->parent();
		if (!pParent)
		{
			// An equipment item without accessories cannot have a setup.
			pItem->setCheckState(0, Qt::Unchecked);
		}
		else if (pParent->parent())
		{
			// Accessory categories allow exactly one selected accessory.
			SetChildCheckState(pParent, false, pItem);
		}
	}

	m_pUsedEquipmentTree->setCurrentItem(pItem);
	UpdateCheckState(pItem);
	StoreUsedEquipmentList();
	UpdateSelectionButtons();
}

void CEquipPackWidget::SetChildCheckState(QTreeWidgetItem* pItem, bool checked, QTreeWidgetItem* pIgnoreItem)
{
	for (int i = 0; i < pItem->childCount(); ++i)
	{
		QTreeWidgetItem* pChild = pItem->child(i);
		if (pChild == pIgnoreItem)
			continue;

		pChild->setCheckState(0, checked ? Qt::Checked : Qt::Unchecked);
		SetChildCheckState(pChild, checked);
	}
}

void CEquipPackWidget::UpdateCheckState(QTreeWidgetItem* pItem)
{
	for (QTreeWidgetItem* pCurrent = pItem; pCurrent; pCurrent = pCurrent->parent())
	{
		if (pCurrent->childCount() > 0)
			pCurrent->setCheckState(0, HasCheckedChild(pCurrent) ? Qt::Checked : Qt::Unchecked);
	}
}

bool CEquipPackWidget::HasCheckedChild(const QTreeWidgetItem* pParentItem) const
{
	for (int i = 0; i < pParentItem->childCount(); ++i)
	{
		if (pParentItem->child(i)->checkState(0) == Qt::Checked)
			return true;
	}
	return false;
}

void CEquipPackWidget::Save()
{
	if (!m_initialized)
		return;

	m_pAmmoPropertyTree->applyInplaceEditor();
	SyncAmmoToPack();
	StoreUsedEquipmentList();
	m_pEquipPacks->SaveLibs(true);
}

void CEquipPackWidget::Reload()
{
	m_pAmmoPropertyTree->detach();
	m_ammoProperties.properties.clear();
	m_pEquipPacks->Reset();
	m_pEquipPacks->LoadLibs(true);
	if (m_initialized)
		UpdateEquipPacksList();
}

class CEquipPackEditor final : public CDockableWidget
{
public:
	CEquipPackEditor()
	{
		auto* pLayout = new QVBoxLayout(this);
		pLayout->setContentsMargins(0, 0, 0, 0);
		m_pContent = new CEquipPackWidget("Player_Default", this);
		pLayout->addWidget(m_pContent);
		m_pContent->SetAcceptCallback([this]() { m_pContent->Save(); });
		m_pContent->SetRejectCallback([this]() { m_pContent->Reload(); });
	}

	const char* GetPaneTitle() const override { return "Equip Pack Editor"; }

private:
	CEquipPackWidget* m_pContent = nullptr;
};

class CEquipPackEditorClass final : public IViewPaneClass
{
public:
	ESystemClassID    SystemClassID() override   { return ESYSTEM_CLASS_VIEWPANE; }
	const char*       ClassName() override       { return "EquipPackEditor"; }
	const char*       Category() override        { return "Editor"; }
	const char*       GetMenuPath() override     { return "Deprecated"; }
	const char*       GetPaneTitle() override    { return "Equip Pack Editor"; }
	bool              SinglePane() override      { return true; }
	IPane*            CreatePane() const override { return new CEquipPackEditor(); }
};

REGISTER_CLASS_DESC(CEquipPackEditorClass);

CEquipPackDialog::CEquipPackDialog(QWidget* pParent)
	: CEquipPackDialog("Player_Default", pParent)
{
}

CEquipPackDialog::CEquipPackDialog(const string& currentEquipPack, QWidget* pParent)
	: CEditorDialog(QStringLiteral("EquipPackDialog"), pParent)
	, m_pContent(new CEquipPackWidget(currentEquipPack, this))
{
	setWindowTitle(tr("Equipment-Packs"));
	auto* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(0, 0, 0, 0);
	pLayout->addWidget(m_pContent);
	m_pContent->SetAcceptCallback([this]() { accept(); });
	m_pContent->SetRejectCallback([this]() { reject(); });
	resize(760, 460);
}

CEquipPackDialog::~CEquipPackDialog() = default;

void CEquipPackDialog::SetCurrEquipPack(const string& value)
{
	m_pContent->SetCurrEquipPack(value);
}

const string& CEquipPackDialog::GetCurrEquipPack() const
{
	return m_pContent->GetCurrEquipPack();
}

void CEquipPackDialog::accept()
{
	m_pContent->Save();
	CEditorDialog::accept();
}

void CEquipPackDialog::reject()
{
	m_pContent->Reload();
	CEditorDialog::reject();
}
