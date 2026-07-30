// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "EditorCommonAPI.h"
#include "Controls/EditorDialog.h"
#include "Util/Variable.h"

class QLabel;
class QListWidget;
class QPushButton;
class QTreeWidget;

class EDITOR_COMMON_API CGenericSelectItemDialog : public CEditorDialog
{
public:
	typedef enum { eMODE_LIST, eMODE_TREE }   TDialogMode;
	typedef IVariable::IGetCustomItems::SItem SItem;
	static constexpr int NewItemResult = 531;

	explicit CGenericSelectItemDialog(QWidget* pParent = nullptr);
	~CGenericSelectItemDialog() override = default;

	void SetTitle(const string& title) { m_title = title; }
	void ShowDescription(bool bShow) { m_bShowDesc = bShow; }
	virtual string GetSelectedItem();
	virtual void PreSelectItem(const string& name) { m_preselect = name; }
	void SetMode(TDialogMode mode) { m_mode = mode; }
	void AllowNew(bool bAllow) { m_bAllowNew = bAllow; }
	void SetTreeSeparator(const string& separator) { m_treeSeparator = separator; }

	void SetItems(const std::vector<string>& items)
	{
		m_bSet = true;
		m_items.clear();
		m_items.reserve(items.size());
		for (const string& value : items)
		{
			SItem item;
			item.name = item.desc = value;
			m_items.push_back(item);
		}
	}

	void SetItems(const std::vector<SItem>& items)
	{
		m_bSet = true;
		m_items = items;
	}

	int DoModal();

protected:
	virtual void GetItems(std::vector<SItem>& outItems);
	virtual void ItemSelected();
	virtual bool OnInitDialog();
	void ReloadItems();
	void ReloadTree();
	void SetDescriptionText(const string& text);

	string             m_title;
	string             m_preselect;
	string             m_selectedItem;
	string             m_selectedDesc;
	string             m_treeSeparator;
	std::vector<SItem> m_items;
	TDialogMode        m_mode;
	bool               m_bSet;
	bool               m_bAllowNew;
	bool               m_bShowDesc;

private:
	void OnTreeSelectionChanged();
	void OnListSelectionChanged();

	QTreeWidget* m_pTree;
	QListWidget* m_pList;
	QLabel*      m_pDescription;
	QPushButton* m_pNewButton;
};
