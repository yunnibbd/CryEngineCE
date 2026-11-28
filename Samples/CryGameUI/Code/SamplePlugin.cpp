#include <CryCore/Project/CryModuleDefs.h>

#define eCryModule eCryM_EnginePlugin
#include <CryCore/Platform/platform.h>
#include <CryCore/Platform/platform_impl.inl>
#include <CrySystem/File/ICryPak.h>
#include <CrySystem/ICryPluginManager.h>
#include <ICryGameUI.h>
#include "ProductionDemo.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <numeric>
#include <vector>

namespace
{
using namespace Cry::GameUI;

class CGameUISample final : public Cry::IEnginePlugin
{
public:
	CRYINTERFACE_SIMPLE(Cry::IEnginePlugin)
	CRYGENERATE_SINGLETONCLASS_GUID(CGameUISample, "CryGameUISample", "3f416948-996a-4b01-a38b-882e2bc3b839"_cry_guid)

	~CGameUISample() override
	{
		if (ICryGameUI* ui = Runtime())
		{
			m_production.Close(*ui);
			Close(*ui);
		}
	}

	bool Initialize(SSystemGlobalEnvironment&, const SSystemInitParams&) override
	{
		EnableUpdate(EUpdateStep::BeforeRender, true);
		return true;
	}

	void UpdateBeforeRender() override
	{
		ICryGameUI* ui = Runtime();
		if (!ui)
			return;
		if (!m_fieldsRegistered)
		{
			CProductionDemo::RegisterFields(*ui);
			m_fieldsRegistered = true;
		}
		const bool playing = !gEnv->IsEditor() || gEnv->IsEditorGameMode();
		if (playing == m_playing)
			return;
		m_playing = playing;
		if (!playing)
		{
			m_production.Close(*ui);
			Close(*ui);
			return;
		}
		if (!m_production.Start(*ui))
			Open(*ui, EPage::Dashboard);
	}

private:
	enum class EPage : size_t { Dashboard, Inventory, Profile };
	static constexpr size_t RowCount = 10000;
	static constexpr char ProfilePath[] = "%USER%/CryGameUISample-profile.txt";

	void Close(ICryGameUI& ui)
	{
		for (CanvasId& canvas : m_pages)
		{
			if (canvas)
				ui.DestroyCanvas(canvas);
			canvas = 0;
		}
	}

	void Open(ICryGameUI& ui, EPage page)
	{
		const char* paths[] = { "UI/CppSample.uicanvas", "UI/Inventory.uicanvas", "UI/Profile.uicanvas" };
		const size_t index = static_cast<size_t>(page);
		CanvasId& canvas = m_pages[index];
		if (canvas)
		{
			ui.SetLauncherCanvas(canvas, true);
			return;
		}
		canvas = ui.CreateCanvas(paths[index]);
		if (!canvas)
			return;
		ui.SetActionHandler(canvas, OnAction, this);
		if (page == EPage::Dashboard)
			LoadDashboard(ui, canvas);
		else if (page == EPage::Inventory)
		{
			const SListEntry categories[] = { { 1, "All equipment" }, { 2, "Categories" },
				{ 3, "Field kit", 2 }, { 4, "Communications", 2 }, { 5, "Navigation", 2 } };
			ui.SetListEntries(canvas, "categories", categories, CRY_ARRAY_COUNT(categories));
			ui.SetSelectedListKey(canvas, "categories", 1);
			m_inventoryOrder.resize(RowCount);
			std::iota(m_inventoryOrder.begin(), m_inventoryOrder.end(), uint64(1));
			RefreshInventory(ui, canvas);
		}
		else if (gEnv->pCryPak)
		{
			if (FILE* file = gEnv->pCryPak->FOpen(ProfilePath, "rb"))
			{
				std::array<char, 4097> text{};
				gEnv->pCryPak->FReadRaw(text.data(), 1, text.size() - 1, file);
				gEnv->pCryPak->FClose(file);
				ui.SetBinding(canvas, "profile.notes", SBindingValue::Text(text.data()));
			}
		}
		ui.SetLauncherCanvas(canvas, true);
		CryLogAlways("[CryGameUISample] Opened %s", paths[index]);
	}

	void LoadDashboard(ICryGameUI& ui, CanvasId canvas)
	{
		std::vector<string> labels(RowCount);
		std::vector<SListItem> items;
		items.reserve(RowCount);
		for (size_t i = 0; i < RowCount; ++i)
		{
			labels[i].Format("Item %zu", i + 1);
			items.push_back({ i + 1, labels[i].c_str() });
		}
		ui.SetListItems(canvas, "entries", items.data(), items.size());
		ui.SetTextParameter(canvas, "selection", "key", "—");
		UpdateCounter(ui, canvas);
		CryLogAlways("[CryGameUISample] Ready with %zu entries", RowCount);
	}

	void RefreshInventory(ICryGameUI& ui, CanvasId canvas)
	{
		const uint64 category = ui.GetSelectedListKey(canvas, "categories");
		const SListField categories[] = { { "row.category", SBindingValue::Text("Field kit") },
			{ "row.category", SBindingValue::Text("Communications") }, { "row.category", SBindingValue::Text("Navigation") } };
		std::vector<string> labels;
		std::vector<SListEntry> items;
		labels.reserve(m_inventoryOrder.size());
		items.reserve(m_inventoryOrder.size());
		for (uint64 key : m_inventoryOrder)
		{
			const uint64 group = (key - 1) % CRY_ARRAY_COUNT(categories);
			if (category >= 3 && category != group + 3)
				continue;
			labels.push_back(string().Format("Equipment %llu", static_cast<unsigned long long>(key)));
			items.push_back({ key, labels.back().c_str(), 0, &categories[group], 1 });
		}
		ui.SetListEntries(canvas, "items", items.data(), items.size());
	}

