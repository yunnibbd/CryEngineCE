// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <QLabel>
#include <QPixmap>
#include <QWidget>

class CImageEx;
class QHBoxLayout;
class QPreviewWidget;

class QTexturePreview final : public QLabel
{
public:
	QTexturePreview(const QString& path, QWidget* pParent = nullptr);
	QTexturePreview(const QString& path, QSize size, QWidget* pParent = nullptr);

	void resizeEvent(QResizeEvent* pEvent) override;
	QSize sizeHint() const override;

private:
	static void LoadTexture(const QString& fileName, CImageEx& image);

	QSize   m_maxSize;
	QPixmap m_originalPixmap;
};

class QMaterialPreview final : public QWidget
{
	Q_OBJECT

public:
	QMaterialPreview(const QString& file = QString(), QWidget* pParent = nullptr);
	~QMaterialPreview() override = default;

	void PreviewItem(const QString& path);

signals:
	void widgetShown();

protected:
	void paintEvent(QPaintEvent* pEvent) override;
	void showEvent(QShowEvent* pEvent) override;

private:
	void validateSize();

	QPreviewWidget* m_pPreviewWidget = nullptr;
	QHBoxLayout*    m_pPreviewImagesLayout = nullptr;
};
