// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <Dialogs/GenericSelectItemDialog.h>

#include <map>

class CSelectMissionObjectiveDialog : public CGenericSelectItemDialog
{
public:
	explicit CSelectMissionObjectiveDialog(QWidget* pParent = nullptr);

protected:
	bool OnInitDialog() override;
	void GetItems(std::vector<SItem>& outItems) override;
	void ItemSelected() override;

private:
	void GetItemsInternal(std::vector<SItem>& outItems, const char* path, bool isOptional);

	struct SObjective
	{
		string shortText;
		string longText;
	};

	using TObjMap = std::map<string, SObjective, stl::less_stricmp<string>>;
	TObjMap m_objMap;
};
