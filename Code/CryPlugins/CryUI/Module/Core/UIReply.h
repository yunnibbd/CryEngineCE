#pragma once

namespace CryUI
{

class FReply
{
public:
	static FReply Handled() { return FReply(true); }
	static FReply Unhandled() { return FReply(false); }

	bool IsHandled() const { return m_handled; }

private:
	explicit FReply(bool handled) : m_handled(handled) {}
	bool m_handled = false;
};

}
