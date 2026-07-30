// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

class CMissionScript
{
private:
	string              m_sFilename;
	std::vector<string> m_methods;
	std::vector<string> m_events;
public:
	CMissionScript();
	virtual ~CMissionScript();

	void SetScriptFile(const string& file);
	bool Load();
	void Edit();

	//! Call on reset of mission.
	void OnReset();

	//! Get Lua filename.
	const string& GetFilename() { return m_sFilename; }

	//////////////////////////////////////////////////////////////////////////
	int            GetMethodCount() { return m_methods.size(); }
	const string& GetMethod(int i) { return m_methods[i]; }

	//////////////////////////////////////////////////////////////////////////
	int            GetEventCount() { return m_events.size(); }
	const string& GetEvent(int i) { return m_events[i]; }
};
