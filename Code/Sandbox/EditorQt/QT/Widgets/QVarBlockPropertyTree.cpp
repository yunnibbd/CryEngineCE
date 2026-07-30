// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "QVarBlockPropertyTree.h"

#include <IEditor.h>

#include <IResourceSelectorHost.h>

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLineEdit>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QToolButton>

#include <limits>

namespace
{
const char* GetResourceSelectorType(const IVariable* pVariable)
{
	switch (pVariable->GetDataType())
	{
	case IVariable::DT_FILE:
		return "AnyFile";
	case IVariable::DT_TEXTURE:
		return "Texture";
	case IVariable::DT_ANIMATION:
		return "CharacterAnimation";
	case IVariable::DT_OBJECT:
		return "Model";
	case IVariable::DT_MATERIAL:
		return "Material";
	case IVariable::DT_PARTICLE_EFFECT:
		return "Particle";
	case IVariable::DT_GEOM_CACHE:
		return "GeometryCache";
	case IVariable::DT_AUDIO_TRIGGER:
		return "AudioTrigger";
	case IVariable::DT_AUDIO_SWITCH:
		return "AudioSwitch";
	case IVariable::DT_AUDIO_STATE:
		return "AudioState";
	case IVariable::DT_AUDIO_SWITCH_STATE:
		return "AudioSwitchState";
	case IVariable::DT_AUDIO_PARAMETER:
		return "AudioParameter";
	case IVariable::DT_AUDIO_ENVIRONMENT:
		return "AudioEnvironment";
	case IVariable::DT_AUDIO_PRELOAD_REQUEST:
		return "AudioPreloadRequest";
	case IVariable::DT_AUDIO_SETTING:
		return "AudioSetting";
	case IVariable::DT_DYNAMIC_RESPONSE_SIGNAL:
		return "DynamicResponseSignal";
	default:
		return nullptr;
	}
}

QString GetVariableName(IVariable* pVariable)
{
	const char* pHumanName = pVariable->GetHumanName();
	if (!pHumanName || !pHumanName[0])
		pHumanName = pVariable->GetName();
	return QString::fromUtf8(pHumanName ? pHumanName : "");
}
}

QVarBlockPropertyTree::QVarBlockPropertyTree(QWidget* pParent)
	: QTreeWidget(pParent)
{
	setColumnCount(2);
	setHeaderLabels({ tr("Property"), tr("Value") });
	setAlternatingRowColors(true);
	setRootIsDecorated(true);
	setUniformRowHeights(true);
	header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
	header()->setStretchLastSection(true);
	connect(this, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem* pCurrent, QTreeWidgetItem*)
	{
		if (m_selectionCallback)
			m_selectionCallback(m_items.key(pCurrent, nullptr));
	});
}

QVarBlockPropertyTree::~QVarBlockPropertyTree()
{
	DetachVariables();
}

void QVarBlockPropertyTree::SetVarBlock(CVarBlock* pVarBlock)
{
	DetachVariables();
	m_pVarBlock = pVarBlock;
	m_replacementBlocks.clear();
	m_modifiedVariables.clear();
	Rebuild();
}

void QVarBlockPropertyTree::ReplaceVarBlock(IVariable* pParentVariable, CVarBlock* pVarBlock)
{
	if (!pParentVariable)
		return;

	if (pVarBlock)
		m_replacementBlocks.insert(pParentVariable, pVarBlock);
	else
		m_replacementBlocks.remove(pParentVariable);
	Rebuild();
}

void QVarBlockPropertyTree::Clear()
{
	DetachVariables();
	m_pVarBlock = nullptr;
	m_modifiedVariables.clear();
	m_replacementBlocks.clear();
	QTreeWidget::clear();
	m_items.clear();
	m_editors.clear();
}

void QVarBlockPropertyTree::Flush()
{
	QWidget* pFocusWidget = QApplication::focusWidget();
	if (pFocusWidget && isAncestorOf(pFocusWidget))
		pFocusWidget->clearFocus();
}

