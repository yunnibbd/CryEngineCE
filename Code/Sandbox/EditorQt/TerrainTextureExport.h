// Copyright 2007-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <CryCore/Platform/platform.h>
#include <CryString/CryString.h>

#include <QDialog>
#include <QImage>

#include <memory>

class CTerrainTexGen;
class QEvent;
class QLineEdit;
class QWidget;

class CTerrainTextureExport final : public QDialog
{
public:
	explicit CTerrainTextureExport(QWidget* pParent = nullptr);
	~CTerrainTextureExport() override;

protected:
	bool eventFilter(QObject* pObject, QEvent* pEvent) override;

private:
	void GeneratePreview();
	void PaintPreview();
	void PreviewToTile(uint32& outX, uint32& outY, uint32 x, uint32 y) const;
	void ImportExport(bool isImport, bool isClipboard = false);
	void ExportTexture();
	void ImportTexture();
	void ChangeResolution();
	string BrowseTerrainTexture(bool isSave);
	bool HasSelection() const { return m_selLeft >= 0 && m_selTop >= 0; }
	void UpdateSelectionButtons();

	std::unique_ptr<CTerrainTexGen> m_pTexGen;
	QWidget*                        m_pPreview = nullptr;
	QLineEdit*                      m_pFile = nullptr;
	QWidget*                        m_pImportButton = nullptr;
	QWidget*                        m_pExportButton = nullptr;
	QWidget*                        m_pChangeResolutionButton = nullptr;
	QImage                          m_previewImage;
	int                             m_selLeft = -1;
	int                             m_selTop = -1;
	int                             m_selRight = -1;
	int                             m_selBottom = -1;
	bool                            m_selectMode = false;
};
