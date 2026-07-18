// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <CryFlowGraph/IFlowGraphModuleManager.h>

#include <QDialog>

class QComboBox;
class QLineEdit;
class QLayout;
class QListWidget;

using TPorts = std::vector<IFlowGraphModule::SModulePortConfig>;

//! Popup dialog allowing adding/removing/editing module inputs and outputs.
class CFlowGraphEditModuleDlg final : public QDialog
{
public:
	explicit CFlowGraphEditModuleDlg(IFlowGraphModule* pModule, QWidget* pParent = nullptr);

	static QString        GetDataTypeName(EFlowDataTypes type);
	static EFlowDataTypes GetDataType(const QString& itemType);
	static void           FillDataTypes(QComboBox& comboBox);

protected:
	void accept() override;

private:
	void CreatePortList(const QString& title, TPorts& ports, QListWidget*& pList, QLayout& parentLayout);
	void AddPort(TPorts& ports, QListWidget& list, bool input);
	void DeletePorts(TPorts& ports, QListWidget& list);
	void EditPort(TPorts& ports, QListWidget& list);
	void ApplyListOrder(QListWidget& list, TPorts& ports);
	void RefreshControl();
	void RefreshList(QListWidget& list, const TPorts& ports);

	IFlowGraphModule* m_pModule = nullptr;
	QListWidget*      m_pInputList = nullptr;
	QListWidget*      m_pOutputList = nullptr;
	TPorts            m_inputs;
	TPorts            m_outputs;
};

//! Popup dialog creating a new module input/output or editing an existing one.
class CFlowGraphNewModuleInputDlg final : public QDialog
{
public:
	CFlowGraphNewModuleInputDlg(IFlowGraphModule::SModulePortConfig* pPort, TPorts* pOtherPorts, QWidget* pParent = nullptr);

protected:
	void accept() override;

private:
	IFlowGraphModule::SModulePortConfig* m_pPort = nullptr;
	TPorts*                              m_pOtherPorts = nullptr;
	QLineEdit*                           m_pName = nullptr;
	QComboBox*                           m_pType = nullptr;
};
