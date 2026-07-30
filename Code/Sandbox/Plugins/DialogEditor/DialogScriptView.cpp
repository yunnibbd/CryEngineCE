// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "DialogScriptView.h"
#include "DialogEditorDialog.h"

#include "Controls/QuestionDialog.h"
#include "IResourceSelectorHost.h"
#include "Objects/BaseObject.h"

#include <CryAnimation/ICryAnimation.h>
#include <CryAnimation/IFacialAnimation.h>
#include <CryAudio/IObject.h>
#include <CryGame/IGameFramework.h>
#include <CryMath/Cry_Camera.h>
#include <CrySystem/ISystem.h>
#include <ICryMannequin.h>

#include <QAbstractItemView>
#include <QComboBox>
#include <QDropEvent>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMouseEvent>
#include <QResizeEvent>
#include <QToolButton>

CryAudio::ControlId CDialogScriptView::ms_currentPlayLine = CryAudio::InvalidControlId;

CDialogScriptView::CDialogScriptView(QWidget* pParent)
	: QTableWidget(pParent)
	, m_pScript(nullptr)
	, m_pDialogEditor(nullptr)
	, m_pEmptyLabel(new QLabel(viewport()))
	, m_modified(false)
	, m_editable(false)
	, m_updating(false)
	, m_pIAudioObject(nullptr)
{
	setColumnCount(eColumnCount);
	setHorizontalHeaderLabels({ tr("Line"), tr("Actor"), tr("AudioID"), tr("Sync"), tr("EP"), tr("Type"),
		tr("Animation"), tr("FacialExpr."), tr("Weight"), tr("Fade"), tr("Sticky"), tr("LookAt"),
		tr("Delay"), tr("Description") });

	horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
	horizontalHeader()->setStretchLastSection(true);
	horizontalHeader()->setContextMenuPolicy(Qt::CustomContextMenu);
	verticalHeader()->setVisible(false);
	verticalHeader()->setDefaultSectionSize(24);
	setColumnWidth(eColLine, 45);
	setColumnWidth(eColActor, 75);
	setColumnWidth(eColSoundName, 170);
	setColumnWidth(eColAnimStopWithSound, 45);
	setColumnWidth(eColAnimUseEx, 40);
	setColumnWidth(eColAnimType, 70);
	setColumnWidth(eColAnimName, 130);
	setColumnWidth(eColFacialExpression, 130);
	setColumnWidth(eColFacialWeight, 65);
	setColumnWidth(eColFacialFadeTime, 65);
	setColumnWidth(eColLookAtSticky, 55);
	setColumnWidth(eColLookAtTarget, 80);
	setColumnWidth(eColDelay, 65);
	setColumnWidth(eColDesc, 180);

	setSelectionBehavior(QAbstractItemView::SelectRows);
	setSelectionMode(QAbstractItemView::SingleSelection);
	setAlternatingRowColors(true);
	setSortingEnabled(false);
	setContextMenuPolicy(Qt::CustomContextMenu);
	setDragDropOverwriteMode(false);
	setDropIndicatorShown(true);
	setDefaultDropAction(Qt::MoveAction);

	m_pEmptyLabel->setAlignment(Qt::AlignCenter);
	m_pEmptyLabel->setWordWrap(true);
	m_pEmptyLabel->setAttribute(Qt::WA_TransparentForMouseEvents);

	m_columnHelp.resize(eColumnCount);
	m_columnHelp[eColLine] = tr("Current line. Drag a selected row to reorder it. Double-click the line number to play or stop its sound.");
	m_columnHelp[eColActor] = tr("Actor for this line. Any entity can be assigned as an actor by the Dialog:PlayDialog Flow Graph node.");
	m_columnHelp[eColSoundName] = tr("Audio trigger to execute. If specified, Delay is relative to the end of the sound.");
	m_columnHelp[eColAnimStopWithSound] = tr("Stop the animation when the sound ends.");
	m_columnHelp[eColAnimUseEx] = tr("Use exact positioning to play the animation. The exact-positioning target is the LookAt target.");
	m_columnHelp[eColAnimType] = tr("Signal is a one-shot animation; Action is a looping animation.");
	m_columnHelp[eColAnimName] = tr("Animation signal or action name. Select a reference entity before browsing.");
	m_columnHelp[eColFacialExpression] = tr("Facial expression. Use #RESET# to restore the default expression.");
	m_columnHelp[eColFacialWeight] = tr("Facial-expression weight in the range 0 to 1.");
	m_columnHelp[eColFacialFadeTime] = tr("Facial-expression fade-in time in seconds.");
	m_columnHelp[eColLookAtSticky] = tr("Keep applying the LookAt target. Select #RESET# as the target to disable sticky LookAt.");
	m_columnHelp[eColLookAtTarget] = tr("Actor to look at before talking or animating.");
	m_columnHelp[eColDelay] = tr("Delay in seconds before advancing. With audio this is relative to the end of the sound.");
	m_columnHelp[eColDesc] = tr("Description of the line.");

	connect(this, &QTableWidget::itemChanged, this, [this](QTableWidgetItem* pItem) { OnItemChanged(pItem); });
	connect(this, &QTableWidget::currentCellChanged, this, [this](int row, int column, int previousRow, int previousColumn)
	{
		OnCurrentCellChanged(row, column, previousRow, previousColumn);
	});
	connect(this, &QTableWidget::cellDoubleClicked, this, [this](int row, int column) { OnCellDoubleClicked(row, column); });
	connect(this, &QWidget::customContextMenuRequested, this, [this](const QPoint& position) { OnContextMenu(position); });
	connect(horizontalHeader(), &QWidget::customContextMenuRequested, this, [this](const QPoint& position) { OnHeaderContextMenu(position); });

	UpdateNoItemText();

	if (gEnv && gEnv->pAudioSystem)
	{
		CryAudio::SCreateObjectData const objectData("Dialog Lines trigger preview", CryAudio::EOcclusionType::Ignore);
		m_pIAudioObject = gEnv->pAudioSystem->CreateObject(objectData);
		gEnv->pAudioSystem->AddRequestListener(&CDialogScriptView::OnAudioTriggerFinished, m_pIAudioObject, CryAudio::ESystemEvents::TriggerFinished);
	}
}

