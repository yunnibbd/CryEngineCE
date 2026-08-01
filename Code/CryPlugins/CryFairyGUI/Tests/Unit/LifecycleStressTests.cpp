#include "TestAssets.h"
#include "TestHarness.h"

#include "Format/PackageParser.h"
#include "Runtime/Foundation/UIContext.h"
#include "Runtime/Controls/GComponent.h"
#include "Runtime/Controller/Controller.h"
#include "Runtime/Package/ObjectFactory.h"
#include "Runtime/Package/PackageRegistry.h"

#include <cstdio>
#include <string>
#include <vector>

namespace Cry::FairyGUI::Tests
{
namespace
{
class CNullFileSystem final : public IFileSystem
{
public:
	bool ReadAllBytes(const char*, std::vector<uint8_t>&, std::string& outError) override
	{
		outError = "not used by the fixture lifecycle test";
		return false;
	}
};

class CNullRenderer final : public IRuntimeRenderer
{
public:
	void BeginFrame(uint64_t, uint32_t, uint32_t, float) override {}
	void SubmitFrame(const FRenderFrame&, const CDrawList&) override {}
	void EndFrame() override {}
};

class CFixedClock final : public IClock
{
public:
	double GetUiTimeSeconds() const override { return time; }
	double time = 0.0;
};

class CCountingTextureProvider final : public ITextureProvider
{
public:
	FTextureHandle RequestTexture(const FTextureRequest&) override
	{
		++requests;
		return nextHandle++;
	}
	void ReleaseTexture(FTextureHandle) override { ++releases; }

