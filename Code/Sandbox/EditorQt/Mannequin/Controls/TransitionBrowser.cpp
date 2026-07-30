// Copyright 2013-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"
#include "TransitionBrowser.h"
#include "PreviewerPage.h"

#include "../FragmentEditor.h"
#include "../MannequinBase.h"

#include "../MannTagEditorDialog.h"
#include "../MannequinDialog.h"
#include "../SequencerDopeSheetBase.h"
#include "../MannTransitionPicker.h"
#include "../MannTransitionSettings.h"
#include "Controls/QuestionDialog.h"
#include <CryString/StringUtils.h>

#include <CryGame/IGameFramework.h>
#include <ICryMannequinEditor.h>

#include <QGridLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QVBoxLayout>

const string TRANSITION_DEFAULT_FRAGMENT_ID_FILTER_TEXT("<FragmentID Filter>");
const string TRANSITION_DEFAULT_TAG_FILTER_TEXT("<Tag Filter>");
const string TRANSITION_DEFAULT_ANIM_CLIP_FILTER_TEXT("<Anim Filter>");

CTransitionBrowser::CTransitionBrowser(CTransitionEditorPage& transitionEditorPage, QWidget* pParent)
	: QWidget(pParent)
	, m_treeCtrl(this, this)
	, m_cbContext(this)
	, m_animDB(nullptr)
	, m_transitionEditorPage(transitionEditorPage)
	, m_newButton(this)
	, m_editButton(this)
	, m_copyButton(this)
	, m_deleteButton(this)
	, m_openButton(this)
	, m_swapFragmentButton(this)
	, m_swapTagButton(this)
	, m_swapAnimClipButton(this)
	, m_editFilterTagsFrom(this)
	, m_editFilterFragmentIDsFrom(this)
	, m_editFilterAnimClipFrom(this)
	, m_editFilterTagsTo(this)
	, m_editFilterFragmentIDsTo(this)
	, m_editFilterAnimClipTo(this)
	, m_context(nullptr)
	, m_scopeContextDataIdx(0)
	, m_filterAnimClipFrom(TRANSITION_DEFAULT_ANIM_CLIP_FILTER_TEXT)
	, m_filterAnimClipTo(TRANSITION_DEFAULT_ANIM_CLIP_FILTER_TEXT)
{
	BuildUi();
}

void CTransitionBrowser::BuildUi()
{
	auto* pLayout = new QVBoxLayout(this);
	pLayout->setContentsMargins(2, 2, 2, 2);
	pLayout->setSpacing(2);
	pLayout->addWidget(&m_cbContext);

	auto* pFilters = new QGridLayout();
	pFilters->addWidget(new QLabel(tr("From"), this), 0, 0);
	pFilters->addWidget(new QLabel(tr("To"), this), 0, 2);
	pFilters->addWidget(&m_editFilterFragmentIDsFrom, 1, 0);
	pFilters->addWidget(&m_swapFragmentButton, 1, 1);
	pFilters->addWidget(&m_editFilterFragmentIDsTo, 1, 2);
	pFilters->addWidget(&m_editFilterTagsFrom, 2, 0);
	pFilters->addWidget(&m_swapTagButton, 2, 1);
	pFilters->addWidget(&m_editFilterTagsTo, 2, 2);
	pFilters->addWidget(&m_editFilterAnimClipFrom, 3, 0);
	pFilters->addWidget(&m_swapAnimClipButton, 3, 1);
	pFilters->addWidget(&m_editFilterAnimClipTo, 3, 2);
	pFilters->setColumnStretch(0, 1);
	pFilters->setColumnStretch(2, 1);
	pLayout->addLayout(pFilters);
	pLayout->addWidget(&m_treeCtrl, 1);

	auto setupButton = [](QToolButton& button, const QString& text, const QString& tip)
	{
		button.setText(text);
		button.setToolTip(tip);
		button.setToolButtonStyle(Qt::ToolButtonTextOnly);
	};
	setupButton(m_swapFragmentButton, tr("↔"), tr("Swap Fragment Filters"));
	setupButton(m_swapTagButton, tr("↔"), tr("Swap Tag Filters"));
	setupButton(m_swapAnimClipButton, tr("↔"), tr("Swap Animation Filters"));
	setupButton(m_newButton, tr("New"), tr("New Transition"));
	setupButton(m_openButton, tr("Open"), tr("Open Transition"));
	setupButton(m_editButton, tr("Edit"), tr("Edit Transition"));
	setupButton(m_copyButton, tr("Copy"), tr("Copy Transition"));
	setupButton(m_deleteButton, tr("Delete"), tr("Delete Transition"));
	auto* pButtons = new QGridLayout();
	pButtons->addWidget(&m_newButton, 0, 0);
	pButtons->addWidget(&m_openButton, 0, 1);
	pButtons->addWidget(&m_editButton, 0, 2);
	pButtons->addWidget(&m_copyButton, 1, 0);
	pButtons->addWidget(&m_deleteButton, 1, 1, 1, 2);
	pLayout->addLayout(pButtons);

	m_editFilterFragmentIDsFrom.setPlaceholderText(tr("Fragment ID filter"));
	m_editFilterTagsFrom.setPlaceholderText(tr("Tag filter"));
	m_editFilterAnimClipFrom.setPlaceholderText(tr("Animation filter"));
	m_editFilterFragmentIDsTo.setPlaceholderText(tr("Fragment ID filter"));
	m_editFilterTagsTo.setPlaceholderText(tr("Tag filter"));
	m_editFilterAnimClipTo.setPlaceholderText(tr("Animation filter"));

	connect(&m_treeCtrl, &QTreeWidget::itemSelectionChanged, this, &CTransitionBrowser::OnSelectionChanged);
	connect(&m_treeCtrl, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem* pItem, int) { OnItemDoubleClicked(pItem); });
	connect(&m_cbContext, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) { OnChangeContext(); });
	connect(&m_editFilterTagsFrom, &QLineEdit::textChanged, this, [this] { OnChangeFilterTagsFrom(); });
	connect(&m_editFilterFragmentIDsFrom, &QLineEdit::textChanged, this, [this] { OnChangeFilterFragmentsFrom(); });
	connect(&m_editFilterAnimClipFrom, &QLineEdit::textChanged, this, [this] { OnChangeFilterAnimClipFrom(); });
	connect(&m_editFilterTagsTo, &QLineEdit::textChanged, this, [this] { OnChangeFilterTagsTo(); });
	connect(&m_editFilterFragmentIDsTo, &QLineEdit::textChanged, this, [this] { OnChangeFilterFragmentsTo(); });
	connect(&m_editFilterAnimClipTo, &QLineEdit::textChanged, this, [this] { OnChangeFilterAnimClipTo(); });
	connect(&m_swapFragmentButton, &QToolButton::clicked, this, &CTransitionBrowser::OnSwapFragmentFilters);
	connect(&m_swapTagButton, &QToolButton::clicked, this, &CTransitionBrowser::OnSwapTagFilters);
	connect(&m_swapAnimClipButton, &QToolButton::clicked, this, &CTransitionBrowser::OnSwapAnimClipFilters);
	connect(&m_newButton, &QToolButton::clicked, this, &CTransitionBrowser::OnNewBtn);
	connect(&m_openButton, &QToolButton::clicked, this, &CTransitionBrowser::OnOpenBtn);
	connect(&m_editButton, &QToolButton::clicked, this, &CTransitionBrowser::OnEditBtn);
	connect(&m_copyButton, &QToolButton::clicked, this, &CTransitionBrowser::OnCopyBtn);
	connect(&m_deleteButton, &QToolButton::clicked, this, &CTransitionBrowser::OnDeleteBtn);
	UpdateButtonStatus();
}