CDialogScriptView::~CDialogScriptView()
{
	StopSound();
	if (m_pIAudioObject && gEnv && gEnv->pAudioSystem)
	{
		gEnv->pAudioSystem->RemoveRequestListener(&CDialogScriptView::OnAudioTriggerFinished, m_pIAudioObject);
		gEnv->pAudioSystem->ReleaseObject(m_pIAudioObject);
	}
}

void CDialogScriptView::SetDialogEditor(CDialogEditorDialog* pDialogEditor)
{
	m_pDialogEditor = pDialogEditor;
}

void CDialogScriptView::SetScript(CEditorDialogScript* pScript)
{
	StopSound();
	m_pScript = pScript;
	m_lines.clear();
	if (m_pScript)
	{
		m_lines.reserve(m_pScript->GetNumLines());
		for (int i = 0; i < m_pScript->GetNumLines(); ++i)
			m_lines.push_back(*m_pScript->GetLine(i));
	}
	Reload();
	SetModified(false);
	UpdateHelp(currentColumn());
}

void CDialogScriptView::SetModified(bool modified)
{
	m_modified = modified;
	if (m_pDialogEditor)
		m_pDialogEditor->NotifyChange(m_pScript, m_modified);
}

void CDialogScriptView::SaveToScript()
{
	if (!m_pScript)
		return;

	m_pScript->RemoveAll();
	for (const CEditorDialogScript::SScriptLine& line : m_lines)
		m_pScript->AddLine(line);
}

void CDialogScriptView::AllowEdit(bool allow)
{
	if (m_editable == allow)
		return;
	m_editable = allow;
	setEditTriggers(m_editable ? QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed | QAbstractItemView::SelectedClicked : QAbstractItemView::NoEditTriggers);
	setDragEnabled(m_editable);
	setAcceptDrops(m_editable);
	setDragDropMode(m_editable ? QAbstractItemView::InternalMove : QAbstractItemView::NoDragDrop);
	Reload();
}