void QVarBlockPropertyTree::ReloadValues()
{
	m_modifiedVariables.clear();
	m_updatingEditors = true;
	for (IVariable* pVariable : m_trackedVariables)
	{
		UpdateEditor(pVariable);
		if (QTreeWidgetItem* pItem = m_items.value(pVariable, nullptr))
		{
			QFont font = pItem->font(0);
			font.setBold((pVariable->GetFlags() & IVariable::UI_BOLD) != 0);
			pItem->setFont(0, font);
			pItem->setFont(1, font);
		}
	}
	m_updatingEditors = false;
	ApplyModifiedFilter();
}

void QVarBlockPropertyTree::ClearSelection()
{
	clearSelection();
	setCurrentItem(nullptr);
}

void QVarBlockPropertyTree::SetRootName(const QString& rootName)
{
	headerItem()->setText(0, rootName);
}

void QVarBlockPropertyTree::SetScriptDefault(IVariable* pVariable, const char* pDefaultValue)
{
	QTreeWidgetItem* pItem = m_items.value(pVariable, nullptr);
	if (!pItem)
		return;

	QString toolTip = QString::fromUtf8(pVariable->GetDescription());
	if (pDefaultValue && pDefaultValue[0])
	{
		if (!toolTip.isEmpty())
			toolTip += QLatin1String("\n\n");
		toolTip += tr("Script default: %1").arg(QString::fromUtf8(pDefaultValue));
	}
	pItem->setToolTip(0, toolTip);
	pItem->setToolTip(1, toolTip);
}

bool QVarBlockPropertyTree::ContainsVariable(IVariable* pVariable) const
{
	return m_items.contains(pVariable);
}

void QVarBlockPropertyTree::SelectVariable(IVariable* pVariable)
{
	QTreeWidgetItem* pItem = m_items.value(pVariable, nullptr);
	if (!pItem)
		return;

	setCurrentItem(pItem);
	scrollToItem(pItem);
	if (QWidget* pEditor = m_editors.value(pVariable, nullptr))
		pEditor->setFocus();
}

void QVarBlockPropertyTree::SetVariableExpanded(IVariable* pVariable, bool expanded)
{
	if (QTreeWidgetItem* pItem = m_items.value(pVariable, nullptr))
		pItem->setExpanded(expanded);
}

IVariable* QVarBlockPropertyTree::GetSelectedVariable() const
{
	return m_items.key(currentItem(), nullptr);
}

IVariable* QVarBlockPropertyTree::GetParentVariable(IVariable* pVariable) const
{
	QTreeWidgetItem* pItem = m_items.value(pVariable, nullptr);
	return pItem && pItem->parent() ? m_items.key(pItem->parent(), nullptr) : nullptr;
}

void QVarBlockPropertyTree::SetReadOnly(bool readOnly)
{
	if (m_readOnly == readOnly)
		return;
	m_readOnly = readOnly;
	Rebuild();
}

void QVarBlockPropertyTree::SetDisplayOnlyModified(bool displayOnlyModified)
{
	if (m_displayOnlyModified == displayOnlyModified)
		return;
	m_displayOnlyModified = displayOnlyModified;
	m_updatingEditors = true;
	for (IVariable* pVariable : m_trackedVariables)
		UpdateEditor(pVariable);
	m_updatingEditors = false;
	ApplyModifiedFilter();
}

void QVarBlockPropertyTree::SetUpdatesEnabled(bool enabled)
{
	m_updatesEnabled = enabled;
}

void QVarBlockPropertyTree::SetUpdateCallback(std::function<void(IVariable*)> callback)
{
	m_updateCallback = std::move(callback);
}

void QVarBlockPropertyTree::SetSelectionCallback(std::function<void(IVariable*)> callback)
{
	m_selectionCallback = std::move(callback);
}

void QVarBlockPropertyTree::SetUndoCallback(std::function<void(IVariable*)> callback)
{
	m_undoCallback = std::move(callback);
}

