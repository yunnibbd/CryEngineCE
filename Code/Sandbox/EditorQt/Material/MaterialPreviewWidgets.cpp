// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "MaterialPreviewWidgets.h"

#include "IEditorImpl.h"
#include "Material.h"
#include "MaterialManager.h"
#include "QT/Widgets/QPreviewWidget.h"

#include <PathUtils.h>
#include <UsedResources.h>
#include <Util/ImageUtil.h>

#include <Cry3DEngine/I3DEngine.h>
#include <CryCore/Platform/platform.h>
#include <CrySystem/ILog.h>

#include <QHBoxLayout>
#include <QPainter>
#include <QResizeEvent>
#include <QScrollArea>
#include <QShowEvent>
#include <QStyleOption>
#include <QVBoxLayout>

QTexturePreview::QTexturePreview(const QString& path, QWidget* pParent)
	: QLabel(pParent)
{
	CImageEx previewImage;
	LoadTexture(path, previewImage);
	previewImage.SwapRedAndBlue();

	const QImage image(reinterpret_cast<const uchar*>(previewImage.GetData()), previewImage.GetWidth(), previewImage.GetHeight(), QImage::Format_ARGB32);
	m_originalPixmap = QPixmap::fromImage(image);
	m_maxSize = QSize(previewImage.GetWidth(), previewImage.GetHeight());

	setPixmap(m_originalPixmap);
	setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Maximum);
	setAlignment(Qt::AlignCenter);
}

QTexturePreview::QTexturePreview(const QString& path, QSize size, QWidget* pParent)
	: QLabel(pParent)
{
	CImageEx previewImage;
	LoadTexture(path, previewImage);
	previewImage.SwapRedAndBlue();

	CImageEx scaledPreview;
	scaledPreview.Allocate(size.width(), size.height());
	CImageUtil::ScaleToFit(previewImage, scaledPreview);

	const QImage image(reinterpret_cast<const uchar*>(scaledPreview.GetData()), size.width(), size.height(), QImage::Format_ARGB32);
	m_originalPixmap = QPixmap::fromImage(image);
	m_maxSize = size;

	setPixmap(m_originalPixmap);
	setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
	setAlignment(Qt::AlignCenter);
}

void QTexturePreview::resizeEvent(QResizeEvent* pEvent)
{
	const QSize newSize = pEvent->size().boundedTo(m_maxSize);
	setPixmap(m_originalPixmap.scaled(newSize, Qt::KeepAspectRatio, Qt::FastTransformation));
}

QSize QTexturePreview::sizeHint() const
{
	return m_maxSize;
}

void QTexturePreview::LoadTexture(const QString& fileName, CImageEx& image)
{
	string relativePath = PathUtil::AbsolutePathToCryPakPath(fileName.toStdString().c_str());
	if (relativePath.empty())
		relativePath = fileName.toStdString().c_str();

	CImageEx texture;
	bool qualityLoss = false;
	bool loadFailed = !CImageUtil::LoadImage(relativePath, texture, &qualityLoss);
	if (loadFailed && strcmp(PathUtil::GetExt(relativePath), "tif") == 0)
	{
		loadFailed = !CImageUtil::LoadImage(PathUtil::ReplaceExtension(relativePath, "dds"), texture, &qualityLoss);
	}

	if (loadFailed)
	{
		CryLog("Error loading texture preview (%s)", relativePath.c_str());
		static const char* szReplaceMe = "%ENGINE%/EngineAssets/TextureMsg/ReplaceMe.tif";
		if (!CImageUtil::LoadImage(szReplaceMe, texture, &qualityLoss))
		{
			texture.Allocate(4, 4);
			texture.Fill(0xff);
		}
	}

	image.Allocate(texture.GetWidth(), texture.GetHeight());
	for (int y = 0; y < texture.GetHeight(); ++y)
	{
		for (int x = 0; x < texture.GetWidth(); ++x)
		{
			uint32 value = texture.ValueAt(x, y);
			ColorB& color = reinterpret_cast<ColorB&>(value);
			color = ColorF(color.r / 255.0f, color.g / 255.0f, color.b / 255.0f);
			image.ValueAt(x, y) = value;
		}
	}
}

