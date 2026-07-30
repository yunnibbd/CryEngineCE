// Copyright 2006-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <algorithm>
#include <cstring>
#include <vector>

//! In-memory byte stream used by editor exporters. This replaces the old
//! CMemFile-derived implementation while preserving the small API surface used
//! by existing callers.
class CCryMemFile
{
public:
	explicit CCryMemFile(UINT growBytes = 1024)
	{
		m_buffer.reserve(growBytes);
	}

	CCryMemFile(BYTE* pBuffer, UINT bufferSize, UINT growBytes = 0)
		: m_buffer(pBuffer, pBuffer + bufferSize)
	{
		if (growBytes > bufferSize)
			m_buffer.reserve(growBytes);
	}

	void Write(const void* pData, size_t size)
	{
		if (!pData || size == 0)
			return;

		const size_t endPosition = m_position + size;
		if (endPosition > m_buffer.size())
			m_buffer.resize(endPosition);
		std::memcpy(m_buffer.data() + m_position, pData, size);
		m_position = endPosition;
	}

	UINT Read(void* pData, UINT size)
	{
		if (!pData || size == 0 || m_position >= m_buffer.size())
			return 0;

		const size_t readSize = std::min<size_t>(size, m_buffer.size() - m_position);
		std::memcpy(pData, m_buffer.data() + m_position, readSize);
		m_position += readSize;
		return static_cast<UINT>(readSize);
	}

	void SetLength(ULONGLONG length)
	{
		m_buffer.resize(static_cast<size_t>(length));
		m_position = std::min(m_position, m_buffer.size());
	}

	ULONGLONG GetLength() const   { return static_cast<ULONGLONG>(m_buffer.size()); }
	ULONGLONG GetPosition() const { return static_cast<ULONGLONG>(m_position); }

	BYTE* GetMemPtr()             { return m_buffer.empty() ? nullptr : m_buffer.data(); }
	const BYTE* GetMemPtr() const { return m_buffer.empty() ? nullptr : m_buffer.data(); }

	void Close()
	{
		m_buffer.clear();
		m_position = 0;
	}

	BYTE* Detach()
	{
		CRY_ASSERT_MESSAGE(false, "CCryMemFile::Detach is unsupported; use GetMemPtr");
		return nullptr;
	}

private:
	std::vector<BYTE> m_buffer;
	size_t            m_position = 0;
};