void QVarBlockPropertyTree::SetEnterCallback(std::function<void()> callback)
{
	m_enterCallback = std::move(callback);
}

bool QVarBlockPropertyTree::eventFilter(QObject* pWatched, QEvent* pEvent)
{
	if (pEvent->type() == QEvent::KeyPress)
	{
		auto* pKeyEvent = static_cast<QKeyEvent*>(pEvent);
		if ((pKeyEvent->key() == Qt::Key_Return || pKeyEvent->key() == Qt::Key_Enter) && m_enterCallback)
		{
			m_enterCallback();
			return true;
		}
	}
	return QTreeWidget::eventFilter(pWatched, pEvent);
}

int QVarBlockPropertyTree::GetVisibleHeight() const
{
	int visibleItems = 0;
	std::function<void(const QTreeWidgetItem*)> countVisible = [&](const QTreeWidgetItem* pItem)
	{
		if (!pItem || pItem->isHidden())
			return;
		++visibleItems;
		if (pItem->isExpanded())
		{
			for (int i = 0; i < pItem->childCount(); ++i)
				countVisible(pItem->child(i));
		}
	};

	for (int i = 0; i < topLevelItemCount(); ++i)
		countVisible(topLevelItem(i));

	const int rowHeight = qMax(20, fontMetrics().height() + 6);
	return header()->sizeHint().height() + visibleItems * rowHeight + frameWidth() * 2;
}

void QVarBlockPropertyTree::Rebuild()
{
	DetachVariables();
	QTreeWidget::clear();
	m_items.clear();
	m_editors.clear();

	if (!m_pVarBlock)
		return;

	m_updatingEditors = true;
	for (int i = 0; i < m_pVarBlock->GetNumVariables(); ++i)
		AddVariable(m_pVarBlock->GetVariable(i), nullptr);
	m_updatingEditors = false;
	expandAll();
	ApplyModifiedFilter();
}

void QVarBlockPropertyTree::DetachVariables()
{
	for (const IVariablePtr& pVariable : m_variables)
	{
		if (pVariable)
			pVariable->RemoveOnSetCallback(functor(*this, &QVarBlockPropertyTree::OnVariableChanged));
	}
	m_variables.clear();
	m_trackedVariables.clear();
}

void QVarBlockPropertyTree::AddVariable(IVariable* pVariable, QTreeWidgetItem* pParent)
{
	if (!pVariable || (pVariable->GetFlags() & IVariable::UI_INVISIBLE))
		return;

	TrackVariable(pVariable);

	QTreeWidgetItem* pItem = pParent ? new QTreeWidgetItem(pParent) : new QTreeWidgetItem(this);
	pItem->setText(0, GetVariableName(pVariable));
	pItem->setToolTip(0, QString::fromUtf8(pVariable->GetDescription()));
	pItem->setToolTip(1, QString::fromUtf8(pVariable->GetDescription()));
	QFont font = pItem->font(0);
	font.setBold((pVariable->GetFlags() & IVariable::UI_BOLD) != 0);
	pItem->setFont(0, font);
	pItem->setFont(1, font);
	m_items.insert(pVariable, pItem);

	const CVarBlockPtr replacementBlock = m_replacementBlocks.value(pVariable);
	const int childCount = replacementBlock ? replacementBlock->GetNumVariables() : pVariable->GetNumVariables();
	if (childCount > 0)
	{
		for (int i = 0; i < childCount; ++i)
			AddVariable(replacementBlock ? replacementBlock->GetVariable(i) : pVariable->GetVariable(i), pItem);
		pItem->setExpanded((pVariable->GetFlags() & IVariable::UI_COLLAPSED) == 0);
		return;
	}

	QWidget* pEditor = CreateEditor(pVariable);
	if (pEditor)
	{
		pEditor->installEventFilter(this);
		for (QWidget* pChild : pEditor->findChildren<QWidget*>())
			pChild->installEventFilter(this);
		m_editors.insert(pVariable, pEditor);
		setItemWidget(pItem, 1, pEditor);
	}
}

