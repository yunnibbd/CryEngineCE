#pragma once

#include "../../Format/OwnedBuffer.h"
#include "../../Format/PackageData.h"
#include "../../Format/Result.h"

#include <cstdint>
#include <string>
#include <vector>

#include "../../Interface/FairyGuiHandles.h"

namespace Cry::FairyGUI
{
class CGComponent;

class CController
{
public:
	explicit CController(CGComponent& parent);

	Format::TResult<void> Setup(const Format::FBufferView& data,
		const Format::FPackageData& packageData);
	const std::string& Name() const { return m_name; }
	int32_t SelectedIndex() const { return m_selectedIndex; }
	int32_t PreviousIndex() const { return m_previousIndex; }
	const std::string& SelectedPageId() const;
	const std::string& SelectedPageName() const;
	const std::string& PreviousPageId() const;
	int32_t PageIndexById(const char* pageId) const;
	int32_t PageIndexByName(const char* pageName) const;
	bool SetSelectedIndex(int32_t index, bool dispatchEvent = true);
	bool SetSelectedPage(const char* page, bool dispatchEvent = true);
	bool SetSelectedPageId(const char* pageId, bool dispatchEvent = true);
	bool IsChanging() const { return m_changing; }
	size_t PageCount() const { return m_pageIds.size(); }

private:
	struct FAction
	{
		uint8_t type = 0;
		std::vector<std::string> fromPages;
		std::vector<std::string> toPages;
		std::string transitionName;
		int32_t playTimes = 1;
		float delay = 0.0f;
		bool stopOnExit = false;
		std::string objectId;
		std::string controllerName;
		std::string targetPage;
		SFairyGuiTransitionHandle activeTransition;
	};
	void RunActions(const std::string& previousPage, const std::string& currentPage);
	void EnterAction(FAction& action);
	void LeaveAction(FAction& action);
	CGComponent& m_parent;
	std::string m_name;
	std::vector<std::string> m_pageIds;
	std::vector<std::string> m_pageNames;
	std::vector<FAction> m_actions;
	int32_t m_selectedIndex = -1;
	int32_t m_previousIndex = -1;
	bool m_autoRadioGroupDepth = false;
	bool m_changing = false;
};
}
