// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <CryString/CryString.h>

#include <QByteArray>
#include <QIODevice>
#include <QString>

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

// Minimal binary archive for legacy editor_xml containers. Its string-length
// encoding intentionally matches the historical MFC CArchive/CString format so
// existing levels remain readable without linking EditorCommon to MFC.
class CEditorBinaryArchive
{
public:
	enum class Mode
	{
		Load,
		Store
	};

	CEditorBinaryArchive(QIODevice& device, Mode mode)
		: m_device(device)
		, m_mode(mode)
	{
	}

	bool IsLoading() const { return m_mode == Mode::Load; }
	bool IsStoring() const { return m_mode == Mode::Store; }

	void Read(void* pData, size_t size)
	{
		if (size != 0 && m_device.read(static_cast<char*>(pData), static_cast<qint64>(size)) != static_cast<qint64>(size))
			throw std::runtime_error("Unexpected end of editor binary archive");
	}

	void Write(const void* pData, size_t size)
	{
		if (size != 0 && m_device.write(static_cast<const char*>(pData), static_cast<qint64>(size)) != static_cast<qint64>(size))
			throw std::runtime_error("Failed to write editor binary archive");
	}

	CEditorBinaryArchive& operator<<(uint8_t value)  { return WriteValue(value); }
	CEditorBinaryArchive& operator<<(uint16_t value) { return WriteValue(value); }
	CEditorBinaryArchive& operator<<(uint32_t value) { return WriteValue(value); }
	CEditorBinaryArchive& operator<<(uint64_t value) { return WriteValue(value); }
	CEditorBinaryArchive& operator<<(int value)      { return WriteValue(value); }

	CEditorBinaryArchive& operator>>(uint8_t& value)  { return ReadValue(value); }
	CEditorBinaryArchive& operator>>(uint16_t& value) { return ReadValue(value); }
	CEditorBinaryArchive& operator>>(uint32_t& value) { return ReadValue(value); }
	CEditorBinaryArchive& operator>>(uint64_t& value) { return ReadValue(value); }
	CEditorBinaryArchive& operator>>(int& value)      { return ReadValue(value); }

	CEditorBinaryArchive& operator<<(const string& value)
	{
		WriteStringLength(value.length(), false);
		Write(value.data(), value.length());
		return *this;
	}

	CEditorBinaryArchive& operator>>(string& value)
	{
		bool unicode = false;
		const uint64_t length = ReadStringLength(unicode);
		if (length > static_cast<uint64_t>(std::numeric_limits<int>::max()))
			throw std::runtime_error("Editor binary archive string is too large");

		if (!unicode)
		{
			std::vector<char> bytes(static_cast<size_t>(length));
			Read(bytes.data(), bytes.size());
			value.assign(bytes.data(), bytes.size());
			return *this;
		}

		std::vector<uint16_t> utf16(static_cast<size_t>(length));
		Read(utf16.data(), utf16.size() * sizeof(uint16_t));
		const QByteArray utf8 = QString::fromUtf16(reinterpret_cast<const ushort*>(utf16.data()), static_cast<int>(utf16.size())).toUtf8();
		value.assign(utf8.constData(), utf8.size());
		return *this;
	}

private:
	template<typename T>
	CEditorBinaryArchive& WriteValue(T value)
	{
		Write(&value, sizeof(value));
		return *this;
	}

	template<typename T>
	CEditorBinaryArchive& ReadValue(T& value)
	{
		Read(&value, sizeof(value));
		return *this;
	}

	void WriteStringLength(uint64_t length, bool unicode)
	{
		if (unicode)
		{
			*this << uint8_t(0xff) << uint16_t(0xfffe);
		}

		if (length < 0xff)
			*this << static_cast<uint8_t>(length);
		else if (length < 0xfffe)
			*this << uint8_t(0xff) << static_cast<uint16_t>(length);
		else if (length < 0xffffffffULL)
			*this << uint8_t(0xff) << uint16_t(0xffff) << static_cast<uint32_t>(length);
		else
			*this << uint8_t(0xff) << uint16_t(0xffff) << uint32_t(0xffffffff) << length;
	}

	uint64_t ReadStringLength(bool& unicode)
	{
		unicode = false;
		uint8_t length8 = 0;
		*this >> length8;
		if (length8 < 0xff)
			return length8;

		uint16_t length16 = 0;
		*this >> length16;
		if (length16 == 0xfffe)
		{
			unicode = true;
			*this >> length8;
			if (length8 < 0xff)
				return length8;
			*this >> length16;
		}
		if (length16 < 0xffff)
			return length16;

		uint32_t length32 = 0;
		*this >> length32;
		if (length32 < 0xffffffff)
			return length32;

		uint64_t length64 = 0;
		*this >> length64;
		return length64;
	}

	QIODevice& m_device;
	Mode       m_mode;
};