void QVarBlockPropertyTree::TrackVariable(IVariable* pVariable)
{
	if (m_trackedVariables.contains(pVariable))
		return;
	m_trackedVariables.insert(pVariable);
	m_variables.emplace_back(pVariable);
	pVariable->AddOnSetCallback(functor(*this, &QVarBlockPropertyTree::OnVariableChanged));
}

QWidget* QVarBlockPropertyTree::CreateEditor(IVariable* pVariable)
{
	const bool enabled = !m_readOnly && !(pVariable->GetFlags() & IVariable::UI_DISABLED);
	const QString displayValue = QString::fromUtf8(pVariable->GetDisplayValue().c_str());

	if (IVarEnumList* pEnumList = pVariable->GetEnumList())
	{
		auto* pCombo = new QComboBox(this);
		for (uint i = 0; i < 4096; ++i)
		{
			const char* pName = pEnumList->GetItemName(i);
			if (!pName)
				break;
			pCombo->addItem(QString::fromUtf8(pName));
		}
		pCombo->setCurrentIndex(pCombo->findText(displayValue));
		pCombo->setEnabled(enabled);
		connect(pCombo, qOverload<int>(&QComboBox::activated), this, [this, pVariable, pCombo](int)
		{
			CommitDisplayValue(pVariable, pCombo->currentText());
		});
		return pCombo;
	}

	if (pVariable->GetType() == IVariable::BOOL)
	{
		bool value = false;
		pVariable->Get(value);
		auto* pCheckBox = new QCheckBox(this);
		pCheckBox->setChecked(value);
		pCheckBox->setEnabled(enabled);
		connect(pCheckBox, &QCheckBox::toggled, this, [this, pVariable](bool checked)
		{
			if (!m_updatingEditors)
			{
				bool previousValue = false;
				pVariable->Get(previousValue);
				if (previousValue != checked)
				{
					if (m_undoCallback)
						m_undoCallback(pVariable);
					pVariable->Set(checked);
				}
			}
		});
		return pCheckBox;
	}

	if (pVariable->GetType() == IVariable::INT && pVariable->GetDataType() == IVariable::DT_SIMPLE)
	{
		int value = 0;
		pVariable->Get(value);
		float minimum = 0.0f;
		float maximum = 0.0f;
		float step = 1.0f;
		bool hardMinimum = false;
		bool hardMaximum = false;
		pVariable->GetLimits(minimum, maximum, step, hardMinimum, hardMaximum);
		auto* pSpinBox = new QSpinBox(this);
		pSpinBox->setRange(hardMinimum ? static_cast<int>(minimum) : std::numeric_limits<int>::lowest(),
		                   hardMaximum ? static_cast<int>(maximum) : std::numeric_limits<int>::max());
		pSpinBox->setSingleStep(qMax(1, static_cast<int>(step)));
		pSpinBox->setValue(value);
		pSpinBox->setEnabled(enabled);
		connect(pSpinBox, &QSpinBox::editingFinished, this, [this, pVariable, pSpinBox]()
		{
			if (!m_updatingEditors)
			{
				int previousValue = 0;
				pVariable->Get(previousValue);
				if (previousValue != pSpinBox->value())
				{
					if (m_undoCallback)
						m_undoCallback(pVariable);
					pVariable->Set(pSpinBox->value());
				}
			}
		});
		return pSpinBox;
	}

	if (pVariable->GetType() == IVariable::FLOAT && pVariable->GetDataType() == IVariable::DT_SIMPLE)
	{
		float value = 0.0f;
		pVariable->Get(value);
		float minimum = 0.0f;
		float maximum = 0.0f;
		float step = 0.01f;
		bool hardMinimum = false;
		bool hardMaximum = false;
		pVariable->GetLimits(minimum, maximum, step, hardMinimum, hardMaximum);
		auto* pSpinBox = new QDoubleSpinBox(this);
		pSpinBox->setDecimals(6);
		pSpinBox->setRange(hardMinimum ? minimum : -1.0e12, hardMaximum ? maximum : 1.0e12);
		pSpinBox->setSingleStep(step > 0.0f ? step : 0.01f);
		pSpinBox->setValue(value);
		pSpinBox->setEnabled(enabled);
		connect(pSpinBox, &QDoubleSpinBox::editingFinished, this, [this, pVariable, pSpinBox]()
		{
			if (!m_updatingEditors)
			{
				float previousValue = 0.0f;
				pVariable->Get(previousValue);
				const float newValue = static_cast<float>(pSpinBox->value());
				if (previousValue != newValue)
				{
					if (m_undoCallback)
						m_undoCallback(pVariable);
					pVariable->Set(newValue);
				}
			}
		});
		return pSpinBox;
	}

	if (const char* pSelectorType = GetResourceSelectorType(pVariable))
	{
		auto* pContainer = new QWidget(this);
		auto* pLayout = new QHBoxLayout(pContainer);
		pLayout->setContentsMargins(0, 0, 0, 0);
		pLayout->setSpacing(2);
		auto* pLineEdit = new QLineEdit(displayValue, pContainer);
		auto* pBrowseButton = new QToolButton(pContainer);
		pBrowseButton->setText(QStringLiteral("..."));
		pLineEdit->setEnabled(enabled);
		pBrowseButton->setEnabled(enabled);
		pLayout->addWidget(pLineEdit, 1);
		pLayout->addWidget(pBrowseButton);
		connect(pLineEdit, &QLineEdit::textEdited, pLineEdit, [pLineEdit]()
		{
			pLineEdit->setProperty("userEdited", true);
		});
		connect(pLineEdit, &QLineEdit::editingFinished, this, [this, pVariable, pLineEdit]()
		{
			if (pLineEdit->property("userEdited").toBool())
			{
				pLineEdit->setProperty("userEdited", false);
				CommitDisplayValue(pVariable, pLineEdit->text());
			}
		});
		connect(pBrowseButton, &QToolButton::clicked, this, [this, pVariable, pLineEdit, pSelectorType]()
		{
			IResourceSelectorHost* pHost = GetIEditor()->GetResourceSelectorHost();
			if (!pHost)
				return;
			const QByteArray previousValue = pLineEdit->text().toUtf8();
			const SResourceSelectionResult result = pHost->SelectResource(pSelectorType, previousValue.constData(), this, pVariable->GetUserData());
			if (result.selectionAccepted)
				CommitDisplayValue(pVariable, QString::fromUtf8(result.selectedResource.c_str()));
		});
		return pContainer;
	}

	auto* pLineEdit = new QLineEdit(displayValue, this);
	pLineEdit->setEnabled(enabled);
	connect(pLineEdit, &QLineEdit::textEdited, pLineEdit, [pLineEdit]()
	{
		pLineEdit->setProperty("userEdited", true);
	});
	connect(pLineEdit, &QLineEdit::editingFinished, this, [this, pVariable, pLineEdit]()
	{
		if (pLineEdit->property("userEdited").toBool())
		{
			pLineEdit->setProperty("userEdited", false);
			CommitDisplayValue(pVariable, pLineEdit->text());
		}
	});
	return pLineEdit;
}

