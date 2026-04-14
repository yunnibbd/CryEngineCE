#pragma once

#include "Runtime/Assets/IUIPagePresenter.h"
#include "Runtime/Assets/QuestPanelContract.h"
#include "Widgets/STextBlock.h"

#include <string>

namespace CryUI
{

class CQuestPanelPresenter : public IUIPagePresenter
{
public:
	virtual void Bind(FUIBuiltPage& page) override
	{
		m_page = &page;

		auto it = page.widgetsById.find("QuestBodyText");
		if (it != page.widgetsById.end() && it->second)
		{
			m_questBodyText = std::static_pointer_cast<STextBlock>(it->second);
		}

		RefreshView();
	}

	virtual bool SetStringValue(const std::string& key, const std::string& value) override
	{
		if (key != kQuestPanelField_QuestText)
		{
			return false;
		}

		m_currentQuestText = value;
		RefreshView();
		return true;
	}

	void SetQuestText(const std::string& text)
	{
		m_currentQuestText = text;
		RefreshView();
	}

	const std::string& GetQuestText() const
	{
		return m_currentQuestText;
	}

private:
	void RefreshView()
	{
		if (m_questBodyText)
		{
			m_questBodyText->SetText(m_currentQuestText);
		}
	}

private:
	FUIBuiltPage* m_page = nullptr;
	TSharedPtr<STextBlock> m_questBodyText;
	std::string m_currentQuestText = "Reach the old ruins\nand investigate the entrance.";
};

}