void CTransitionBrowser::SetContext(SMannequinContexts& context)
{
	m_context = &context;
	m_scopeContextDataIdx = -1;

	m_cbContext.ResetContent();
	const uint32 numContexts = context.m_contextData.size();
	for (uint32 i = 0; i < numContexts; i++)
	{
		m_cbContext.AddString(context.m_contextData[i].name);
	}
	m_cbContext.SetCurSel(0);

	if (context.m_controllerDef)
	{
		SetScopeContextDataIdx(0);
	}
}

void CTransitionBrowser::SetDatabase(IAnimationDatabase* animDB)
{
	if (m_animDB != animDB)
	{
		m_animDB = animDB;

		Refresh();
	}
}

void CTransitionBrowser::OnSelectionChanged()
{
	UpdateButtonStatus();
}

void CTransitionBrowser::OnItemDoubleClicked(QTreeWidgetItem*)
{
	OpenSelected();
}

void CTransitionBrowser::Refresh()
{
	CTransitionBrowserTreeCtrl::SPresentationState treePresentationState;
	m_treeCtrl.SavePresentationState(OUT treePresentationState);

	m_treeCtrl.DeleteAllItems();
	m_treeCtrl.BeginUpdate();
	typedef std::vector<std::pair<CTransitionBrowserRecord*, CTransitionBrowserRecord*>> TTreeEntries;
	TTreeEntries treeEntries;
	if (m_animDB)
	{
		SEditorFragmentBlendID::TEditorFragmentBlendIDArray blendIDs;
		MannUtils::GetMannequinEditorManager().GetFragmentBlends(m_animDB, blendIDs);

		for (SEditorFragmentBlendID::TEditorFragmentBlendIDArray::const_iterator iterBlend = blendIDs.begin(), end = blendIDs.end(); iterBlend != end; ++iterBlend)
		{
			bool bPushBranch = false;
			TTreeEntries branchEntries;
			SEditorFragmentBlendVariant::TEditorFragmentBlendVariantArray variants;
			MannUtils::GetMannequinEditorManager().GetFragmentBlendVariants(m_animDB, (*iterBlend).fragFrom, (*iterBlend).fragTo, variants);

			// get the fragment names
			const CTagDefinition& rFragDef = m_animDB->GetFragmentDefs();
			const string cFragFrom = (TAG_ID_INVALID == (*iterBlend).fragFrom) ? "<Any Fragment>" : rFragDef.GetTagName((*iterBlend).fragFrom);
			const string cFragTo = (TAG_ID_INVALID == (*iterBlend).fragTo) ? "<Any Fragment>" : rFragDef.GetTagName((*iterBlend).fragTo);

			// if the filter is valid and appears in the fragment name then let it in, otherwise skip it
			const string cFragFromLower = CryStringUtils::toLower(cFragFrom.c_str());
			if (m_filterFragmentIDTextFrom[0] != 0 && cFragFromLower.Find(m_filterFragmentIDTextFrom) < 0)
				continue;

			const string cFragToLower = CryStringUtils::toLower(cFragTo.c_str());
			if (m_filterFragmentIDTextTo[0] != 0 && cFragToLower.Find(m_filterFragmentIDTextTo) < 0)
				continue;

			// add to the tree
			CTransitionBrowserRecord* pRecord = new CTransitionBrowserRecord(cFragFrom, cFragTo);
			CTransitionBrowserRecord* pParentRecord = nullptr;
			branchEntries.push_back(std::make_pair(pRecord, pParentRecord));
			pParentRecord = pRecord;

			for (SEditorFragmentBlendVariant::TEditorFragmentBlendVariantArray::const_iterator iterVariant = variants.begin(), end = variants.end(); iterVariant != end; ++iterVariant)
			{
				const uint32 numBlends = m_animDB->GetNumBlends(
				  (*iterBlend).fragFrom,
				  (*iterBlend).fragTo,
				  (*iterVariant).tagsFrom,
				  (*iterVariant).tagsTo);

				// get the tag names
				static const uint32 MAXBUFFERSIZE = 256;
				char fromBuffer[MAXBUFFERSIZE];
				char toBuffer[MAXBUFFERSIZE];

				MannUtils::FlagsToTagList(fromBuffer, sizeof(fromBuffer), (*iterVariant).tagsFrom, (*iterBlend).fragFrom, (*m_context->m_controllerDef), "<ANY Tag>");
				MannUtils::FlagsToTagList(toBuffer, sizeof(toBuffer), (*iterVariant).tagsTo, (*iterBlend).fragTo, (*m_context->m_controllerDef), "<ANY Tag>");

				// filter out by the tags now
				bool include = true;
				const size_t numFromFilters = m_filtersFrom.size();
				if (numFromFilters > 0)
				{
					string sTagState(fromBuffer);
					sTagState.MakeLower();
					for (uint32 f = 0; f < numFromFilters; f++)
					{
						if (sTagState.Find(m_filtersFrom[f]) < 0)
						{
							include = false;
							break;
						}
					}
				}
				const size_t numToFilters = m_filtersTo.size();
				if (numToFilters > 0 && include)
				{
					string sTagState(toBuffer);
					sTagState.MakeLower();
					for (uint32 f = 0; f < numToFilters; f++)
					{
						if (sTagState.Find(m_filtersTo[f]) < 0)
						{
							include = false;
							break;
						}
					}
				}
				if (!include)
					continue;

				// Filter by anim clip
				bool bCheckTo = !m_filterAnimClipTo.empty() && m_filterAnimClipTo[0] != TRANSITION_DEFAULT_ANIM_CLIP_FILTER_TEXT[0];
				bool bCheckFrom = !m_filterAnimClipFrom.empty() && m_filterAnimClipFrom[0] != TRANSITION_DEFAULT_ANIM_CLIP_FILTER_TEXT[0];

				bool bMatchTo = bCheckTo && FilterByAnimClip((*iterBlend).fragTo, (*iterVariant).tagsTo, m_filterAnimClipTo);
				bool bMatchFrom = bCheckFrom && FilterByAnimClip((*iterBlend).fragFrom, (*iterVariant).tagsFrom, m_filterAnimClipFrom);

				bool bCheckToFailed = bCheckTo && !bMatchTo;
				bool bCheckFromFailed = bCheckFrom && !bMatchFrom;

				if (bCheckToFailed || bCheckFromFailed)
				{
					// Anim clip filter was specified, but didn't match anything in this fragment,
					// so don't add fragment to tree hierarchy.
					continue;
				}

				// add to the tree
				CTransitionBrowserRecord* pTSRecord = new CTransitionBrowserRecord(fromBuffer, toBuffer);
				CTransitionBrowserRecord* pParentTSRecord = nullptr;
				branchEntries.push_back(std::make_pair(pTSRecord, pParentRecord));
				pParentTSRecord = pTSRecord;

				for (int blendIdx = 0; blendIdx < numBlends; ++blendIdx)
				{
					const SFragmentBlend* pBlend = m_animDB->GetBlend(
					  (*iterBlend).fragFrom,
					  (*iterBlend).fragTo,
					  (*iterVariant).tagsFrom,
					  (*iterVariant).tagsTo,
					  blendIdx);

					TTransitionID transitionID(
					  (*iterBlend).fragFrom,
					  (*iterBlend).fragTo,
					  (*iterVariant).tagsFrom,
					  (*iterVariant).tagsTo,
					  pBlend->uid);

					CTransitionBrowserRecord* pBlendRecord = new CTransitionBrowserRecord(transitionID, pBlend->selectTime);

					branchEntries.push_back(std::make_pair(pBlendRecord, pParentTSRecord));
				}

				if (numBlends > 0)
				{
					bPushBranch = true;
				}
			}
			if (bPushBranch)
			{
				for (TTreeEntries::iterator iterTE = branchEntries.begin(), end = branchEntries.end(); iterTE != end; ++iterTE)
				{
					treeEntries.push_back((*iterTE));
				}
			}
			else
			{
				for (const auto& entry : branchEntries)
					delete entry.first;
			}
			branchEntries.clear();
		}
	}

	for (TTreeEntries::iterator iterTE = treeEntries.begin(), end = treeEntries.end(); iterTE != end; ++iterTE)
	{
		m_treeCtrl.AddTreeRecord((*iterTE).first, (*iterTE).second);
	}

	m_treeCtrl.EndUpdate();
	m_treeCtrl.Populate();

	m_treeCtrl.RestorePresentationState(treePresentationState);

	// Make sure opened record is visible and bold
	// do NOT unselect in transition editor
	if (HasOpenedRecord())
	{
		CTransitionBrowserRecord* pRecord = m_treeCtrl.FindRecordForTransition(m_openedRecordDataCollection[0].m_transitionID);
		if (pRecord)
			m_treeCtrl.EnsureItemVisible(pRecord);

		m_treeCtrl.SetBold(m_openedRecordDataCollection, TRUE);
	}

	UpdateButtonStatus();
}

