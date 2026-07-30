// Copyright 2007-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "TerrainTextureExport.h"

#include "CryEditDoc.h"
#include "IEditorImpl.h"
#include "ResizeResolutionDialog.h"
#include "Terrain/TerrainManager.h"
#include "Terrain/TerrainTexGen.h"
#include "TerrainLighting.h"

#include <EditorFramework/PersonalizationManager.h>
#include <FileDialogs/SystemFileDialog.h>
#include <PathUtils.h>
#include <Viewport.h>

#include <QApplication>
#include <QDialogButtonBox>
#include <QEvent>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QVBoxLayout>

namespace
{
constexpr int terrainPreviewResolution = 256;
constexpr const char* fileProperty = "File";

QString ResolutionLabel(uint32 resolution)
{
	switch (resolution)
	{
	case 1024: return QStringLiteral("1k");
	case 2048: return QStringLiteral("2k");
	case 4096: return QStringLiteral("4k");
	default:   return QString::number(resolution);
	}
}
}

CTerrainTextureExport::CTerrainTextureExport(QWidget* pParent)
	: QDialog(pParent)
	, m_pTexGen(new CTerrainTexGen)
{
	setWindowTitle(tr("Terrain Texture Import / Export"));
	setModal(true);
	m_pTexGen->Init(terrainPreviewResolution, true);

	auto* pMainLayout = new QVBoxLayout(this);
	auto* pInfo = new QLabel(this);
	if (CRGBLayer* pLayer = GetIEditorImpl()->GetTerrainManager()->GetRGBLayer())
	{
		const int extent = pLayer->CalcMinRequiredTextureExtend();
		pInfo->setText(tr("RGB (%1 x %1)").arg(extent));
	}
	pMainLayout->addWidget(pInfo);

	m_pPreview = new QWidget(this);
	m_pPreview->setFixedSize(terrainPreviewResolution, terrainPreviewResolution);
	m_pPreview->setMouseTracking(true);
	m_pPreview->installEventFilter(this);
	pMainLayout->addWidget(m_pPreview, 0, Qt::AlignHCenter);

	auto* pFileLayout = new QFormLayout();
	m_pFile = new QLineEdit(this);
	m_pFile->setReadOnly(true);
	m_pFile->setText(GET_PERSONALIZATION_PROPERTY(CTerrainTextureExport, fileProperty).toString());
	pFileLayout->addRow(tr("Last file"), m_pFile);
	pMainLayout->addLayout(pFileLayout);

	auto* pActionLayout = new QHBoxLayout();
	auto* pImport = new QPushButton(tr("Import"), this);
	auto* pExport = new QPushButton(tr("Export"), this);
	auto* pChange = new QPushButton(tr("Change Resolution"), this);
	m_pImportButton = pImport;
	m_pExportButton = pExport;
	m_pChangeResolutionButton = pChange;
	pActionLayout->addWidget(pImport);
	pActionLayout->addWidget(pExport);
	pActionLayout->addWidget(pChange);
	pMainLayout->addLayout(pActionLayout);

	auto* pClose = new QDialogButtonBox(QDialogButtonBox::Close, this);
	pMainLayout->addWidget(pClose);
	connect(pImport, &QPushButton::clicked, this, &CTerrainTextureExport::ImportTexture);
	connect(pExport, &QPushButton::clicked, this, &CTerrainTextureExport::ExportTexture);
	connect(pChange, &QPushButton::clicked, this, &CTerrainTextureExport::ChangeResolution);
	connect(pClose, &QDialogButtonBox::rejected, this, &CTerrainTextureExport::reject);

	UpdateSelectionButtons();
	GeneratePreview();
}

CTerrainTextureExport::~CTerrainTextureExport() = default;

