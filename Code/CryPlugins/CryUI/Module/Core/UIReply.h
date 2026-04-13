#pragma once

namespace CryUI
{

class FReply
{
public:
	static FReply Handled()
	{
		return FReply(true);
	}

	static FReply Unhandled()
	{
		return FReply(false);
	}

	FReply& CaptureMouse()
	{
		m_captureMouse = true;
		return *this;
	}

	FReply& ReleaseMouse()
	{
		m_releaseMouse = true;
		return *this;
	}

	FReply& SetKeyboardFocus()
	{
		m_setKeyboardFocus = true;
		return *this;
	}

	bool IsHandled() const
	{
		return m_handled;
	}

	bool WantsMouseCapture() const
	{
		return m_captureMouse;
	}

	bool WantsMouseRelease() const
	{
		return m_releaseMouse;
	}

	bool WantsKeyboardFocus() const
	{
		return m_setKeyboardFocus;
	}

private:
	explicit FReply(bool handled)
		: m_handled(handled)
	{
	}

private:
	bool m_handled = false;
	bool m_captureMouse = false;
	bool m_releaseMouse = false;
	bool m_setKeyboardFocus = false;
};

}