void GetRecordDataCollectionRecursively(CTransitionBrowserRecord* pRecord, OUT TTransitionBrowserRecordDataCollection& recordDataCollection)
{
	recordDataCollection.clear();
	while (pRecord)
	{
		recordDataCollection.push_back(pRecord->GetRecordData());
		pRecord = pRecord->GetParent();
	}
}

void CTransitionBrowser::SetOpenedRecord(CTransitionBrowserRecord* pRecordToOpen, const TTransitionID& pickedTransitionID)
{
	if (HasOpenedRecord())
	{
		// Unselect currently opened record
		m_treeCtrl.SetBold(m_openedRecordDataCollection, FALSE);
	}

	if (NULL != pRecordToOpen)
	{
		GetRecordDataCollectionRecursively(pRecordToOpen, m_openedRecordDataCollection);
		m_treeCtrl.SetBold(m_openedRecordDataCollection, TRUE);
		m_treeCtrl.EnsureItemVisible(pRecordToOpen);
	}
	else
	{
		m_openedRecordDataCollection.clear();
	}
	m_treeCtrl.RedrawControl();

	// Should have fetched enough data to begin displaying/building the sequence now.
	if (HasOpenedRecord())
	{
		m_openedTransitionID = pickedTransitionID;
	}
	else
	{
		m_openedTransitionID = TTransitionID();
	}

	m_transitionEditorPage.LoadSequence(m_scopeContextDataIdx, m_openedTransitionID.fromID, m_openedTransitionID.toID, m_openedTransitionID.fromFTS, m_openedTransitionID.toFTS, m_openedTransitionID.uid);
	CMannequinDialog::GetCurrentInstance()->ShowTransitionEditor();
}