bool CTerrainTextureExport::eventFilter(QObject* pObject, QEvent* pEvent)
{
	if (pObject != m_pPreview)
		return QDialog::eventFilter(pObject, pEvent);

	CRGBLayer* pLayer = GetIEditorImpl()->GetTerrainManager()->GetRGBLayer();
	const int tileCountX = static_cast<int>(pLayer->GetTileCountX());
	const int tileCountY = static_cast<int>(pLayer->GetTileCountY());
	if (pEvent->type() == QEvent::Paint)
	{
		PaintPreview();
		return true;
	}
	if (tileCountX <= 0 || tileCountY <= 0)
		return QDialog::eventFilter(pObject, pEvent);

	auto tileAt = [tileCountX, tileCountY](const QPoint& point)
	{
		return QPoint(point.x() * tileCountX / terrainPreviewResolution,
		              point.y() * tileCountY / terrainPreviewResolution);
	};

	if (pEvent->type() == QEvent::MouseButtonPress)
	{
		auto* pMouseEvent = static_cast<QMouseEvent*>(pEvent);
		if (pMouseEvent->button() != Qt::LeftButton)
			return false;
		const QPoint tile = tileAt(pMouseEvent->pos());
		if (tile.x() >= 0 && tile.y() >= 0 && tile.x() < tileCountX && tile.y() < tileCountY)
		{
			if (m_selLeft == tile.x() && m_selTop == tile.y() && m_selRight == tile.x() && m_selBottom == tile.y())
			{
				m_selLeft = m_selTop = m_selRight = m_selBottom = -1;
			}
			else
			{
				m_selLeft = m_selRight = tile.x();
				m_selTop = m_selBottom = tile.y();
				m_selectMode = true;
				m_pPreview->grabMouse();
			}
			UpdateSelectionButtons();
			m_pPreview->update();
		}
		return true;
	}
	if (pEvent->type() == QEvent::MouseMove && m_selectMode)
	{
		auto* pMouseEvent = static_cast<QMouseEvent*>(pEvent);
		if (pMouseEvent->buttons() & Qt::LeftButton)
		{
			const QPoint tile = tileAt(pMouseEvent->pos());
			if (tile.x() >= m_selLeft && tile.y() >= m_selTop && tile.x() < tileCountX && tile.y() < tileCountY)
			{
				m_selRight = tile.x();
				m_selBottom = tile.y();
				m_pPreview->update();
			}
		}
		return true;
	}
	if (pEvent->type() == QEvent::MouseButtonRelease && m_selectMode)
	{
		m_pPreview->releaseMouse();
		m_selectMode = false;
		return true;
	}
	return QDialog::eventFilter(pObject, pEvent);
}

void CTerrainTextureExport::PreviewToTile(uint32& outX, uint32& outY, uint32 x, uint32 y) const
{
	const uint32 tileCountY = GetIEditorImpl()->GetTerrainManager()->GetRGBLayer()->GetTileCountY();
	outX = tileCountY - 1 - y;
	outY = x;
}

void CTerrainTextureExport::PaintPreview()
{
	QPainter painter(m_pPreview);
	painter.fillRect(m_pPreview->rect(), palette().brush(QPalette::Base));
	if (!m_previewImage.isNull())
		painter.drawImage(m_pPreview->rect(), m_previewImage);

	CRGBLayer* pLayer = GetIEditorImpl()->GetTerrainManager()->GetRGBLayer();
	const int tileCountX = static_cast<int>(pLayer->GetTileCountX());
	const int tileCountY = static_cast<int>(pLayer->GetTileCountY());
	if (tileCountX <= 0 || tileCountY <= 0)
		return;

	painter.setRenderHint(QPainter::TextAntialiasing);
	for (int x = 0; x < tileCountX; ++x)
	{
		for (int y = 0; y < tileCountY; ++y)
		{
			QRect rect(x * terrainPreviewResolution / tileCountX,
			           y * terrainPreviewResolution / tileCountY,
			           (x + 1) * terrainPreviewResolution / tileCountX - x * terrainPreviewResolution / tileCountX,
			           (y + 1) * terrainPreviewResolution / tileCountY - y * terrainPreviewResolution / tileCountY);
			uint32 tileX = 0;
			uint32 tileY = 0;
			PreviewToTile(tileX, tileY, x, y);
			const uint32 resolution = pLayer->GetTileResolution(tileX, tileY);
			if (HasSelection() && x >= m_selLeft && x <= m_selRight && y >= m_selTop && y <= m_selBottom)
				painter.fillRect(rect.adjusted(4, 4, -4, -4), QColor(128, 128, 128, 180));
			painter.setPen(QColor(qMin(static_cast<int>(resolution / 8), 255), 0, 0));
			painter.drawText(rect, Qt::AlignCenter, ResolutionLabel(resolution));
		}
	}

	painter.setPen(QColor(0, 255, 0));
	for (int x = 0; x <= tileCountX; ++x)
	{
		const int px = x * terrainPreviewResolution / tileCountX;
		painter.drawLine(px, 0, px, terrainPreviewResolution);
	}
	for (int y = 0; y <= tileCountY; ++y)
	{
		const int py = y * terrainPreviewResolution / tileCountY;
		painter.drawLine(0, py, terrainPreviewResolution, py);
	}

	if (HasSelection())
	{
		const QRect selected(m_selLeft * terrainPreviewResolution / tileCountX + 1,
		                     m_selTop * terrainPreviewResolution / tileCountY + 1,
		                     (m_selRight + 1) * terrainPreviewResolution / tileCountX - m_selLeft * terrainPreviewResolution / tileCountX - 2,
		                     (m_selBottom + 1) * terrainPreviewResolution / tileCountY - m_selTop * terrainPreviewResolution / tileCountY - 2);
		painter.setPen(QPen(QColor(255, 64, 64), 2));
		painter.drawRect(selected);
	}
}