bool CDialogScriptView::CanAddLine() const
{
	return m_editable && m_pScript;
}

bool CDialogScriptView::CanDeleteLine() const
{
	return CanAddLine() && currentRow() >= 0;
}

void CDialogScriptView::AddLine(bool forceEnd)
{
	if (!CanAddLine())
		return;

	int row = static_cast<int>(m_lines.size());
	if (!forceEnd && currentRow() >= 0)
		row = currentRow() + 1;
	m_lines.insert(m_lines.begin() + row, CEditorDialogScript::SScriptLine());
	Reload();
	setCurrentCell(row, eColActor);
	SetModified(true);
}

void CDialogScriptView::DeleteSelectedLines()
{
	if (!CanDeleteLine())
		return;
	if (CQuestionDialog::SQuestion(tr("Delete Dialog Line"), tr("Delete current line?")) != QDialogButtonBox::Yes)
		return;

	const int row = currentRow();
	m_lines.erase(m_lines.begin() + row);
	Reload();
	if (!m_lines.empty())
		setCurrentCell(std::min(row, static_cast<int>(m_lines.size()) - 1), eColLine);
	SetModified(true);
}

void CDialogScriptView::Reload()
{
	const int previousRow = currentRow();
	m_updating = true;
	setRowCount(0);
	setRowCount(static_cast<int>(m_lines.size()));
	for (int row = 0; row < rowCount(); ++row)
		PopulateRow(row);
	m_updating = false;
	UpdateNoItemText();
	if (previousRow >= 0 && rowCount() > 0)
		setCurrentCell(std::min(previousRow, rowCount() - 1), std::max(0, currentColumn()));
}

void CDialogScriptView::PopulateRow(int row)
{
	CEditorDialogScript::SScriptLine& line = m_lines[row];

	auto makeItem = [this](const QString& text, bool editable)
	{
		auto* pItem = new QTableWidgetItem(text);
		Qt::ItemFlags flags = Qt::ItemIsSelectable | Qt::ItemIsEnabled;
		if (editable && m_editable)
			flags |= Qt::ItemIsEditable;
		pItem->setFlags(flags);
		return pItem;
	};
	auto makeCheckItem = [this](bool checked)
	{
		auto* pItem = new QTableWidgetItem;
		Qt::ItemFlags flags = Qt::ItemIsSelectable | Qt::ItemIsEnabled;
		if (m_editable)
			flags |= Qt::ItemIsUserCheckable;
		pItem->setFlags(flags);
		pItem->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
		pItem->setTextAlignment(Qt::AlignCenter);
		return pItem;
	};

	auto* pLine = makeItem(QString::number(row + 1), false);
	pLine->setTextAlignment(Qt::AlignCenter);
	setItem(row, eColLine, pLine);

	auto* pActor = new QComboBox(this);
	for (int actor = 0; actor < CEditorDialogScript::MAX_ACTORS; ++actor)
		pActor->addItem(tr("Actor%1").arg(actor + 1), actor);
	pActor->setCurrentIndex(std::min<int>(line.m_actor, CEditorDialogScript::MAX_ACTORS - 1));
	pActor->setEnabled(m_editable);
	connect(pActor, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this, [this, row, pActor](int index)
	{
		if (!m_updating && row < static_cast<int>(m_lines.size()) && index >= 0)
		{
			m_lines[row].m_actor = static_cast<CEditorDialogScript::TActorID>(pActor->itemData(index).toUInt());
			SetModified(true);
		}
	});
	setCellWidget(row, eColActor, pActor);

	CreateResourceEditor(row, eColSoundName, line.m_audioTriggerName);
	setItem(row, eColAnimStopWithSound, makeCheckItem(line.m_flagSoundStopsAnim));
	setItem(row, eColAnimUseEx, makeCheckItem(line.m_flagAGEP));

	auto* pAnimType = new QComboBox(this);
	pAnimType->addItem(tr("Action"), false);
	pAnimType->addItem(tr("Signal"), true);
	pAnimType->setCurrentIndex(line.m_flagAGSignal ? 1 : 0);
	pAnimType->setEnabled(m_editable);
	connect(pAnimType, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this, [this, row, pAnimType](int index)
	{
		if (!m_updating && row < static_cast<int>(m_lines.size()) && index >= 0)
		{
			m_lines[row].m_flagAGSignal = pAnimType->itemData(index).toBool();
			SetModified(true);
		}
	});
	setCellWidget(row, eColAnimType, pAnimType);

	CreateResourceEditor(row, eColAnimName, line.m_anim);
	CreateResourceEditor(row, eColFacialExpression, line.m_facial);
	setItem(row, eColFacialWeight, makeItem(QString::number(line.m_facialWeight, 'f', 2), true));
	setItem(row, eColFacialFadeTime, makeItem(QString::number(line.m_facialFadeTime, 'f', 2), true));
	setItem(row, eColLookAtSticky, makeCheckItem(line.m_flagLookAtSticky));

	auto* pLookAt = new QComboBox(this);
	pLookAt->addItem(tr("---"), static_cast<uint>(CEditorDialogScript::NO_ACTOR_ID));
	pLookAt->addItem(tr("#RESET#"), static_cast<uint>(CEditorDialogScript::STICKY_LOOKAT_RESET_ID));
	for (int actor = 0; actor < CEditorDialogScript::MAX_ACTORS; ++actor)
		pLookAt->addItem(tr("Actor%1").arg(actor + 1), actor);
	for (int i = 0; i < pLookAt->count(); ++i)
	{
		if (pLookAt->itemData(i).toUInt() == line.m_lookatActor)
		{
			pLookAt->setCurrentIndex(i);
			break;
		}
	}
	pLookAt->setEnabled(m_editable);
	connect(pLookAt, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this, [this, row, pLookAt](int index)
	{
		if (!m_updating && row < static_cast<int>(m_lines.size()) && index >= 0)
		{
			m_lines[row].m_lookatActor = static_cast<CEditorDialogScript::TActorID>(pLookAt->itemData(index).toUInt());
			SetModified(true);
		}
	});
	setCellWidget(row, eColLookAtTarget, pLookAt);

	setItem(row, eColDelay, makeItem(QString::number(line.m_delay, 'f', 2), true));
	setItem(row, eColDesc, makeItem(QString::fromLocal8Bit(line.m_desc.c_str()), true));
}

