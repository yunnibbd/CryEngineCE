#include "TestHarness.h"

#include "Runtime/Events/BusinessEventBridge.h"

#include <cstdint>
#include <vector>

namespace Cry::FairyGUI::Tests
{
namespace
{
constexpr SFairyGuiBusinessEventType kInventoryChanged = { 0x1001 };
constexpr SFairyGuiBusinessEventSchema kInventoryChangedV1 = { 0x2001 };

struct FRecordContext
{
	std::vector<int>* pOrder = nullptr;
	int value = 0;
};

void RecordEvent(const SFairyGuiBusinessEvent&, void* pUserData)
{
	FRecordContext& context = *static_cast<FRecordContext*>(pUserData);
	context.pOrder->push_back(context.value);
}

struct FMutationContext
{
	CBusinessEventBridge* pBridge = nullptr;
	SFairyGuiEventSubscriptionHandle subscriptionToRemove;
	uint32_t callCount = 0;
};

void RemoveAnotherListener(const SFairyGuiBusinessEvent&, void* pUserData)
{
	FMutationContext& context = *static_cast<FMutationContext*>(pUserData);
	++context.callCount;
	context.pBridge->Unsubscribe(context.subscriptionToRemove);
}

void CountEvent(const SFairyGuiBusinessEvent&, void* pUserData)
{
	++*static_cast<uint32_t*>(pUserData);
}
}

FGUI_TEST(BusinessEventBridgeMatchesTypeSchemaAndPriority)
{
	CBusinessEventBridge bridge;
	std::vector<int> order;
	FRecordContext low = { &order, 1 };
	FRecordContext highFirst = { &order, 2 };
	FRecordContext highSecond = { &order, 3 };
	FRecordContext wrongSchema = { &order, 4 };

	FGUI_REQUIRE(bridge.Subscribe(kInventoryChanged, kInventoryChangedV1,
		&RecordEvent, &low, -10).IsValid());
	FGUI_REQUIRE(bridge.Subscribe(kInventoryChanged, kInventoryChangedV1,
		&RecordEvent, &highFirst, 10).IsValid());
	FGUI_REQUIRE(bridge.Subscribe(kInventoryChanged, kInventoryChangedV1,
		&RecordEvent, &highSecond, 10).IsValid());
	FGUI_REQUIRE(bridge.Subscribe(kInventoryChanged, { 0x2002 },
		&RecordEvent, &wrongSchema, 100).IsValid());

	const SFairyGuiBusinessEventField fields[] = {
		{ 1, SFairyGuiBusinessValue::UnsignedInteger(42) },
		{ 2, SFairyGuiBusinessValue::Utf8Literal("inventory") }
	};
	const SFairyGuiBusinessEvent event = {
		kInventoryChanged, kInventoryChangedV1, {}, fields, 2
	};
	uint32_t delivered = 0;
	FGUI_REQUIRE(bridge.Dispatch(event, &delivered)
		== EBusinessEventDispatchResult::Success);
	FGUI_CHECK(delivered == 3);
	FGUI_REQUIRE(order.size() == 3);
	FGUI_CHECK(order[0] == 2);
	FGUI_CHECK(order[1] == 3);
	FGUI_CHECK(order[2] == 1);
}

FGUI_TEST(BusinessEventBridgeDispatchSnapshotSurvivesMutation)
{
	CBusinessEventBridge bridge;
	uint32_t removedListenerCalls = 0;
	uint32_t onceListenerCalls = 0;
	FMutationContext mutation = { &bridge };

	FGUI_REQUIRE(bridge.Subscribe(kInventoryChanged, kInventoryChangedV1,
		&RemoveAnotherListener, &mutation, 20).IsValid());
	mutation.subscriptionToRemove = bridge.Subscribe(kInventoryChanged,
		kInventoryChangedV1, &CountEvent, &removedListenerCalls, 10);
	FGUI_REQUIRE(mutation.subscriptionToRemove.IsValid());
	FGUI_REQUIRE(bridge.Subscribe(kInventoryChanged, kInventoryChangedV1,
		&CountEvent, &onceListenerCalls, 0, true).IsValid());

	const SFairyGuiBusinessEvent event = { kInventoryChanged, kInventoryChangedV1 };
	uint32_t delivered = 0;
	FGUI_REQUIRE(bridge.Dispatch(event, &delivered)
		== EBusinessEventDispatchResult::Success);
	FGUI_CHECK(delivered == 2);
	FGUI_CHECK(mutation.callCount == 1);
	FGUI_CHECK(removedListenerCalls == 0);
	FGUI_CHECK(onceListenerCalls == 1);
	FGUI_CHECK(bridge.ListenerCount() == 1);

	FGUI_REQUIRE(bridge.Dispatch(event, &delivered)
		== EBusinessEventDispatchResult::Success);
	FGUI_CHECK(delivered == 1);
	FGUI_CHECK(mutation.callCount == 2);
	FGUI_CHECK(onceListenerCalls == 1);
}

FGUI_TEST(BusinessEventBridgeRejectsInvalidPayloadsWithoutDelivery)
{
	CBusinessEventBridge bridge;
	uint32_t calls = 0;
	FGUI_REQUIRE(bridge.Subscribe(kInventoryChanged, kInventoryChangedV1,
		&CountEvent, &calls).IsValid());

	const SFairyGuiBusinessEventField duplicateFields[] = {
		{ 7, SFairyGuiBusinessValue::Boolean(true) },
		{ 7, SFairyGuiBusinessValue::Number(1.0) }
	};
	const SFairyGuiBusinessEvent duplicateEvent = {
		kInventoryChanged, kInventoryChangedV1, {}, duplicateFields, 2
	};
	uint32_t delivered = 99;
	FGUI_CHECK(bridge.Dispatch(duplicateEvent, &delivered)
		== EBusinessEventDispatchResult::DuplicateField);
	FGUI_CHECK(delivered == 0);

	const char invalidUtf8[] = { static_cast<char>(0xc3), static_cast<char>(0x28) };
	const SFairyGuiBusinessEventField invalidTextField = {
		8, SFairyGuiBusinessValue::Utf8(invalidUtf8, 2)
	};
	const SFairyGuiBusinessEvent invalidTextEvent = {
		kInventoryChanged, kInventoryChangedV1, {}, &invalidTextField, 1
	};
	FGUI_CHECK(bridge.Dispatch(invalidTextEvent, &delivered)
		== EBusinessEventDispatchResult::InvalidUtf8);
	FGUI_CHECK(delivered == 0);
	FGUI_CHECK(calls == 0);
}

FGUI_TEST(BusinessEventBridgeResetInvalidatesExistingHandles)
{
	CBusinessEventBridge bridge;
	uint32_t calls = 0;
	const SFairyGuiEventSubscriptionHandle oldHandle = bridge.Subscribe(
		kInventoryChanged, kInventoryChangedV1, &CountEvent, &calls);
	FGUI_REQUIRE(oldHandle.IsValid());
	bridge.Reset();
	FGUI_CHECK(bridge.ListenerCount() == 0);
	FGUI_CHECK(!bridge.Unsubscribe(oldHandle));

	const SFairyGuiEventSubscriptionHandle newHandle = bridge.Subscribe(
		kInventoryChanged, kInventoryChangedV1, &CountEvent, &calls);
	FGUI_REQUIRE(newHandle.IsValid());
	FGUI_CHECK(newHandle != oldHandle);
	FGUI_CHECK(bridge.Unsubscribe(newHandle));
}
}
