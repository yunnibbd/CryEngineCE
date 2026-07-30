// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "Clipboard.h"

#include "EditorUtils.h"
#include "Image.h"

#include <QApplication>
#include <QClipboard>
#include <QImage>

#include <cstring>

XmlNodeRef CClipboard::m_node;
string CClipboard::m_title;

namespace
{
QClipboard* GetSystemClipboard()
{
	return QApplication::instance() ? QApplication::clipboard() : nullptr;
}
}

void CClipboard::Put(XmlNodeRef& node, const string& title)
{
	m_title = title;
	if (m_title.IsEmpty() && node)
	{
		m_title = node->getTag();
	}

	m_node = node;
	if (m_node)
	{
		PutString(m_node->getXML().c_str(), m_title);
	}
}

string CClipboard::GetTitle() const
{
	return m_title;
}

XmlNodeRef CClipboard::Get() const
{
	const string text = GetString();
	return text.IsEmpty() ? XmlNodeRef() : XmlHelpers::LoadXmlFromBuffer(text.c_str(), text.length());
}

void CClipboard::PutString(const string& text, const string& title)
{
	m_title = title;
	if (QClipboard* const pClipboard = GetSystemClipboard())
	{
		pClipboard->setText(QString::fromUtf8(text.c_str(), text.length()));
	}
}

string CClipboard::GetString() const
{
	QClipboard* const pClipboard = GetSystemClipboard();
	if (!pClipboard)
	{
		return string();
	}

	const QByteArray utf8 = pClipboard->text().toUtf8();
	return string(utf8.constData(), utf8.length());
}

bool CClipboard::IsEmpty() const
{
	return GetString().IsEmpty();
}

void CClipboard::PutImage(const CImageEx& img)
{
	QClipboard* const pClipboard = GetSystemClipboard();
	if (!pClipboard || !img.IsValid())
	{
		return;
	}

	// CImageEx stores its pixels in the same native ARGB32 byte layout used by Qt.
	const QImage image(reinterpret_cast<const uchar*>(img.GetData()), img.GetWidth(), img.GetHeight(),
	                   img.GetWidth() * static_cast<int>(sizeof(uint32)), QImage::Format_ARGB32);
	pClipboard->setImage(image.copy());
}

bool CClipboard::GetImage(CImageEx& img)
{
	QClipboard* const pClipboard = GetSystemClipboard();
	if (!pClipboard)
	{
		return false;
	}

	const QImage image = pClipboard->image().convertToFormat(QImage::Format_ARGB32);
	if (image.isNull())
	{
		return false;
	}

	img.Allocate(image.width(), image.height());
	for (int y = 0; y < image.height(); ++y)
	{
		std::memcpy(img.GetData() + y * image.width(), image.constScanLine(y),
		            image.width() * sizeof(uint32));
	}

	return true;
}