void CDialogScriptView::CreateResourceEditor(int row, EColumn column, const string& value)
{
	auto* pContainer = new QWidget(this);
	auto* pLayout = new QHBoxLayout(pContainer);
	auto* pEdit = new QLineEdit(QString::fromLocal8Bit(value.c_str()), pContainer);
	auto* pBrowse = new QToolButton(pContainer);
	pLayout->setContentsMargins(0, 0, 0, 0);
	pLayout->setSpacing(1);
	pBrowse->setText("...");
	pBrowse->setToolTip(tr("Browse"));
	pEdit->setEnabled(m_editable);
	pBrowse->setEnabled(m_editable);
	pLayout->addWidget(pEdit);
	pLayout->addWidget(pBrowse);

	connect(pEdit, &QLineEdit::editingFinished, this, [this, row, column, pEdit]()
	{
		if (m_updating || row >= static_cast<int>(m_lines.size()))
			return;
		const QByteArray text = pEdit->text().toLocal8Bit();
		string* pValue = nullptr;
		switch (column)
		{
		case eColSoundName: pValue = &m_lines[row].m_audioTriggerName; break;
		case eColAnimName: pValue = &m_lines[row].m_anim; break;
		case eColFacialExpression: pValue = &m_lines[row].m_facial; break;
		default: break;
		}
		if (pValue && *pValue != text.constData())
		{
			*pValue = text.constData();
			SetModified(true);
		}
	});
	connect(pBrowse, &QToolButton::clicked, this, [this, row, column]()
	{
		switch (column)
		{
		case eColSoundName: BrowseAudioTrigger(row); break;
		case eColAnimName: BrowseAG(row); break;
		case eColFacialExpression: BrowseFacial(row); break;
		default: break;
		}
	});
	setCellWidget(row, column, pContainer);
}

