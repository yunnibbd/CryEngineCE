#pragma once

#include <ICryGameUI.h>
#include <CrySystem/File/ICryPak.h>

#include <array>
#include <cstring>
#include <vector>

namespace Cry::GameUI
{
class CProductionDemo
{
public:
	static void RegisterFields(ICryGameUI& ui)
	{
		for (const SBindingDescriptor& field : Fields)
			ui.RegisterBinding(field);
		ui.RegisterProjectControl({ "Workbench navigation", "UI/Production/Navigation.uiwidget" });
		ui.RegisterAction("settings", "Open the production settings page");
		ui.RegisterAction("inventory", "Open the inventory table");
		ui.RegisterAction("hud", "Open the HUD preview");
		ui.RegisterAction("askSave", "Open the settings confirmation");
		ui.RegisterAction("save", "Save production settings");
		ui.RegisterAction("cancel", "Close the settings confirmation");
		ui.RegisterAction("back", "Return from the settings confirmation");
		ui.RegisterAction("filter", "Apply the inventory filter");
		ui.RegisterAction("selectItem", "Select an inventory row");
		ui.RegisterAction("pinItem", "Pin or unpin an inventory item");
		ui.RegisterAction("damage", "Play the HUD damage feedback");
	}

	bool Start(ICryGameUI& ui)
	{
		if (!gEnv->pCryPak || !gEnv->pCryPak->IsFileExist(CanvasPaths[0])
		    || !gEnv->pCryPak->IsFileExist(CanvasPaths[1]) || !gEnv->pCryPak->IsFileExist(CanvasPaths[2]))
			return false;
		return Open(ui, 0);
	}

	void Close(ICryGameUI& ui)
	{
		m_activeCanvas = 0;
		for (CanvasId& canvas : m_pages)
		{
			if (canvas)
				ui.DestroyCanvas(canvas);
			canvas = 0;
		}
	}

private:
	static constexpr const char* CanvasPaths[] = {
		"UI/Production/Settings.uicanvas", "UI/Production/InventoryTable.uicanvas", "UI/Production/Hud.uicanvas"
	};
	static constexpr SBindingDescriptor Fields[] = {
		{ "settings.notes", EBindingType::Text, "Saved player notes" },
		{ "settings.shortcuts", EBindingType::Toggle, "Enable shortcuts" },
		{ "settings.actionKey", EBindingType::Text, "Local action key" },
		{ "inventory.filter", EBindingType::Text, "Filter items by name, quantity or category" },
		{ "hud.health", EBindingType::Number, "Player health" },
		{ "profile.notes", EBindingType::Text, "Sample profile notes" },
	};
	static constexpr char NotesPath[] = "%USER%/CryGameUI-production-notes.txt";

	bool Open(ICryGameUI& ui, size_t page)
	{
		CanvasId& canvas = m_pages[page];
		if (!canvas)
		{
			canvas = ui.CreateCanvas(CanvasPaths[page]);
			if (!canvas)
				return false;
			ui.SetActionHandler(canvas, &OnAction, this);
			if (page == 1)
				PopulateInventory(ui, canvas);
			else if (page == 0)
				ReadNotes(ui, canvas);
		}
		if (canvas == m_activeCanvas)
			return true;
		if (!ui.SetViewportLayer(PrimaryViewport, canvas, 10, true, true))
			return false;
		if (m_activeCanvas && !ui.TransitionViewportPages(PrimaryViewport, m_activeCanvas, canvas))
			ui.RemoveViewportLayer(PrimaryViewport, m_activeCanvas);
		m_activeCanvas = canvas;
		CryLogAlways("[CryGameUI Production] Opened %s", CanvasPaths[page]);
		return true;
	}

	static void PopulateInventory(ICryGameUI& ui, CanvasId canvas)
	{
		constexpr size_t count = 10000;
		std::vector<string> names(count);
		std::vector<std::array<SListField, 4>> fields(count);
		std::vector<SListEntry> rows;
		rows.reserve(count);
		const char* categories[] = { "Field equipment", "Navigation", "Medical", "Communications" };
		for (size_t i = 0; i < count; ++i)
		{
			names[i].Format("Equipment %05zu", i + 1);
			fields[i] = { SListField{ "category", SBindingValue::Text(categories[i % 4]) },
			              SListField{ "quantity", SBindingValue::Number(static_cast<float>(i * 7 % 89 + 1)) },
			              SListField{ "height", SBindingValue::Number((i % 5 == 0) ? 46.0f : 34.0f) },
			              SListField{ "pinned", SBindingValue::Toggle(false) } };
			rows.push_back({ i + 1, names[i].c_str(), 0, fields[i].data(), fields[i].size() });
		}
		if (ui.SetListEntries(canvas, "inventory", rows.data(), rows.size()))
			CryLogAlways("[CryGameUI Production] Inventory loaded %zu keyed rows", rows.size());
	}

