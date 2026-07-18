// Copyright 2012-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <CryFlowGraph/IFlowSystem.h>

#include <QDialog>

class QComboBox;
class QLineEdit;
class QListWidget;

struct STokenData
{
	bool operator==(const STokenData& other) const { return name == other.name && type == other.type; }

	string         name;
	EFlowDataTypes type = eFDT_Void;
};

using TTokens = std::vector<STokenData>;

//! Popup dialog allowing adding/removing/editing graph tokens.
class CFlowGraphTokensDlg final : public QDialog
{
public:
	explicit CFlowGraphTokensDlg(QWidget* pParent = nullptr);

	const TTokens& GetTokenData() const                  { return m_tokens; }
	void           SetTokenData(const TTokens& tokens)   { m_tokens = tokens; RefreshControl(); }

private:
	void AddToken();
	void DeleteTokens();
	void EditToken();
	void RefreshControl();

	QListWidget* m_pTokenList = nullptr;
	TTokens      m_tokens;
};

//! Popup dialog creating a new graph token or editing an existing one.
class CFlowGraphNewTokenDlg final : public QDialog
{
public:
	CFlowGraphNewTokenDlg(STokenData* pTokenData, const TTokens& tokenList, QWidget* pParent = nullptr);

protected:
	void accept() override;

private:
	bool DoesTokenExist(const QString& tokenName) const;

	STokenData* m_pTokenData = nullptr;
	TTokens     m_tokens;
	QLineEdit*  m_pName = nullptr;
	QComboBox*  m_pType = nullptr;
};