void CDialogScriptView::OnItemChanged(QTableWidgetItem* pItem)
{
	if (m_updating || !pItem || !m_editable)
		return;
	const int row = pItem->row();
	if (row < 0 || row >= static_cast<int>(m_lines.size()))
		return;

	CEditorDialogScript::SScriptLine& line = m_lines[row];
	bool changed = true;
	switch (pItem->column())
	{
	case eColAnimStopWithSound: line.m_flagSoundStopsAnim = pItem->checkState() == Qt::Checked; break;
	case eColAnimUseEx: line.m_flagAGEP = pItem->checkState() == Qt::Checked; break;
	case eColFacialWeight:
		line.m_facialWeight = pItem->text().toFloat();
		break;
	case eColFacialFadeTime:
		line.m_facialFadeTime = pItem->text().toFloat();
		break;
	case eColLookAtSticky: line.m_flagLookAtSticky = pItem->checkState() == Qt::Checked; break;
	case eColDelay:
		line.m_delay = pItem->text().toFloat();
		break;
	case eColDesc:
		line.m_desc = pItem->text().toLocal8Bit().constData();
		break;
	default:
		changed = false;
		break;
	}
	if (changed)
		SetModified(true);
}

void CDialogScriptView::OnCurrentCellChanged(int, int currentColumn, int, int)
{
	UpdateHelp(currentColumn);
	if (m_pDialogEditor)
		m_pDialogEditor->UpdateActions();
}

void CDialogScriptView::OnCellDoubleClicked(int row, int column)
{
	if (column == eColLine)
		PlayLine(row);
}

void CDialogScriptView::OnContextMenu(const QPoint& position)
{
	QMenu menu(this);
	QAction* pAdd = menu.addAction(tr("Add Line"));
	pAdd->setEnabled(CanAddLine());
	QAction* pDuplicate = menu.addAction(tr("Duplicate Line"));
	pDuplicate->setEnabled(CanDeleteLine());
	QAction* pDelete = menu.addAction(tr("Delete Line"));
	pDelete->setEnabled(CanDeleteLine());

	QAction* pBrowse = nullptr;
	const int column = currentColumn();
	if (CanDeleteLine() && (column == eColSoundName || column == eColAnimName || column == eColFacialExpression))
	{
		menu.addSeparator();
		pBrowse = menu.addAction(tr("Browse..."));
	}

	QAction* pChosen = menu.exec(viewport()->mapToGlobal(position));
	if (pChosen == pAdd)
		AddLine(false);
	else if (pChosen == pDuplicate)
	{
		const int row = currentRow();
		m_lines.insert(m_lines.begin() + row + 1, m_lines[row]);
		Reload();
		setCurrentCell(row + 1, eColLine);
		SetModified(true);
	}
	else if (pChosen == pDelete)
		DeleteSelectedLines();
	else if (pChosen == pBrowse)
	{
		if (column == eColSoundName)
			BrowseAudioTrigger(currentRow());
		else if (column == eColAnimName)
			BrowseAG(currentRow());
		else if (column == eColFacialExpression)
			BrowseFacial(currentRow());
	}
}

void CDialogScriptView::OnHeaderContextMenu(const QPoint& position)
{
	QMenu menu(this);
	for (int column = 0; column < columnCount(); ++column)
	{
		QAction* pAction = menu.addAction(horizontalHeaderItem(column)->text());
		pAction->setCheckable(true);
		pAction->setChecked(!isColumnHidden(column));
		connect(pAction, &QAction::toggled, this, [this, column](bool visible) { setColumnHidden(column, !visible); });
	}
	menu.exec(horizontalHeader()->mapToGlobal(position));
}

void CDialogScriptView::UpdateNoItemText()
{
	if (m_pScript)
		m_pEmptyLabel->setText(tr("No dialog lines yet.\nDouble-click the empty area or use Add ScriptLine."));
	else
		m_pEmptyLabel->setText(tr("No dialog script selected.\nCreate a script or select one in the browser."));
	m_pEmptyLabel->setVisible(rowCount() == 0);
	m_pEmptyLabel->setGeometry(viewport()->rect());
}

