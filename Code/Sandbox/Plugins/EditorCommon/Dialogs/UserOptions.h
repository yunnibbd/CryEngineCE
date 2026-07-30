// Copyright 2009-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "EditorCommonAPI.h"

#include <qt_windows.h>

class EDITOR_COMMON_API CUserOptions
{
public:
	enum EOption
	{
		ENotSet,
		EYes = IDYES,
		ENo = IDNO,
		ECancel = IDCANCEL,
	};

	class EDITOR_COMMON_API CUserOptionsReferenceCountHelper
	{
	public:
		CUserOptionsReferenceCountHelper(CUserOptions& userOptions);
		~CUserOptionsReferenceCountHelper();

	private:
		CUserOptions& m_userOptions;
	};

	CUserOptions();
	bool IsOptionValid() const;
	int  GetOption() const;
	bool IsOptionToAll() const;
	void SetOption(int newOption, bool toAll);
	int  DecRef();
	int  IncRef();

private:
	int  m_currentOption;
	bool m_toAll;
	int  m_referenceCount;
};
