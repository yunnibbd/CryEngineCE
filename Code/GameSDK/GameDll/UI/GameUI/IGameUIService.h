#pragma once

#include "GameUIContracts.h"

#include <CryGameUI/Interface/ICryGameUI.h>
#include <memory>

struct ISystem;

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
	virtual Cry::GameUI::ICryGameUI* GetRuntime() const = 0;
	virtual bool HandleBack() = 0;
	virtual bool Publish(EBusinessEventType type, EBusinessEventSchema schema,
		const SBusinessEventField* fields, uint32_t fieldCount) = 0;
	virtual SBusinessEventSubscription Subscribe(EBusinessEventType type, EBusinessEventSchema schema,
		BusinessEventCallback callback, void* userData, int32_t priority = 0, bool once = false) = 0;
	virtual bool Unsubscribe(SBusinessEventSubscription subscription) = 0;
	virtual void Shutdown() = 0;
};

std::unique_ptr<IGameUIService> CreateGameUIService(ISystem* system, bool dedicatedServer);
}