void CTransitionBrowser::OnChangeContext()
{
	SetScopeContextDataIdx(m_cbContext.GetCurSel());
}

void CTransitionBrowser::SetScopeContextDataIdx(int scopeContextDataIdx)
{
	const bool rangeValid = (scopeContextDataIdx >= 0) && (scopeContextDataIdx < m_context->m_contextData.size());
	assert(rangeValid);

	if ((scopeContextDataIdx != m_scopeContextDataIdx) && rangeValid)
	{
		m_scopeContextDataIdx = scopeContextDataIdx;

		SetDatabase(m_context->m_contextData[scopeContextDataIdx].database);

		m_cbContext.SetCurSel(scopeContextDataIdx);
	}
}

void CTransitionBrowser::OnChangeFilterTagsFrom()
{
	char filterBuffer[1024] = {};
	m_editFilterTagsFrom.GetWindowText(filterBuffer, CRY_ARRAY_COUNT(filterBuffer));
	string filter = filterBuffer;

	if (filter[0] != TRANSITION_DEFAULT_TAG_FILTER_TEXT[0] && filter != m_filterTextFrom)
	{
		m_filterTextFrom = filter;
		UpdateTags(m_filtersFrom, m_filterTextFrom);

		Refresh();

		m_editFilterTagsFrom.SetFocus();
	}

	if (filter.empty())
	{
		m_editFilterTagsFrom.SetWindowText(TRANSITION_DEFAULT_TAG_FILTER_TEXT.c_str());
		m_editFilterTagsFrom.SetSel(0, static_cast<int>(TRANSITION_DEFAULT_TAG_FILTER_TEXT.length()));
	}
}

void CTransitionBrowser::OnChangeFilterFragmentsFrom()
{
	char filterBuffer[1024] = {};
	m_editFilterFragmentIDsFrom.GetWindowText(filterBuffer, CRY_ARRAY_COUNT(filterBuffer));
	string filter = filterBuffer;

	if (filter[0] != TRANSITION_DEFAULT_FRAGMENT_ID_FILTER_TEXT[0] && filter != m_filterFragmentIDTextFrom)
	{
		m_filterFragmentIDTextFrom = filter.MakeLower();

		Refresh();

		m_editFilterFragmentIDsFrom.SetFocus();
	}

	if (filter.empty())
	{
		m_editFilterFragmentIDsFrom.SetWindowText(TRANSITION_DEFAULT_FRAGMENT_ID_FILTER_TEXT.c_str());
		m_editFilterFragmentIDsFrom.SetSel(0, static_cast<int>(TRANSITION_DEFAULT_FRAGMENT_ID_FILTER_TEXT.length()));
	}
}

void CTransitionBrowser::OnChangeFilterAnimClipFrom()
{
	char filterBuffer[1024] = {};
	m_editFilterAnimClipFrom.GetWindowText(filterBuffer, CRY_ARRAY_COUNT(filterBuffer));
	string filter = filterBuffer;

	if (filter[0] != TRANSITION_DEFAULT_ANIM_CLIP_FILTER_TEXT[0] && filter != m_filterAnimClipFrom)
	{
		m_filterAnimClipFrom = filter.MakeLower();

		Refresh();
		m_editFilterAnimClipFrom.SetFocus();
	}

	if (filter.empty())
	{
		m_editFilterAnimClipFrom.SetWindowText(TRANSITION_DEFAULT_ANIM_CLIP_FILTER_TEXT.c_str());
		m_editFilterAnimClipFrom.SetSel(0, static_cast<int>(TRANSITION_DEFAULT_ANIM_CLIP_FILTER_TEXT.length()));
	}
}

void CTransitionBrowser::OnChangeFilterTagsTo()
{
	char filterBuffer[1024] = {};
	m_editFilterTagsTo.GetWindowText(filterBuffer, CRY_ARRAY_COUNT(filterBuffer));
	string filter = filterBuffer;

	if (filter[0] != TRANSITION_DEFAULT_TAG_FILTER_TEXT[0] && filter != m_filterTextTo)
	{
		m_filterTextTo = filter;
		UpdateTags(m_filtersTo, m_filterTextTo);

		Refresh();

		m_editFilterTagsTo.SetFocus();
	}

	if (filter.empty())
	{
		m_editFilterTagsTo.SetWindowText(TRANSITION_DEFAULT_TAG_FILTER_TEXT.c_str());
		m_editFilterTagsTo.SetSel(0, static_cast<int>(TRANSITION_DEFAULT_TAG_FILTER_TEXT.length()));
	}
}

void CTransitionBrowser::OnChangeFilterFragmentsTo()
{
	char filterBuffer[1024] = {};
	m_editFilterFragmentIDsTo.GetWindowText(filterBuffer, CRY_ARRAY_COUNT(filterBuffer));
	string filter = filterBuffer;

	if (filter[0] != TRANSITION_DEFAULT_FRAGMENT_ID_FILTER_TEXT[0] && filter != m_filterFragmentIDTextTo)
	{
		m_filterFragmentIDTextTo = filter.MakeLower();

		Refresh();

		m_editFilterFragmentIDsTo.SetFocus();
	}

	if (filter.empty())
	{
		m_editFilterFragmentIDsTo.SetWindowText(TRANSITION_DEFAULT_FRAGMENT_ID_FILTER_TEXT.c_str());
		m_editFilterFragmentIDsTo.SetSel(0, static_cast<int>(TRANSITION_DEFAULT_FRAGMENT_ID_FILTER_TEXT.length()));
	}
}

