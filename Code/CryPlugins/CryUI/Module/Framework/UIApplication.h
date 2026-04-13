#pragma once

#include "Framework/UIWindow.h"

namespace CryUI
{

class UIApplication
{
public:
	void SetMainWindow(const TSharedPtr<UIWindow>& window)
	{
		m_mainWindow = window;
	}

	TSharedPtr<UIWindow> GetMainWindow() const
	{
		return m_mainWindow;
	}

	void Tick(float deltaTime)
	{
		m_drawList.Reset();

		if (m_mainWindow)
		{
			m_mainWindow->Tick(deltaTime);
			m_mainWindow->Paint(m_drawList);
		}
	}

	void Resize(const FVector2f& size)
	{
		if (m_mainWindow)
		{
			m_mainWindow->Resize(size);
		}
	}

	void OnMouseMove(const FPointerEvent& event)
	{
		if (m_mainWindow)
		{
			m_mainWindow->RouteMouseMove(event);
		}
	}

	void OnMouseButtonDown(const FPointerEvent& event)
	{
		if (m_mainWindow)
		{
			m_mainWindow->RouteMouseButtonDown(event);
		}
	}

	void OnMouseButtonUp(const FPointerEvent& event)
	{
		if (m_mainWindow)
		{
			m_mainWindow->RouteMouseButtonUp(event);
		}
	}

	void OnMouseWheel(const FPointerEvent& event)
	{
		if (m_mainWindow)
		{
			m_mainWindow->RouteMouseWheel(event);
		}
	}

	void OnKeyDown(const FKeyEvent& event)
	{
		if (m_mainWindow)
		{
			m_mainWindow->RouteKeyDown(event);
		}
	}

	void OnChar(const FCharacterEvent& event)
	{
		if (m_mainWindow)
		{
			m_mainWindow->RouteChar(event);
		}
	}

	const FDrawList& GetDrawList() const
	{
		return m_drawList;
	}

private:
	TSharedPtr<UIWindow> m_mainWindow;
	FDrawList m_drawList;
};

}