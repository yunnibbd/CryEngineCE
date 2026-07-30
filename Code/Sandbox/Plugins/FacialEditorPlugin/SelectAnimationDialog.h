// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <CryString/CryString.h>
#include <QDialog>

struct ICharacterInstance;
class QTreeWidget;

class CSelectAnimationDialog : public QDialog
{
public:
	explicit CSelectAnimationDialog(QWidget* pParent = nullptr);

	void   SetCharacterInstance(ICharacterInstance* pCharacterInstance);
	void   PreSelectItem(const string& name);
	int    DoModal();
	string GetSelectedItem() const;

private:
	void Populate();
	void UpdateSelection();

	ICharacterInstance* m_pCharacterInstance = nullptr;
	QTreeWidget*         m_pTree = nullptr;
	string               m_preselectedItem;
	string               m_selectedItem;
};