void QVarBlockPropertyTree::UpdateEditor(IVariable* pVariable)
{
	QWidget* pEditor = m_editors.value(pVariable, nullptr);
	if (!pEditor)
		return;

	const QString displayValue = QString::fromUtf8(pVariable->GetDisplayValue().c_str());
	if (auto* pCheckBox = qobject_cast<QCheckBox*>(pEditor))
	{
		bool value = false;
		pVariable->Get(value);
		const QSignalBlocker blocker(pCheckBox);
		pCheckBox->setTristate(false);
		pCheckBox->setChecked(value);
	}
	else if (auto* pCombo = qobject_cast<QComboBox*>(pEditor))
	{
		const QSignalBlocker blocker(pCombo);
		pCombo->setCurrentIndex(pCombo->findText(displayValue));
	}
	else if (auto* pSpinBox = qobject_cast<QSpinBox*>(pEditor))
	{
		int value = 0;
		pVariable->Get(value);
		const QSignalBlocker blocker(pSpinBox);
		pSpinBox->setValue(value);
		if (auto* pLineEdit = pSpinBox->findChild<QLineEdit*>())
			pLineEdit->setPlaceholderText(QString());
	}
	else if (auto* pSpinBox = qobject_cast<QDoubleSpinBox*>(pEditor))
	{
		float value = 0.0f;
		pVariable->Get(value);
		const QSignalBlocker blocker(pSpinBox);
		pSpinBox->setValue(value);
		if (auto* pLineEdit = pSpinBox->findChild<QLineEdit*>())
			pLineEdit->setPlaceholderText(QString());
	}
	else if (auto* pLineEdit = qobject_cast<QLineEdit*>(pEditor))
	{
		const QSignalBlocker blocker(pLineEdit);
		pLineEdit->setProperty("userEdited", false);
		pLineEdit->setPlaceholderText(QString());
		pLineEdit->setText(displayValue);
	}
	else if (auto* pLineEdit = pEditor->findChild<QLineEdit*>())
	{
		const QSignalBlocker blocker(pLineEdit);
		pLineEdit->setProperty("userEdited", false);
		pLineEdit->setPlaceholderText(QString());
		pLineEdit->setText(displayValue);
	}
}