	void HandleInventoryAction(ICryGameUI& ui, CanvasId canvas, const char* action)
	{
		if (std::strcmp(action, "itemMenu") == 0)
		{
			SBindingValue selection;
			if (ui.GetBinding(canvas, "inventory.menu", selection) && selection.text == "reset")
			{
				std::sort(m_inventoryOrder.begin(), m_inventoryOrder.end());
				RefreshInventory(ui, canvas);
				ui.SetText(canvas, "status", "Equipment order restored.");
			}
			else
			{
				const uint64 key = ui.GetSelectedListKey(canvas, "items");
				ui.SetText(canvas, "status", string().Format("Selected equipment %llu", static_cast<unsigned long long>(key)).c_str());
			}
			return;
		}
		SListAction row;
		if (!ui.PopListAction(canvas, row))
			return;
		if (row.action == "category")
			RefreshInventory(ui, canvas);
		else if (row.action == "moveItem")
		{
			const auto source = std::find(m_inventoryOrder.begin(), m_inventoryOrder.end(), row.key);
			const auto target = row.targetKey ? std::find(m_inventoryOrder.begin(), m_inventoryOrder.end(), row.targetKey)
				: std::prev(m_inventoryOrder.end());
			if (source != m_inventoryOrder.end() && target != m_inventoryOrder.end())
			{
				std::iter_swap(source, target);
				RefreshInventory(ui, canvas);
				ui.SetSelectedListKey(canvas, "items", row.key);
				ui.SetText(canvas, "status", "Equipment order updated.");
				CryLogAlways("[CryGameUISample] Reordered equipment %llu", static_cast<unsigned long long>(row.key));
			}
		}
		else if (row.action == "selectItem")
			ui.SetText(canvas, "status", string().Format("Selected equipment %llu", static_cast<unsigned long long>(row.key)).c_str());
	}

	static void SaveProfile(ICryGameUI& ui, CanvasId canvas)
	{
		SBindingValue binding;
		if (!gEnv->pCryPak || !ui.GetBinding(canvas, "profile.notes", binding))
			return;
		bool saved = false;
		if (FILE* file = gEnv->pCryPak->FOpen(ProfilePath, "wb"))
		{
			saved = gEnv->pCryPak->FWrite(binding.text.c_str(), 1, binding.text.size(), file) == binding.text.size();
			saved = gEnv->pCryPak->FClose(file) == 0 && saved;
		}
		ui.SetText(canvas, "status", saved ? "Profile saved." : "Could not save profile.");
		if (saved)
			CryLogAlways("[CryGameUISample] Saved profile notes (%zu bytes)", binding.text.size());
	}

	static ICryGameUI* Runtime()
	{
		Cry::IPluginManager* manager = gEnv && gEnv->pSystem ? gEnv->pSystem->GetIPluginManager() : nullptr;
		return manager ? manager->QueryPlugin<ICryGameUI>() : nullptr;
	}

	static void OnAction(CanvasId canvas, const char* action, void* context)
	{
		ICryGameUI* ui = Runtime();
		if (!ui)
			return;
		auto& sample = *static_cast<CGameUISample*>(context);
		if (std::strcmp(action, "dashboard") == 0) { sample.Open(*ui, EPage::Dashboard); return; }
		if (std::strcmp(action, "inventory") == 0) { sample.Open(*ui, EPage::Inventory); return; }
		if (std::strcmp(action, "profile") == 0) { sample.Open(*ui, EPage::Profile); return; }
		if (std::strcmp(action, "saveProfile") == 0) { SaveProfile(*ui, canvas); return; }
		if (canvas == sample.m_pages[static_cast<size_t>(EPage::Inventory)])
		{
			sample.HandleInventoryAction(*ui, canvas, action);
			return;
		}
		if (std::strcmp(action, "increase") == 0)
			sample.m_value = std::min(5, sample.m_value + 1);
		else if (std::strcmp(action, "decrease") == 0)
			sample.m_value = std::max(0, sample.m_value - 1);
		else if (std::strcmp(action, "inspect") == 0)
		{
			SListAction row;
			if (!ui->PopListAction(canvas, row))
				return;
			const uint64 selection = row.key;
			ui->SetTextParameter(canvas, "selection", "key", string().Format("%llu", static_cast<unsigned long long>(selection)));
			CryLogAlways("[CryGameUISample] Selected key %llu", static_cast<unsigned long long>(selection));
			return;
		}
		else
			return;
		sample.UpdateCounter(*ui, canvas);
		CryLogAlways("[CryGameUISample] Counter %d", sample.m_value);
	}

	void UpdateCounter(ICryGameUI& ui, CanvasId canvas) const
	{
		ui.SetTextParameter(canvas, "counter.amount", "count", string().Format("%d", m_value));
		ui.SetBinding(canvas, "counter.progress", SBindingValue::Number(m_value / 5.0f));
	}

	std::array<CanvasId, 3> m_pages{};
	CProductionDemo m_production;
	std::vector<uint64> m_inventoryOrder;
	int m_value = 0;
	bool m_playing = false;
	bool m_fieldsRegistered = false;
};

CRYREGISTER_SINGLETON_CLASS(CGameUISample)
}
