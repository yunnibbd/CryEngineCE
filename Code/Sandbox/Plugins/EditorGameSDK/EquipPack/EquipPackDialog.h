// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "Controls/EditorDialog.h"

#include "EquipPack.h"

class CEquipPackWidget;

//! Qt dialog used both by the deprecated property editor and the dockable
//! Equipment Pack tool.
class CEquipPackDialog final : public CEditorDialog
{
public:
	explicit CEquipPackDialog(QWidget* pParent = nullptr);
	CEquipPackDialog(const string& currentEquipPack, QWidget* pParent = nullptr);
	~CEquipPackDialog() override;

	void          SetCurrEquipPack(const string& value);
	const string& GetCurrEquipPack() const;

protected:
	void accept() override;
	void reject() override;

private:
	CEquipPackWidget* m_pContent;
};
