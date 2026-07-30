// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <Controls/EditorDialog.h>
#include <CryString/CryString.h>

class EDITOR_COMMON_API CCheckOutDialog : public CEditorDialog
{
public:
	// Checkout dialog result.
	enum EResult
	{
		CHECKOUT,
		OVERWRITE,
		OVERWRITE_ALL,
		CANCEL,
	};

	CCheckOutDialog(const char* file, QWidget* pParent = nullptr);

	int     DoModal();
	EResult GetResult() const { return m_result; }

	// Enable functionality For All. In the end call with false to return it in init state.
	// Returns previous enable state.
	static bool EnableForAll(bool isEnable);
	static bool IsForAll() { return InstanceIsForAll(); }

private:
	static bool& InstanceEnableForAll();
	static bool& InstanceIsForAll();

	string  m_file;
	EResult m_result;
};

class CAutoCheckOutDialogEnableForAll
{
public:
	CAutoCheckOutDialogEnableForAll()
	{
		m_bPrevState = CCheckOutDialog::EnableForAll(true);
	}

	~CAutoCheckOutDialogEnableForAll()
	{
		CCheckOutDialog::EnableForAll(m_bPrevState);
	}

private:
	bool m_bPrevState;
};

//! Prompts for source-control checkout or permission override when an existing
//! file is read-only. Non-existing and already writable files return true.
EDITOR_COMMON_API bool PrepareFileForWriting(const char* filename, QWidget* pParent = nullptr);