	static void ReadNotes(ICryGameUI& ui, CanvasId canvas)
	{
		if (FILE* file = gEnv->pCryPak->FOpen(NotesPath, "rb"))
		{
			std::array<char, 4097> text{};
			gEnv->pCryPak->FReadRaw(text.data(), 1, text.size() - 1, file);
			gEnv->pCryPak->FClose(file);
			ui.SetBinding(canvas, "settings.notes", SBindingValue::Text(text.data()));
		}
	}

	static void SaveNotes(ICryGameUI& ui, CanvasId canvas)
	{
		SBindingValue value;
		if (!ui.GetBinding(canvas, "settings.notes", value))
			return;
		bool saved = false;
		if (FILE* file = gEnv->pCryPak->FOpen(NotesPath, "wb"))
		{
			saved = gEnv->pCryPak->FWrite(value.text.c_str(), 1, value.text.size(), file) == value.text.size();
			saved &= gEnv->pCryPak->FClose(file) == 0;
		}
		ui.SetText(canvas, "status", saved ? "Settings saved." : "Settings could not be saved.");
		if (saved)
			CryLogAlways("[CryGameUI Production] Saved %zu note bytes", value.text.size());
	}

	static void OnAction(CanvasId canvas, const char* action, void* context)
	{
		auto& sample = *static_cast<CProductionDemo*>(context);
		auto* plugins = gEnv->pSystem->GetIPluginManager();
		ICryGameUI* ui = plugins ? plugins->QueryPlugin<ICryGameUI>() : nullptr;
		if (!ui)
			return;
		if (std::strcmp(action, "settings") == 0) { sample.Open(*ui, 0); return; }
		if (std::strcmp(action, "inventory") == 0) { sample.Open(*ui, 1); return; }
		if (std::strcmp(action, "hud") == 0) { sample.Open(*ui, 2); return; }
		if (std::strcmp(action, "askSave") == 0)
		{
			ui->SetGroupVisible(canvas, "confirmation", true);
			ui->PushInputGroup(canvas, "confirmation");
		}
		else if (std::strcmp(action, "save") == 0 || std::strcmp(action, "cancel") == 0 || std::strcmp(action, "back") == 0)
		{
			if (std::strcmp(action, "save") == 0)
				SaveNotes(*ui, canvas);
			ui->SetGroupVisible(canvas, "confirmation", false);
			ui->PopInputGroup(canvas);
		}
		else if (std::strcmp(action, "filter") == 0)
		{
			SBindingValue filter;
			if (ui->GetBinding(canvas, "inventory.filter", filter))
				ui->SetListFilter(canvas, "inventory", filter.text.c_str());
		}
		else if (std::strcmp(action, "selectItem") == 0 || std::strcmp(action, "pinItem") == 0)
		{
			SListAction change;
			string column;
			if (ui->PopListActionWithColumn(canvas, change, column))
			{
				string status;
				if (column == "pinned")
					status.Format("%s item %llu", change.value.toggle ? "Pinned" : "Unpinned", static_cast<unsigned long long>(change.key));
				else
				{
					const size_t count = ui->GetSelectedListKeys(canvas, "inventory", nullptr, 0);
					status.Format("%zu item%s selected", count, count == 1 ? "" : "s");
				}
				ui->SetText(canvas, "inventoryStatus", status.c_str());
			}
		}
		else if (std::strcmp(action, "damage") == 0)
		{
			sample.m_health = sample.m_health > 20 ? sample.m_health - 20 : 100;
			ui->SetBinding(canvas, "hud.health", SBindingValue::Number(static_cast<float>(sample.m_health)));
			ui->SetText(canvas, "healthText", string().Format("%d / 100", sample.m_health).c_str());
			ui->PlayNamedAnimation(canvas, "damage");
		}
	}

	std::array<CanvasId, 3> m_pages{};
	CanvasId m_activeCanvas = 0;
	int m_health = 100;
};
}
