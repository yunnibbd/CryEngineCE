// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

struct IWindowMessageHandler;

struct IImeManager
{
	virtual ~IImeManager() {}
	// Check if IME is supported
	virtual bool IsImeSupported() = 0;

	// Registers the UI/window-system IME message handler. Returns false if IME is disabled.
	virtual bool SetMessageHandler(IWindowMessageHandler* pHandler) = 0;
};