	uint32_t requests = 0;
	uint32_t releases = 0;
	FTextureHandle nextHandle = 1000;
};

void AppendObjectTree(const CGObject& object, std::string& output, uint32_t depth = 0)
{
	char line[256];
	const int length = std::snprintf(line, sizeof(line), "%u %s %u %.1f %.1f %.1f %.1f\n", depth, object.Name().c_str(),
		static_cast<uint32_t>(object.Type()), object.Position().x, object.Position().y,
		object.Size().x, object.Size().y);
	if (length > 0) output.append(line, static_cast<size_t>(length));
	const auto* pComponent = dynamic_cast<const CGComponent*>(&object);
	if (pComponent == nullptr) return;
	for (size_t index = 0; index < pComponent->ChildCount(); ++index)
	{
		AppendObjectTree(*pComponent->ChildAt(index), output, depth + 1u);
	}
}
}

FGUI_TEST(OfficialPackageSurvivesOneHundredLoadCreateDestroyUnloadCycles)
{
	const std::vector<uint8_t> fixture = LoadBase64Fixture("joystick.fui.b64");
	FGUI_REQUIRE(!fixture.empty());
	CNullFileSystem fileSystem;
	CNullRenderer renderer;
	CFixedClock clock;
	CCountingTextureProvider textures;
	CUIContext context({ &fileSystem, &textures, &renderer, nullptr, nullptr, nullptr, &clock, nullptr });
	FGUI_REQUIRE(context.IsValid());
	CPackageRegistry packages;
	CObjectFactory factory(context, packages);

	for (uint32_t cycle = 0; cycle < 100u; ++cycle)
	{
		auto parsed = Format::CPackageParser::Parse(Format::FOwnedBuffer(fixture),
			{ {}, Format::EUtf8Policy::Strict, "fixture://joystick.fui" });
		FGUI_REQUIRE(parsed);
		const SFairyGuiPackageHandle handle = packages.Add("ui/joystick.fui", parsed.TakeValue());
		FGUI_REQUIRE(handle.IsValid());
		std::shared_ptr<CUIPackage> package = packages.Acquire(handle);
		FGUI_REQUIRE(package != nullptr);
		auto created = factory.Create(*package, "Main");
		if (!created)
		{
			ReportFailure("factory.Create(*package, \"Main\")", __FILE__, __LINE__, created.Error().message);
			return;
		}
		std::unique_ptr<CGObject> root = created.TakeValue();
		if (cycle == 0u)
		{
			std::string objectTree;
			AppendObjectTree(*root, objectTree);
			FGUI_CHECK(objectTree == LoadTestText("Differential/joystick_object_tree_v1.oracle"));
			const std::string metadata = LoadTestText("Differential/joystick_oracle_v1.json");
			FGUI_CHECK(metadata.find("94fa2231db6814ce26631823ea6f2fafc442eb0c") != std::string::npos);
			FGUI_CHECK(metadata.find("ec241eb647c17356efe745a8d1c5e4fc99759ead20faef298cfe1ef83fd6fc50") != std::string::npos);

			auto* pMain = dynamic_cast<CGComponent*>(root.get());
			FGUI_REQUIRE(pMain != nullptr);
			auto* pJoystick = dynamic_cast<CGComponent*>(pMain->FindChildByName("joystick"));
			FGUI_REQUIRE(pJoystick != nullptr);
			CController* pButtonController = pJoystick->FindController("button");
			FGUI_REQUIRE(pButtonController != nullptr);
			FGUI_CHECK(pButtonController->PageCount() == 4u);
			FGUI_CHECK(pButtonController->SelectedPageName() == "up");
			CGObject* pThumb = pJoystick->FindChildByName("thumb");
			FGUI_REQUIRE(pThumb != nullptr);
			FGUI_CHECK(pThumb->IsVisible());
			FGUI_CHECK(!pThumb->DisplayObject()->IsVisible());
			FGUI_REQUIRE(pJoystick->SetControllerPage("button", "down"));
			FGUI_CHECK(pThumb->DisplayObject()->IsVisible());
			FGUI_REQUIRE(pJoystick->SetControllerPage("button", "up"));
			FGUI_CHECK(!pThumb->DisplayObject()->IsVisible());
			FGUI_REQUIRE(pJoystick->SetControllerPage("button", "selectedOver"));
			FGUI_CHECK(pThumb->DisplayObject()->IsVisible());

			pMain->SetSize(1136.0f, 740.0f);
			FGUI_REQUIRE(pMain->ResolveRelations());
			FGUI_CHECK(pMain->FindChildByName("joystick_center")->Position().y == 522.0f);
			FGUI_CHECK(pJoystick->Position().y == 451.0f);
			FGUI_CHECK(pMain->FindChildByName("joystick_touch")->Position().y == 430.0f);
		}
		FGUI_CHECK(context.Objects().LiveCount() > 1u);
		root->Dispose();
		root.reset();
		package.reset();
		FGUI_CHECK(context.Objects().LiveCount() == 0u);
		FGUI_CHECK(context.Textures().EntryCount() == 0u);
		const SFairyGuiRuntimeStats diagnostics = context.GetRuntimeStats();
		FGUI_CHECK(diagnostics.liveObjectCount == 0u);
		FGUI_CHECK(diagnostics.listenerCount == 0u);
		FGUI_CHECK(diagnostics.activeTweenCount == 0u);
		FGUI_CHECK(diagnostics.activeTransitionCount == 0u);
		FGUI_CHECK(diagnostics.activeTimerCount == 0u);
		FGUI_CHECK(diagnostics.pendingAsyncLoadCount == 0u);
		FGUI_CHECK(!diagnostics.hasFocus);
		FGUI_REQUIRE(packages.Remove(handle));
		FGUI_CHECK(packages.Resolve(handle) == nullptr);
		clock.time += 1.0 / 60.0;
		context.Update(1.0f / 60.0f);
		FGUI_CHECK(context.Tweens().ActiveCount() == 0u);
		FGUI_CHECK(context.Timers().ActiveCount() == 0u);
	}

	FGUI_CHECK(textures.requests == textures.releases);
	context.Shutdown();
	FGUI_CHECK(context.Objects().LiveCount() == 0u);
	FGUI_CHECK(context.Textures().EntryCount() == 0u);
}

FGUI_TEST(DeferredObjectTypesReturnAnExplicitCapabilityError)
{
	CUIContext context({});
	CPackageRegistry packages;
	Format::FPackageData packageData;
	packageData.header.id = "capability";
	packageData.header.name = "capability";
	Format::FPackageItem loader3d;
	loader3d.type = Format::EWirePackageItemType::Component;
	loader3d.objectType = Format::EWireObjectType::Loader3D;
	loader3d.id = "loader3d";
	loader3d.name = "Loader3D";
	packageData.items.push_back(loader3d);
	packageData.itemById[loader3d.id] = 0;
	packageData.itemByName[loader3d.name] = 0;
	Format::FPackageItem spine;
	spine.type = Format::EWirePackageItemType::Spine;
	spine.id = "spine";
	spine.name = "Spine";
	packageData.items.push_back(spine);
	packageData.itemById[spine.id] = 1;
	packageData.itemByName[spine.name] = 1;

	const SFairyGuiPackageHandle handle = packages.Add("capability.fui", std::move(packageData));
	FGUI_REQUIRE(handle.IsValid());
	std::shared_ptr<CUIPackage> package = packages.Acquire(handle);
	FGUI_REQUIRE(package != nullptr);
	CObjectFactory factory(context, packages);
	auto created = factory.Create(*package, "Loader3D");
	FGUI_CHECK(!created);
	FGUI_CHECK(created.Error().code == Format::EFuiErrorCode::UnsupportedItemType);
	FGUI_CHECK(created.Error().message.find("object type 18") != std::string::npos);
	FGUI_CHECK(created.Error().message.find("capability") != std::string::npos);
	created = factory.Create(*package, "Spine");
	FGUI_CHECK(!created);
	FGUI_CHECK(created.Error().code == Format::EFuiErrorCode::UnsupportedItemType);
	FGUI_CHECK(created.Error().message.find("package item type 9") != std::string::npos);
	FGUI_CHECK(created.Error().message.find("capability") != std::string::npos);
	FGUI_CHECK(context.Objects().LiveCount() == 0u);
}
}