void CTransitionBrowser::OnChangeFilterAnimClipTo()
{
	char filterBuffer[1024] = {};
	m_editFilterAnimClipTo.GetWindowText(filterBuffer, CRY_ARRAY_COUNT(filterBuffer));
	string filter = filterBuffer;

	if (filter[0] != TRANSITION_DEFAULT_ANIM_CLIP_FILTER_TEXT[0] && filter != m_filterAnimClipTo)
	{
		m_filterAnimClipTo = filter.MakeLower();

		Refresh();
		m_editFilterAnimClipTo.SetFocus();
	}

	if (filter.empty())
	{
		m_editFilterAnimClipTo.SetWindowText(TRANSITION_DEFAULT_ANIM_CLIP_FILTER_TEXT.c_str());
		m_editFilterAnimClipTo.SetSel(0, static_cast<int>(TRANSITION_DEFAULT_ANIM_CLIP_FILTER_TEXT.length()));
	}
}

bool CTransitionBrowser::DeleteTransition(const TTransitionID& transitionToDelete)
{
	bool hadDeletedTransitionOpen = false;
	if (HasOpenedRecord())
	{
		CTransitionBrowserRecord::SRecordData& openedRecordData = m_openedRecordDataCollection[0]; // first recorddata is the opened transition (the others are the folders)
		assert(!openedRecordData.m_bFolder);

		if (transitionToDelete == openedRecordData.m_transitionID)
		{
			// the currently opened transitionID has been deleted, close it
			hadDeletedTransitionOpen = true;
			SetOpenedRecord(NULL, TTransitionID());
		}
	}

	MannUtils::GetMannequinEditorManager().DeleteBlend(m_animDB, transitionToDelete.fromID, transitionToDelete.toID, transitionToDelete.fromFTS, transitionToDelete.toFTS, transitionToDelete.uid);

	return hadDeletedTransitionOpen;
}

void CTransitionBrowser::DeleteSelected()
{
	TTransitionID transitionID;
	if (GetSelectedTransition(transitionID))
	{
		const auto result = CQuestionDialog::SQuestion(tr("Delete Transition"), tr("Are you sure you want to delete the selected transition?"));
		if (result != QDialogButtonBox::Yes)
			return;

		DeleteTransition(transitionID);

		Refresh();
	}
}

void CTransitionBrowser::OnEditBtn()
{
	EditSelected();
}

void CTransitionBrowser::OnCopyBtn()
{
	CopySelected();
}

void CTransitionBrowser::OnOpenBtn()
{
	OpenSelected();
}

void CTransitionBrowser::OnDeleteBtn()
{
	DeleteSelected();
}

void CTransitionBrowser::OnNewBtn()
{
	TTransitionID selectedTransitionID;
	SFragmentBlend blendToAdd;
	bool hasTransitionSelected = GetSelectedTransition(selectedTransitionID);

	TTransitionID transitionID(selectedTransitionID);
	if (ShowTransitionSettingsDialog(transitionID, "New Transition"))
	{
		if (hasTransitionSelected && transitionID.IsSameBlendVariant(selectedTransitionID))
		{
			// "New" clones an existing blend, but only if we didn't change the variant
			const SFragmentBlend* pCurBlend = m_animDB->GetBlend(transitionID.fromID, transitionID.toID, transitionID.fromFTS, transitionID.toFTS, transitionID.uid);
			const SFragmentBlendUid newUid = blendToAdd.uid;
			blendToAdd = *pCurBlend;
			blendToAdd.uid = newUid;
		}
		else
		{
			static CFragment fragmentNew;
			blendToAdd.pFragment = &fragmentNew; // we need a valid CFragment because AddBlend below copies the contents of pFragment
		}

		transitionID.uid = MannUtils::GetMannequinEditorManager().AddBlend(m_animDB, transitionID.fromID, transitionID.toID, transitionID.fromFTS, transitionID.toFTS, blendToAdd);
		Refresh();
		SelectAndOpenRecord(transitionID);
	}
}

void CTransitionBrowser::OnSwapFragmentFilters()
{
	string fragTo = m_filterFragmentIDTextTo;
	string fragFrom = m_filterFragmentIDTextFrom;

	m_filterFragmentIDTextFrom = fragTo;
	m_filterFragmentIDTextTo = fragFrom;

	UpdateFilters();
}

void CTransitionBrowser::OnSwapTagFilters()
{
	string tagTo = m_filterTextTo;
	string tagFrom = m_filterTextFrom;

	m_filterTextFrom = tagTo;
	m_filterTextTo = tagFrom;

	UpdateFilters();
}

void CTransitionBrowser::OnSwapAnimClipFilters()
{
	std::swap(m_filterAnimClipTo, m_filterAnimClipFrom);

	UpdateFilters();
}

void CTransitionBrowser::SelectAndOpenRecord(const TTransitionID& transitionID)
{
	m_treeCtrl.SelectItem(transitionID);
	OpenSelectedTransition(transitionID);
}

CTransitionBrowserRecord* CTransitionBrowser::GetSelectedRecord()
{
	return m_treeCtrl.GetFocusedRecord();
}

bool CTransitionBrowser::GetSelectedTransition(TTransitionID& outTransitionID)
{
	const CTransitionBrowserRecord* pRecord = GetSelectedRecord();

	if (pRecord && !pRecord->IsFolder() && m_treeCtrl.GetSelectedCount() <= 1)
	{
		outTransitionID = pRecord->GetTransitionID();
		return true;
	}
	return false;
}

void CTransitionBrowser::OpenSelected()
{
	TTransitionID transitionID;
	if (GetSelectedTransition(transitionID))
	{
		OpenSelectedTransition(transitionID);
	}
}

