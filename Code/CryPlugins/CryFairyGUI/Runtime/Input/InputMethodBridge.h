#pragma once

#include "InputTypes.h"

#include <functional>
#include <utility>

namespace Cry::FairyGUI
{
struct IInputMethodBridge
{
	using FConsumer = std::function<void(const FImeInput&)>;

	virtual ~IInputMethodBridge() = default;
	virtual void SetConsumer(FConsumer consumer) = 0;
	virtual bool Submit(FImeInput input) = 0;
	virtual void CancelComposition() = 0;
	virtual bool IsComposing() const = 0;
};

// Platform-neutral state machine shared by native window integrations and tests.
// It validates at the boundary so malformed platform strings never enter widgets.
class CInputMethodBridge final : public IInputMethodBridge
{
public:
	void SetConsumer(FConsumer consumer) override { m_consumer = std::move(consumer); }
	bool Submit(FImeInput input) override;
	void CancelComposition() override;
	bool IsComposing() const override { return m_composing; }

private:
	void Deliver(const FImeInput& input) const;

	FConsumer m_consumer;
	bool m_composing = false;
};
}