QMaterialPreview::QMaterialPreview(const QString& file, QWidget* pParent)
	: QWidget(pParent)
{
	m_pPreviewWidget = new QPreviewWidget(QString(), this);
	m_pPreviewWidget->SetGrid(false);
	m_pPreviewWidget->SetAxis(false);
	m_pPreviewWidget->EnableMaterialPrecaching(true);
	m_pPreviewWidget->LoadFile("%EDITOR%/Objects/mtlsphere.cgf");
	m_pPreviewWidget->SetCameraLookAt(1.6f, Vec3(0.1f, -1.0f, -0.1f));
	m_pPreviewWidget->EnableUpdate(true);

	m_pPreviewImagesLayout = new QHBoxLayout();
	m_pPreviewImagesLayout->setSpacing(2);
	m_pPreviewImagesLayout->setContentsMargins(0, 0, 0, 0);

	QWidget* pPreviewImagesContainer = new QWidget(this);
	pPreviewImagesContainer->setLayout(m_pPreviewImagesLayout);
	QScrollArea* pScrollContainer = new QScrollArea(this);
	pScrollContainer->setWidget(pPreviewImagesContainer);
	pScrollContainer->setWidgetResizable(true);
	pScrollContainer->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
	pScrollContainer->setMinimumHeight(160);

	m_pPreviewWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	QVBoxLayout* pMainLayout = new QVBoxLayout(this);
	pMainLayout->addWidget(m_pPreviewWidget);
	pMainLayout->addWidget(pScrollContainer);
	pMainLayout->setAlignment(Qt::AlignTop);

	if (!file.isEmpty())
		PreviewItem(file);

	connect(this, &QMaterialPreview::widgetShown, this, &QMaterialPreview::validateSize, Qt::QueuedConnection);
	validateSize();
}

void QMaterialPreview::PreviewItem(const QString& path)
{
	while (QLayoutItem* pItem = m_pPreviewImagesLayout->takeAt(0))
	{
		if (pItem->widget())
			pItem->widget()->deleteLater();
		delete pItem;
	}

	CMaterialManager* pManager = GetIEditorImpl()->GetMaterialManager();
	CMaterial* pMaterial = pManager ? pManager->LoadMaterial(path.toStdString().c_str()) : nullptr;
	IStatObj* pObject = m_pPreviewWidget->GetStatObject();
	if (!pMaterial || !pObject)
		return;

	pObject->SetMaterial(pMaterial->GetMatInfo());
	CUsedResources resources;
	pMaterial->GatherUsedResources(resources);
	for (const string& fileName : resources.files)
	{
		QTexturePreview* pPreview = new QTexturePreview(fileName.c_str(), QSize(128, 128), this);
		m_pPreviewImagesLayout->addWidget(pPreview);
		m_pPreviewImagesLayout->setAlignment(pPreview, Qt::AlignLeft);
	}

	for (int i = 0; i < pMaterial->GetSubMaterialCount(); ++i)
	{
		CMaterial* pSubMaterial = pMaterial->GetSubMaterial(i);
		if (!pSubMaterial)
			continue;

		QPreviewWidget* pSubMaterialPreview = new QPreviewWidget(QString(), this);
		pSubMaterialPreview->SetGrid(false);
		pSubMaterialPreview->SetAxis(false);
		pSubMaterialPreview->SetObject(pObject->Clone(true, false, true));
		pSubMaterialPreview->GetStatObject()->SetMaterial(pSubMaterial->GetMatInfo());
		pSubMaterialPreview->setMinimumWidth(120);
		pSubMaterialPreview->SetCameraLookAt(1.6f, Vec3(0.1f, -1.0f, -0.1f));
		pSubMaterialPreview->EnableUpdate(true);
		m_pPreviewImagesLayout->addWidget(pSubMaterialPreview);
	}

	m_pPreviewImagesLayout->addStretch();
	m_pPreviewWidget->update();
}

void QMaterialPreview::paintEvent(QPaintEvent* pEvent)
{
	Q_UNUSED(pEvent);
	QStyleOption option;
	option.init(this);
	QPainter painter(this);
	style()->drawPrimitive(QStyle::PE_Widget, &option, &painter, this);
}

void QMaterialPreview::showEvent(QShowEvent* pEvent)
{
	QWidget::showEvent(pEvent);
	widgetShown();
}

void QMaterialPreview::validateSize()
{
	layout()->invalidate();
	layout()->setGeometry(layout()->geometry());
}