void CTransitionBrowser::OpenSelectedTransition(const TTransitionID& transitionID)
{
	// if it has no FragmentIDs, or is missing one of them, then launch the FragmentIDPicker
	// or if it has no tags, or is missing one set of them, then it needs to launch the TagStatePicker
	FragmentID lclFromID = transitionID.fromID;
	FragmentID lclToID = transitionID.toID;
	SFragTagState fromTags = transitionID.fromFTS;
	SFragTagState toTags = transitionID.toFTS;

	// Only show a dialog when necessary to fill out incomplete information
	if (lclFromID == TAG_ID_INVALID || lclToID == TAG_ID_INVALID)
	{
		CMannTransitionPickerDlg transitionInfoDlg(lclFromID, lclToID, fromTags, toTags);
		// on return it *should* be ok to call LoadSequence with the modified parameters the user has picked.
		if (IDOK != transitionInfoDlg.DoModal())
		{
			// abort loading
			return;
		}
	}

	SetOpenedRecord(GetSelectedRecord(), TTransitionID(lclFromID, lclToID, fromTags, toTags, transitionID.uid));
}

bool CTransitionBrowser::ShowTransitionSettingsDialog(TTransitionID& inoutTransitionID, const char* windowCaption)
{
	const SControllerDef* pControllerDef = CMannequinDialog::GetCurrentInstance()->Contexts()->m_controllerDef;
	if (!pControllerDef)
	{
		CQuestionDialog::SCritical(tr("Error"), tr("No preview file loaded."));
		return false;
	}

	CMannTransitionSettingsDlg transitionInfoDlg(windowCaption, inoutTransitionID.fromID, inoutTransitionID.toID, inoutTransitionID.fromFTS, inoutTransitionID.toFTS);
	// on return it *should* be ok to call LoadSequence with the modified parameters the user has picked.
	
	if (IDOK != transitionInfoDlg.DoModal())
	{
		// abort loading
		return false;
	}
	return true;
}

void CTransitionBrowser::EditSelected()
{
	TTransitionID transitionID;
	if (GetSelectedTransition(transitionID))
	{
		const TTransitionID oldTransitionID(transitionID);
		if (ShowTransitionSettingsDialog(transitionID, "Edit Transition"))
		{
			// If they've selected the same variant, then drop out
			if (oldTransitionID.IsSameBlendVariant(transitionID))
			{
				return;
			}

			// Get the old blend
			SFragmentBlend blendToMove;
			MannUtils::GetMannequinEditorManager().GetFragmentBlend(m_animDB, oldTransitionID.fromID, oldTransitionID.toID, oldTransitionID.fromFTS, oldTransitionID.toFTS, oldTransitionID.uid, blendToMove);

			// And add it as a new one
			transitionID.uid = MannUtils::GetMannequinEditorManager().AddBlend(m_animDB, transitionID.fromID, transitionID.toID, transitionID.fromFTS, transitionID.toFTS, blendToMove);

			// remove the old blend
			bool editedTransitionWasOpened = DeleteTransition(oldTransitionID);

			Refresh();
			m_treeCtrl.SelectItem(transitionID);

			if (editedTransitionWasOpened)
				OpenSelectedTransition(transitionID);
		}
	}
}

void CTransitionBrowser::CopySelected()
{
	TTransitionID transitionID;
	if (GetSelectedTransition(transitionID))
	{
		const TTransitionID oldTransitionID(transitionID);
		if (ShowTransitionSettingsDialog(transitionID, "Copy Transition"))
		{
			// Get the old blend
			SFragmentBlend blendToMove;
			MannUtils::GetMannequinEditorManager().GetFragmentBlend(m_animDB, oldTransitionID.fromID, oldTransitionID.toID, oldTransitionID.fromFTS, oldTransitionID.toFTS, oldTransitionID.uid, blendToMove);

			// And add it as a new one
			blendToMove.uid = SFragmentBlendUid(SFragmentBlendUid::NEW);
			transitionID.uid = MannUtils::GetMannequinEditorManager().AddBlend(m_animDB, transitionID.fromID, transitionID.toID, transitionID.fromFTS, transitionID.toFTS, blendToMove);

			Refresh();
			OpenSelectedTransition(transitionID);
		}
	}
}

void CTransitionBrowser::FindFragmentReferences(const string& fragSearchStr)
{
	m_filterFragmentIDTextFrom = CryStringUtils::toLower(fragSearchStr.c_str());
	m_filterFragmentIDTextTo = "";
	m_filterTextFrom = "";
	m_filterTextTo = "";
	m_filterAnimClipFrom = "";
	m_filterAnimClipTo = "";

	UpdateFilters();
}

void CTransitionBrowser::FindTagReferences(const string& tagSearchStr)
{
	m_filterFragmentIDTextFrom = "";
	m_filterFragmentIDTextTo = "";
	m_filterTextFrom = CryStringUtils::toLower(tagSearchStr.c_str());
	m_filterTextTo = "";
	m_filterAnimClipFrom = "";
	m_filterAnimClipTo = "";

	UpdateFilters();
}

void CTransitionBrowser::FindClipReferences(const string& animSearchStr)
{
	m_filterFragmentIDTextFrom = "";
	m_filterFragmentIDTextTo = "";
	m_filterTextFrom = "";
	m_filterTextTo = "";
	m_filterAnimClipFrom = CryStringUtils::toLower(animSearchStr.c_str());
	m_filterAnimClipTo = "";

	UpdateFilters();
}

void CTransitionBrowser::UpdateTags(std::vector<string>& tags, const string& tagString)
{
	int position = 0;
	string token;

	tags.clear();
	token = tagString.Tokenize(" ", position);
	while (!token.empty())
	{
		tags.push_back(token.MakeLower());
		token = tagString.Tokenize(" ", position);
	}
}

