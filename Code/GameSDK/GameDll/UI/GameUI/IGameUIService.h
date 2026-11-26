#pragma once

#include "GameUIContracts.h"

#include <CryFairyGUI/Interface/FairyGuiHandles.h>

#include <cstdint>

struct ISystem;

namespace Cry::FairyGUI
{
struct IFairyGuiSystem;
}

namespace GameUI
{
class IGameUIService
{
public:
	virtual ~IGameUIService() = default;

	virtual bool Initialize() = 0;
	virtual bool IsAvailable() const = 0;
	virtual void Update() = 0;
	virtual void SetRuntimePresentationEnabled(bool enabled) = 0;
	virtual bool IsRuntimePresentationEnabled() const = 0;
	virtual Cry::FairyGUI::IFairyGuiSystem* GetRuntime() const = 0;
	virtual bool LoadPackage(EPackage package, const char* path) = 0;
	virtual void UnloadPackage(EPackage package) = 0;
	virtual bool CreateObject(EPackage package, const char* resourceName,
		Cry::FairyGUI::SFairyGuiObjectHandle& outObject) = 0;
	virtual bool Publish(Cry::FairyGUI::SFairyGuiBusinessEventType type,
		Cry::FairyGUI::SFairyGuiBusinessEventSchema schema,
		const Cry::FairyGUI::SFairyGuiBusinessEventField* pFields,
		uint32_t fieldCount,
		Cry::FairyGUI::SFairyGuiObjectHandle source = {}) = 0;
	virtual Cry::FairyGUI::SFairyGuiEventSubscriptionHandle Subscribe(
		Cry::FairyGUI::SFairyGuiBusinessEventType type,
		Cry::FairyGUI::SFairyGuiBusinessEventSchema schema,
		Cry::FairyGUI::FairyGuiBusinessEventCallback callback,
		void* pUserData,
		int32_t priority = 0,
		bool once = false) = 0;
	virtual bool Unsubscribe(Cry::FairyGUI::SFairyGuiEventSubscriptionHandle subscription) = 0;
	virtual void Shutdown() = 0;
};
}