void CDialogScriptView::UpdateHelp(int column)
{
	if (!m_pDialogEditor)
		return;
	if (column >= 0 && column < eColumnCount)
	{
		const QString help = QStringLiteral("[") + horizontalHeaderItem(column)->text() + QStringLiteral("]\r\n") + m_columnHelp[column];
		m_pDialogEditor->UpdateHelp(help);
	}
	else
	{
		m_pDialogEditor->UpdateHelp("");
	}
}

void CDialogScriptView::dropEvent(QDropEvent* pEvent)
{
	if (!m_editable || currentRow() < 0)
	{
		pEvent->ignore();
		return;
	}

	const int source = currentRow();
	int target = indexAt(pEvent->pos()).row();
	if (target < 0)
		target = static_cast<int>(m_lines.size());
	else if (dropIndicatorPosition() == QAbstractItemView::BelowItem)
		++target;
	if (source < target)
		--target;
	if (target == source || target < 0 || target >= static_cast<int>(m_lines.size()))
	{
		pEvent->ignore();
		return;
	}

	CEditorDialogScript::SScriptLine line = m_lines[source];
	m_lines.erase(m_lines.begin() + source);
	m_lines.insert(m_lines.begin() + target, line);
	Reload();
	setCurrentCell(target, eColLine);
	SetModified(true);
	pEvent->acceptProposedAction();
}

void CDialogScriptView::keyPressEvent(QKeyEvent* pEvent)
{
	if (pEvent->key() == Qt::Key_Delete && CanDeleteLine())
	{
		DeleteSelectedLines();
		pEvent->accept();
		return;
	}
	QTableWidget::keyPressEvent(pEvent);
}

void CDialogScriptView::mouseDoubleClickEvent(QMouseEvent* pEvent)
{
	if (!indexAt(pEvent->pos()).isValid() && CanAddLine())
	{
		AddLine(true);
		pEvent->accept();
		return;
	}
	QTableWidget::mouseDoubleClickEvent(pEvent);
}

void CDialogScriptView::resizeEvent(QResizeEvent* pEvent)
{
	QTableWidget::resizeEvent(pEvent);
	m_pEmptyLabel->setGeometry(viewport()->rect());
}

void CDialogScriptView::BrowseAudioTrigger(int row)
{
	if (!m_editable || row < 0 || row >= static_cast<int>(m_lines.size()))
		return;
	SResourceSelectorContext context;
	const string oldValue = m_lines[row].m_audioTriggerName;
	const SResourceSelectionResult result = GetIEditor()->GetResourceSelectorHost()->GetSelector("AudioTrigger")->SelectResource(context, oldValue);
	const string newValue = result.selectedResource.c_str();
	if (newValue != oldValue)
	{
		m_lines[row].m_audioTriggerName = newValue;
		SetResourceEditorText(row, eColSoundName, newValue);
		SetModified(true);
	}
}