void QVarBlockPropertyTree::CommitDisplayValue(IVariable* pVariable, const QString& value)
{
	if (m_updatingEditors || m_readOnly || (pVariable->GetFlags() & IVariable::UI_DISABLED))
		return;
	if (QString::fromUtf8(pVariable->GetDisplayValue().c_str()) == value)
		return;
	if (m_undoCallback)
		m_undoCallback(pVariable);
	const QByteArray utf8Value = value.toUtf8();
	pVariable->SetDisplayValue(utf8Value.constData());
}

void QVarBlockPropertyTree::OnVariableChanged(IVariable* pVariable)
{
	m_modifiedVariables.insert(pVariable);
	m_updatingEditors = true;
	UpdateEditor(pVariable);
	m_updatingEditors = false;
	ApplyModifiedFilter();
	if (m_updatesEnabled && m_updateCallback)
		m_updateCallback(pVariable);
}

void QVarBlockPropertyTree::ApplyModifiedFilter()
{
	for (auto item = m_items.cbegin(); item != m_items.cend(); ++item)
		item.value()->setHidden(false);

	if (!m_displayOnlyModified)
		return;

	for (IVariable* pVariable : m_trackedVariables)
	{
		if (!m_modifiedVariables.contains(pVariable))
			ClearUnmodifiedEditor(pVariable);
	}
}

void QVarBlockPropertyTree::ClearUnmodifiedEditor(IVariable* pVariable)
{
	QWidget* pEditor = m_editors.value(pVariable, nullptr);
	if (!pEditor)
		return;

	const QSignalBlocker blocker(pEditor);
	if (auto* pCheckBox = qobject_cast<QCheckBox*>(pEditor))
	{
		pCheckBox->setTristate(true);
		pCheckBox->setCheckState(Qt::PartiallyChecked);
	}
	else if (auto* pCombo = qobject_cast<QComboBox*>(pEditor))
	{
		pCombo->setCurrentIndex(-1);
	}
	else if (auto* pLineEdit = qobject_cast<QLineEdit*>(pEditor))
	{
		pLineEdit->setProperty("userEdited", false);
		pLineEdit->clear();
		pLineEdit->setPlaceholderText(tr("<Multiple Values>"));
	}
	else if (auto* pLineEdit = pEditor->findChild<QLineEdit*>())
	{
		const QSignalBlocker lineEditBlocker(pLineEdit);
		pLineEdit->setProperty("userEdited", false);
		pLineEdit->clear();
		pLineEdit->setPlaceholderText(tr("<Multiple Values>"));
	}
}
