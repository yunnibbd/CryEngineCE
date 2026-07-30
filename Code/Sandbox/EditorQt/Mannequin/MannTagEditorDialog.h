// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <Controls/EditorDialog.h>
#include "Controls/TagSelectionControl.h"

class CTagDefinition;
struct SMannequinContexts;
class QCheckBox;
class QComboBox;
class QLineEdit;

class CMannTagEditorDialog : public CEditorDialog
{
public:
	CMannTagEditorDialog(IAnimationDatabase* animDB, FragmentID fragmentID);
	~CMannTagEditorDialog() override;
	int DoModal();

	const string& FragmentName() const { return m_fragmentName; }

private:
	void          Accept();

	const string GetCurrentADBFileSel() const;
	void          ProcessFragmentADBChanges();
	void          ProcessFragmentTagChanges();
	void          ProcessFlagChanges();
	void          ProcessScopeTagChanges();

	void          InitialiseFragmentTags(const CTagDefinition* pTagDef);
	void          AddTagDef(const string& filename);
	void          AddTagDefInternal(const string& tagDefDisplayName, const string& normalizedFilename);
	void          AddFragADB(const string& filename);
	void          AddFragADBInternal(const string& fragFileDisplayName, const string& normalizedFilename);
	void          ResetFragmentADBs();
	bool          ContainsTagDefDisplayName(const string& tagDefDisplayNameToSearch) const;
	const string GetSelectedTagDefFilename() const;
	void          SelectTagDefByTagDef(const CTagDefinition* pTagDef);
	void          SelectTagDefByFilename(const string& filename);

	void          OnEditTagDefs();

	void RefreshFragmentTagDefinitionsComboBox();

	void OnCbnSelchangeFragfileCombo();
	void OnBnClickedCreateAdbFile();

	void InitialiseFragmentADBsRec(const string& baseDir);
	void InitialiseFragmentTagsRec(const string& baseDir);
	void InitialiseFragmentADBs();

	QLineEdit*           m_pNameEdit;
	QCheckBox*           m_pIsPersistent;
	QCheckBox*           m_pAutoReinstall;
	CTagSelectionControl m_scopeTagsControl;
	QComboBox*           m_pTagDefComboBox;
	QComboBox*           m_pFragFileComboBox;
	int                  m_nOldADBFileIndex;

	SMannequinContexts*  m_contexts;
	IAnimationDatabase*  m_animDB;
	FragmentID           m_fragmentID;
	string               m_fragmentName;

	struct SFragmentTagEntry
	{
		string displayName;
		string filename;

		SFragmentTagEntry(const string& displayName_, const string& filename_)
			: displayName(displayName_), filename(filename_)  {}
	};
	typedef std::vector<SFragmentTagEntry> TEntryContainer;
	TEntryContainer m_entries;
	TEntryContainer m_vFragADBFiles;
};