void CDialogScriptView::BrowseFacial(int row)
{
	if (!m_editable || row < 0 || row >= static_cast<int>(m_lines.size()))
		return;
	auto warning = [](const QString& message) { CQuestionDialog::SWarning(QObject::tr("Warning"), message); };

	CBaseObject* pObject = GetIEditor()->GetSelectedObject();
	IEntity* pEntity = pObject ? pObject->GetIEntity() : nullptr;
	ICharacterInstance* pCharacter = pEntity ? pEntity->GetCharacter(0) : nullptr;
	IFacialInstance* pFacialInstance = pCharacter ? pCharacter->GetFacialInstance() : nullptr;
	IFacialModel* pFacialModel = pFacialInstance ? pFacialInstance->GetFacialModel() : nullptr;
	IFacialEffectorsLibrary* pLibrary = pFacialModel ? pFacialModel->GetLibrary() : nullptr;
	if (!pLibrary)
	{
		warning(tr("Please select an entity with facial expressions as the reference."));
		return;
	}

	struct Recurser
	{
		void Recurse(IFacialEffector* pEffector, string path, std::set<string>& items)
		{
			if (pEffector->GetType() != EFE_TYPE_GROUP)
			{
				if (!path.empty())
					path += ".";
				path += pEffector->GetName();
				items.insert(path);
				return;
			}
			if (!path.empty())
				path += ".";
			if (strcmp(pEffector->GetName(), "Root") != 0)
				path += pEffector->GetName();
			for (int i = 0; i < pEffector->GetSubEffectorCount(); ++i)
				Recurse(pEffector->GetSubEffector(i), path, items);
		}
	};

	std::set<string> itemSet;
	Recurser().Recurse(pLibrary->GetRoot(), "", itemSet);
	if (itemSet.empty())
	{
		warning(tr("The selected entity has no facial expressions."));
		return;
	}

	QStringList items;
	for (const string& item : itemSet)
		items.push_back(QString::fromLocal8Bit(item.c_str()));
	QString selected = QString::fromLocal8Bit(m_lines[row].m_facial.c_str());
	if (!selected.isEmpty())
	{
		for (const QString& item : items)
		{
			if (item.endsWith(selected, Qt::CaseInsensitive))
			{
				selected = item;
				break;
			}
		}
	}

	bool accepted = false;
	const int selectedIndex = std::max(0, items.indexOf(selected));
	selected = QInputDialog::getItem(this, tr("Choose Facial Expression"), tr("Expression:"), items, selectedIndex, false, &accepted);
	if (!accepted || selected.isEmpty())
		return;

	const int delimiter = selected.lastIndexOf('.');
	if (delimiter > 0)
		selected = selected.mid(delimiter + 1);
	const string newValue = selected.toLocal8Bit().constData();
	if (newValue != m_lines[row].m_facial)
	{
		m_lines[row].m_facial = newValue;
		SetResourceEditorText(row, eColFacialExpression, newValue);
		SetModified(true);
	}
}

void CDialogScriptView::BrowseAG(int row)
{
	if (!m_editable || row < 0 || row >= static_cast<int>(m_lines.size()))
		return;
	CBaseObject* pObject = GetIEditor()->GetSelectedObject();
	IEntity* pEntity = pObject ? pObject->GetIEntity() : nullptr;
	if (!pEntity)
	{
		CQuestionDialog::SWarning(tr("Warning"), tr("Please select an entity as the animation reference."));
		return;
	}
	if (gEnv->pGameFramework)
	{
		IActionController* pActionController = gEnv->pGameFramework->GetMannequinInterface().FindActionController(*pEntity);
		if (pActionController)
			CQuestionDialog::SWarning(tr("Warning"), tr("Dialogs do not support starting Mannequin fragments."));
	}
}

void CDialogScriptView::SetResourceEditorText(int row, EColumn column, const string& value)
{
	QWidget* pContainer = cellWidget(row, column);
	QLineEdit* pEdit = pContainer ? pContainer->findChild<QLineEdit*>() : nullptr;
	if (pEdit)
		pEdit->setText(QString::fromLocal8Bit(value.c_str()));
}

void CDialogScriptView::StopSound()
{
	if (ms_currentPlayLine != CryAudio::InvalidControlId)
	{
		if (m_pIAudioObject)
			m_pIAudioObject->StopTrigger(ms_currentPlayLine);
		ms_currentPlayLine = CryAudio::InvalidControlId;
	}
}

void CDialogScriptView::PlayLine(int index)
{
	StopSound();
	if (!m_pScript || !m_pIAudioObject || index < 0 || index >= static_cast<int>(m_lines.size()))
		return;
	const CCamera& camera = GetIEditor()->GetSystem()->GetViewCamera();
	m_pIAudioObject->SetTransformation(camera.GetMatrix());
	const CryAudio::ControlId triggerId = CryAudio::StringToId(m_lines[index].m_audioTriggerName.c_str());
	m_pIAudioObject->ExecuteTrigger(triggerId);
	ms_currentPlayLine = triggerId;
}

void CDialogScriptView::OnAudioTriggerFinished(CryAudio::SRequestInfo const* const pAudioRequestInfo)
{
	if (ms_currentPlayLine == pAudioRequestInfo->audioControlId)
		ms_currentPlayLine = CryAudio::InvalidControlId;
}
