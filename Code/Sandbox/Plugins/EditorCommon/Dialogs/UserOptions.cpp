// Copyright 2009-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "UserOptions.h"

CUserOptions::CUserOptionsReferenceCountHelper::CUserOptionsReferenceCountHelper(CUserOptions& userOptions)
	: m_userOptions(userOptions)
{
	m_userOptions.IncRef();
}

CUserOptions::CUserOptionsReferenceCountHelper::~CUserOptionsReferenceCountHelper()
{
	m_userOptions.DecRef();
}

CUserOptions::CUserOptions()
	: m_currentOption(ENotSet)
	, m_toAll(false)
	, m_referenceCount(0)
{
}

bool CUserOptions::IsOptionValid() const
{
	return m_currentOption != ENotSet;
}

int CUserOptions::GetOption() const
{
	return m_currentOption;
}

bool CUserOptions::IsOptionToAll() const
{
	return m_toAll;
}

void CUserOptions::SetOption(int newOption, bool toAll)
{
	m_currentOption = newOption;
	m_toAll = toAll;
}

int CUserOptions::DecRef()
{
	if (m_referenceCount > 0 && --m_referenceCount == 0)
		SetOption(ENotSet, false);
	return m_referenceCount;
}

int CUserOptions::IncRef()
{
	return ++m_referenceCount;
}