void CTransitionBrowser::UpdateFilters()
{
	m_editFilterTagsFrom.SetWindowText(m_filterTextFrom.c_str());
	m_editFilterFragmentIDsFrom.SetWindowText(m_filterFragmentIDTextFrom.c_str());
	m_editFilterAnimClipFrom.SetWindowText(m_filterAnimClipFrom.c_str());
	m_editFilterTagsTo.SetWindowText(m_filterTextTo.c_str());
	m_editFilterFragmentIDsTo.SetWindowText(m_filterFragmentIDTextTo.c_str());
	m_editFilterAnimClipTo.SetWindowText(m_filterAnimClipTo.c_str());

	UpdateTags(m_filtersFrom, m_filterTextFrom);
	UpdateTags(m_filtersTo, m_filterTextTo);
	Refresh();
}

void CTransitionBrowser::UpdateButtonStatus()
{
	const CTransitionBrowserRecord* pRec = GetSelectedRecord();
	if (pRec && !pRec->IsFolder())
	{
		m_editButton.setEnabled(true);
		m_copyButton.setEnabled(true);
		m_deleteButton.setEnabled(true);
		m_openButton.setEnabled(true);
	}
	else
	{
		m_editButton.setEnabled(false);
		m_copyButton.setEnabled(false);
		m_deleteButton.setEnabled(false);
		m_openButton.setEnabled(false);
	}
}

bool CTransitionBrowser::FilterByAnimClip(const FragmentID fragId, const SFragTagState& tagState, const string& filter)
{
	const uint32 numTagSets = m_animDB->GetTotalTagSets(fragId);

	for (uint32 tagId = 0; tagId < numTagSets; ++tagId)
	{
		SFragTagState tagSetState;
		uint32 numOptions = m_animDB->GetTagSetInfo(fragId, tagId, tagSetState);

		if (tagSetState != tagState)
			continue;

		for (uint32 optionId = 0; optionId < numOptions; ++optionId)
		{
			const CFragment* sourceFragment = m_animDB->GetEntry(fragId, tagId, optionId);

			if (sourceFragment)
			{
				uint32 numAnimLayers = sourceFragment->m_animLayers.size();
				for (uint32 layerId = 0; layerId < numAnimLayers; ++layerId)
				{
					const TAnimClipSequence& animLayer = sourceFragment->m_animLayers[layerId];
					const uint32 numClips = animLayer.size();
					for (uint32 clipId = 0; clipId < numClips; ++clipId)
					{
						const SAnimClip& animClip = animLayer[clipId];
						if (strstr(animClip.animation.animRef.c_str(), filter.c_str()))
						{
							return TRUE;
						}
					}
				}
			}
		}
	}

	return FALSE;
}

//////////////////////////////////////////////////////////////////////////
// CTransitionBrowserTreeCtrl

CTransitionBrowserTreeCtrl::CTransitionBrowserTreeCtrl(CTransitionBrowser* pTransitionBrowser, QWidget* pParent)
	: QTreeWidget(pParent)
	, m_pTransitionBrowser(pTransitionBrowser)
{
	setColumnCount(2);
	setHeaderLabels(QStringList() << tr("From") << tr("To"));
	setSelectionMode(QAbstractItemView::SingleSelection);
	setUniformRowHeights(true);
}

CTransitionBrowserTreeCtrl::~CTransitionBrowserTreeCtrl()
{
	DeleteAllItems();
}

void CTransitionBrowserTreeCtrl::DeleteAllItems()
{
	clear();
	for (CRecord* pRecord : m_rootRecords)
		delete pRecord;
	m_rootRecords.clear();
}

void CTransitionBrowserTreeCtrl::AddTreeRecord(CRecord* pRecord, CRecord* pParent)
{
	if (!pRecord)
		return;
	pRecord->m_pParent = pParent;
	if (pParent)
		pParent->m_children.push_back(pRecord);
	else
		m_rootRecords.push_back(pRecord);
	pRecord->m_pItem = pParent ? new QTreeWidgetItem(pParent->m_pItem) : new QTreeWidgetItem(this);
	pRecord->m_pItem->setText(0, QString::fromUtf8(pRecord->m_data.m_from.c_str()));
	pRecord->m_pItem->setText(1, QString::fromUtf8(pRecord->m_data.m_to.c_str()));
	pRecord->m_pItem->setData(0, Qt::UserRole, QVariant::fromValue<qulonglong>(reinterpret_cast<quintptr>(pRecord)));
}

void CTransitionBrowserTreeCtrl::EnsureItemVisible(CRecord* pRecord)
{
	if (!pRecord || !pRecord->m_pItem)
		return;
	for (QTreeWidgetItem* pParent = pRecord->m_pItem->parent(); pParent; pParent = pParent->parent())
		pParent->setExpanded(true);
	scrollToItem(pRecord->m_pItem);
}

CTransitionBrowserTreeCtrl::CRecord* CTransitionBrowserTreeCtrl::GetFocusedRecord() const
{
	QTreeWidgetItem* pItem = currentItem();
	return pItem ? reinterpret_cast<CRecord*>(pItem->data(0, Qt::UserRole).toULongLong()) : nullptr;
}

void CTransitionBrowserTreeCtrl::VisitRecords(const std::function<void(CRecord*)>& visitor) const
{
	std::function<void(CRecord*)> visitRecursive = [&](CRecord* pRecord)
	{
		visitor(pRecord);
		for (CRecord* pChild : pRecord->m_children)
			visitRecursive(pChild);
	};
	for (CRecord* pRecord : m_rootRecords)
		visitRecursive(pRecord);
}

void CTransitionBrowserTreeCtrl::keyPressEvent(QKeyEvent* pEvent)
{
	if ((pEvent->key() == Qt::Key_Return || pEvent->key() == Qt::Key_Enter) && m_pTransitionBrowser)
	{
		CRecord* pRecord = GetFocusedRecord();
		if (pRecord)
		{
			if (pRecord->IsFolder())
				pRecord->m_pItem->setExpanded(!pRecord->m_pItem->isExpanded());
			else
				m_pTransitionBrowser->SelectAndOpenRecord(pRecord->GetTransitionID());
			return;
		}
	}
	QTreeWidget::keyPressEvent(pEvent);
}