void CTerrainTextureExport::GeneratePreview()
{
	QApplication::setOverrideCursor(Qt::WaitCursor);
	LightingSettings* pLighting = GetIEditorImpl()->GetDocument()->GetLighting();
	const int skyQuality = pLighting->iHemiSamplQuality;
	pLighting->iHemiSamplQuality = 0;

	CImageEx source;
	CImageEx rotated;
	source.Allocate(terrainPreviewResolution, terrainPreviewResolution);
	rotated.Allocate(terrainPreviewResolution, terrainPreviewResolution);
	m_pTexGen->InvalidateLighting();
	m_pTexGen->GenerateSurfaceTexture(ETTG_LIGHTING | ETTG_QUIET | ETTG_ABGR | ETTG_BAKELIGHTING | ETTG_NOTEXTURE | ETTG_SHOW_WATER, source);
	rotated.RotateOrt(source, 1);
	m_previewImage = QImage(reinterpret_cast<const uchar*>(rotated.GetData()), rotated.GetWidth(), rotated.GetHeight(), QImage::Format_ARGB32).copy();
	pLighting->iHemiSamplQuality = skyQuality;
	QApplication::restoreOverrideCursor();
	m_pPreview->update();
}

string CTerrainTextureExport::BrowseTerrainTexture(bool isSave)
{
	QString filePath = GET_PERSONALIZATION_PROPERTY(CTerrainTextureExport, fileProperty).toString();
	if (filePath.isEmpty())
		filePath = QString::fromLocal8Bit(PathUtil::GamePathToCryPakPath("", true).c_str()) + QStringLiteral("terraintex.bmp");

	CSystemFileDialog::RunParams params;
	params.extensionFilters << CExtensionFilter("Bitmap Image File (*.bmp)", "bmp");
	params.initialFile = filePath;
	const QString selected = isSave ? CSystemFileDialog::RunExportFile(params, this)
	                                : CSystemFileDialog::RunImportFile(params, this);
	return selected.toLocal8Bit().constData();
}