void CTransitionBrowserTreeCtrl::ExpandRowsForRecordDataCollection(const TTransitionBrowserRecordDataCollection& expandedRecords)
{
	VisitRecords([&](CRecord* pRecord)
	{
		if (std::find(expandedRecords.begin(), expandedRecords.end(), pRecord->GetRecordData()) != expandedRecords.end())
			pRecord->m_pItem->setExpanded(true);
	});
}

void CTransitionBrowserTreeCtrl::SelectAndFocusRecordDataCollection(const CRecord::SRecordData* pFocusedRecordData, const TTransitionBrowserRecordDataCollection* pSelectedRecords)
{
	clearSelection();
	CRecord* pFocusedRecord = nullptr;
	VisitRecords([&](CRecord* pRecord)
	{
		const bool focused = pFocusedRecordData && pRecord->IsEqualTo(*pFocusedRecordData);
		const bool selected = pSelectedRecords && std::find(pSelectedRecords->begin(), pSelectedRecords->end(), pRecord->GetRecordData()) != pSelectedRecords->end();
		if (focused || selected)
			pRecord->m_pItem->setSelected(true);
		if (focused)
		{
			pFocusedRecord = pRecord;
			setCurrentItem(pRecord->m_pItem);
		}
	});
	if (pFocusedRecord)
		EnsureItemVisible(pFocusedRecord);
}

void CTransitionBrowserTreeCtrl::SelectItem(CRecord* pRecord)
{
	clearSelection();
	if (!pRecord || !pRecord->m_pItem)
		return;
	EnsureItemVisible(pRecord);
	pRecord->m_pItem->setSelected(true);
	setCurrentItem(pRecord->m_pItem);
}

void CTransitionBrowserTreeCtrl::SelectItem(const TTransitionID& transitionID)
{
	SelectItem(FindRecordForTransition(transitionID));
}

CTransitionBrowserTreeCtrl::CRecord* CTransitionBrowserTreeCtrl::FindRecordForTransition(const TTransitionID& transitionID)
{
	for (CRecord* pRecord : m_rootRecords)
	{
		if (CRecord* pFound = SearchRecordForTransition(pRecord, transitionID))
			return pFound;
	}
	return nullptr;
}

CTransitionBrowserTreeCtrl::CRecord* CTransitionBrowserTreeCtrl::SearchRecordForTransition(CRecord* pRecord, const TTransitionID& transitionID) const
{
	if (pRecord->IsEqualTo(transitionID))
		return pRecord;
	for (CRecord* pChild : pRecord->m_children)
	{
		if (CRecord* pFound = SearchRecordForTransition(pChild, transitionID))
			return pFound;
	}
	return nullptr;
}

void CTransitionBrowserTreeCtrl::SavePresentationState(SPresentationState& outState) const
{
	outState = SPresentationState();
	VisitRecords([&](CRecord* pRecord)
	{
		if (pRecord->m_pItem->isExpanded())
			outState.expandedRecordDataCollection.push_back(pRecord->GetRecordData());
		if (pRecord->m_pItem->isSelected())
			outState.selectedRecordDataCollection.push_back(pRecord->GetRecordData());
	});
	if (CRecord* pFocusedRecord = GetFocusedRecord())
		outState.pFocusedRecordData.reset(new CRecord::SRecordData(pFocusedRecord->GetRecordData()));
}

void CTransitionBrowserTreeCtrl::RestorePresentationState(const SPresentationState& state)
{
	ExpandRowsForRecordDataCollection(state.expandedRecordDataCollection);
	SelectAndFocusRecordDataCollection(state.pFocusedRecordData.get(), &state.selectedRecordDataCollection);
}

void CTransitionBrowserTreeCtrl::SetBoldRecursive(CRecord* pRecord, const TTransitionBrowserRecordDataCollection& recordDataCollection, bool bold)
{
	if (std::find(recordDataCollection.begin(), recordDataCollection.end(), pRecord->GetRecordData()) != recordDataCollection.end())
		pRecord->SetBold(bold);
	for (CRecord* pChild : pRecord->m_children)
		SetBoldRecursive(pChild, recordDataCollection, bold);
}

void CTransitionBrowserTreeCtrl::SetBold(const TTransitionBrowserRecordDataCollection& recordDataCollection, bool bold)
{
	for (CRecord* pRecord : m_rootRecords)
		SetBoldRecursive(pRecord, recordDataCollection, bold);
}

CTransitionBrowserRecord::SRecordData::SRecordData(const string& from, const string& to)
	: m_from(from), m_to(to), m_bFolder(true)
{
}

CTransitionBrowserRecord::SRecordData::SRecordData(const TTransitionID& transitionID, float selectTime)
	: m_to(""), m_bFolder(false), m_transitionID(transitionID)
{
	m_from.Format("Select @ %5.2f", selectTime);
}

CTransitionBrowserRecord::CTransitionBrowserRecord(const string& from, const string& to)
	: m_data(from, to)
{
}

CTransitionBrowserRecord::CTransitionBrowserRecord(const TTransitionID& transitionID, float selectTime)
	: m_data(transitionID, selectTime)
{
}

CTransitionBrowserRecord::~CTransitionBrowserRecord()
{
	for (CTransitionBrowserRecord* pChild : m_children)
		delete pChild;
}

const TTransitionID& CTransitionBrowserRecord::GetTransitionID() const
{
	assert(!m_data.m_bFolder);
	return m_data.m_transitionID;
}

bool CTransitionBrowserRecord::IsEqualTo(const TTransitionID& transitionID) const
{
	return !m_data.m_bFolder && m_data.m_transitionID == transitionID;
}

bool CTransitionBrowserRecord::IsEqualTo(const SRecordData& recordData) const
{
	return m_data == recordData;
}

void CTransitionBrowserRecord::SetBold(bool bold)
{
	if (!m_pItem)
		return;
	for (int column = 0; column < m_pItem->columnCount(); ++column)
	{
		QFont font = m_pItem->font(column);
		font.setBold(bold);
		m_pItem->setFont(column, font);
	}
}