void CTerrainTextureExport::ImportExport(bool isImport, bool isClipboard)
{
	string filePath;
	if (!isClipboard)
	{
		filePath = BrowseTerrainTexture(!isImport);
		if (filePath.empty())
			return;
		SET_PERSONALIZATION_PROPERTY(CTerrainTextureExport, fileProperty, filePath.c_str());
		m_pFile->setText(QString::fromLocal8Bit(filePath.c_str()));
	}

	CHeightmap* pHeightmap = GetIEditorImpl()->GetHeightmap();
	CRGBLayer* pLayer = GetIEditorImpl()->GetTerrainManager()->GetRGBLayer();
	const uint32 tileCountX = pLayer->GetTileCountX();
	const uint32 tileCountY = pLayer->GetTileCountY();
	uint32 left = 0, top = 0, right = 0, bottom = 0;
	PreviewToTile(right, top, m_selLeft, m_selTop);
	PreviewToTile(left, bottom, m_selRight, m_selBottom);
	uint32 square = 0;
	pLayer->ImportExportBlock(isClipboard ? 0 : filePath, left, top, right + 1, bottom + 1, &square, isImport);

	if (isImport)
	{
		if (square > 2048 * 2048)
			QMessageBox::warning(this, tr("Terrain Texture"), tr("Save the level and generate the terrain texture to see the result."));
		else
		{
			RECT rect = {
				static_cast<LONG>(left * pHeightmap->GetWidth() / tileCountX),
				static_cast<LONG>(top * pHeightmap->GetHeight() / tileCountY),
				static_cast<LONG>((right + 1) * pHeightmap->GetWidth() / tileCountX),
				static_cast<LONG>((bottom + 1) * pHeightmap->GetHeight() / tileCountY)
			};
			pHeightmap->UpdateLayerTexture(rect);
		}
	}
}

void CTerrainTextureExport::ExportTexture()
{
	if (HasSelection() && GetIEditorImpl()->GetHeightmap()->IsAllocated())
		ImportExport(false);
}

void CTerrainTextureExport::ImportTexture()
{
	if (HasSelection() && GetIEditorImpl()->GetHeightmap()->IsAllocated())
	{
		ImportExport(true);
		GetIEditorImpl()->SetModifiedFlag();
		GeneratePreview();
	}
}

void CTerrainTextureExport::ChangeResolution()
{
	if (!HasSelection())
	{
		QMessageBox::critical(this, tr("Error"), tr("Select a terrain sector first."));
		return;
	}

	uint32 tileX = 0;
	uint32 tileY = 0;
	PreviewToTile(tileX, tileY, m_selLeft, m_selTop);
	CHeightmap* pHeightmap = GetIEditorImpl()->GetHeightmap();
	CResizeResolutionDialog dialog(this);
	dialog.SetSize(pHeightmap->GetRGBLayer()->GetTileResolution(tileX, tileY));
	if (dialog.exec() != QDialog::Accepted)
		return;
	const uint32 newSize = dialog.GetSize();

	for (uint32 y = m_selTop; y <= static_cast<uint32>(m_selBottom); ++y)
	{
		for (uint32 x = m_selLeft; x <= static_cast<uint32>(m_selRight); ++x)
		{
			PreviewToTile(tileX, tileY, x, y);
			CRGBLayer* pLayer = pHeightmap->GetRGBLayer();
			if (pLayer->GetTileResolution(tileX, tileY) == newSize || newSize < 64 || newSize > 2048)
				continue;
			pLayer->ChangeTileResolution(tileX, tileY, newSize);
			GetIEditorImpl()->GetDocument()->SetModifiedFlag(TRUE);

			I3DEngine* pEngine = GetIEditorImpl()->Get3DEngine();
			const int terrainSize = pEngine->GetTerrainSize();
			const int textureSectorSize = pEngine->GetTerrainTextureNodeSizeMeters();
			const uint32 countX = pLayer->GetTileCountX();
			const uint32 countY = pLayer->GetTileCountY();
			if (!textureSectorSize || !terrainSize || !countX || !countY)
				continue;
			const int sectorsX = terrainSize / countX / textureSectorSize;
			const int sectorsY = terrainSize / countY / textureSectorSize;
			for (int sectorY = 0; sectorY < sectorsY; ++sectorY)
			{
				for (int sectorX = 0; sectorX < sectorsX; ++sectorX)
					pHeightmap->UpdateSectorTexture(SEditorPoint(sectorX + tileX * sectorsY, sectorY + tileY * sectorsX), 0, 0, 1, 1);
			}
		}
	}
	m_pPreview->update();
	GetIEditorImpl()->GetActiveView()->Update();
}

void CTerrainTextureExport::UpdateSelectionButtons()
{
	const bool enabled = HasSelection();
	m_pImportButton->setEnabled(enabled);
	m_pExportButton->setEnabled(enabled);
	m_pChangeResolutionButton->setEnabled(enabled);
}
