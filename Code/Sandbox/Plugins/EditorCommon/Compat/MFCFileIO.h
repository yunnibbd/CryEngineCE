// MFC File I/O Compatibility — Real implementations for CFile, CArchive, CMemFile
#ifndef _AFX
#pragma once
#include <CryCore/Platform/CryWindows.h>
#include <cstdio>
#include <cstring>
#include <vector>

// ─── CFileException ────────────────────────────────────────────────
struct CFileException {};

// ─── CFile — Real file I/O via fopen/fread/fwrite ────────────────
class CFile
{
public:
	enum OpenFlags {
		modeRead      = 0x0000,
		modeWrite     = 0x0001,
		modeReadWrite = 0x0002,
		typeText      = 0x4000,
		typeBinary    = 0x8000,
		shareCompat   = 0x0000,
		shareExclusive = 0x0010,
		modeCreate    = 0x1000,
		modeNoTruncate = 0x2000,
	};

	enum SeekPosition { begin = 0, current = 1, end = 2 };

	CFile() : m_file(nullptr) {}
	~CFile() { Close(); }

	BOOL Open(const char* pszFileName, UINT nOpenFlags, CFileException* = nullptr)
	{
		Close();
		const char* mode = "rb";
		if (nOpenFlags & modeWrite)
			mode = (nOpenFlags & modeRead) ? "r+b" : "wb";
		if (nOpenFlags & modeCreate)
			mode = (nOpenFlags & modeRead) ? "w+b" : "wb";
		m_file = fopen(pszFileName, mode);
		return m_file != nullptr;
	}

	UINT Read(void* lpBuf, UINT nCount)
	{
		if (!m_file) return 0;
		return (UINT)fread(lpBuf, 1, nCount, m_file);
	}

	void Write(const void* lpBuf, UINT nCount)
	{
		if (m_file) fwrite(lpBuf, 1, nCount, m_file);
	}

	ULONGLONG Seek(LONGLONG lOff, UINT nFrom)
	{
		if (!m_file) return 0;
		int origin = SEEK_SET;
		if (nFrom == current) origin = SEEK_CUR;
		else if (nFrom == end) origin = SEEK_END;
		_fseeki64(m_file, lOff, origin);
		return _ftelli64(m_file);
	}

	ULONGLONG GetPosition() const { return m_file ? _ftelli64(m_file) : 0; }
	ULONGLONG GetLength() const
	{
		if (!m_file) return 0;
		ULONGLONG pos = _ftelli64(m_file);
		_fseeki64(m_file, 0, SEEK_END);
		ULONGLONG len = _ftelli64(m_file);
		_fseeki64(m_file, pos, SEEK_SET);
		return len;
	}

	void Close()
	{
		if (m_file) { fclose(m_file); m_file = nullptr; }
	}

	static void Rename(const char* oldName, const char* newName) { ::rename(oldName, newName); }
	static void Remove(const char* fileName) { ::remove(fileName); }

private:
	FILE* m_file;
};

// ─── CArchive — MFC-compatible serialization ──────────────────────
class CArchive
{
public:
	enum Mode { store = 0, load = 1 };

	CArchive(CFile* pFile, UINT nMode, int nBufSize = 4096, void* lpBuf = nullptr)
		: m_file(pFile), m_mode(nMode) {}

	bool IsLoading() const { return m_mode == load; }
	bool IsStoring() const { return m_mode == store; }

	UINT Read(void* lpBuf, UINT nMax)
	{
		if (!m_file) return 0;
		return m_file->Read(lpBuf, nMax);
	}

	void Write(const void* lpBuf, UINT nMax)
	{
		if (m_file) m_file->Write(lpBuf, nMax);
	}

	// ─── Primitive type operators ──────────────────────────────
	CArchive& operator<<(int n)        { Write(&n, sizeof(n)); return *this; }
	CArchive& operator<<(unsigned n)   { Write(&n, sizeof(n)); return *this; }
	CArchive& operator<<(short n)      { Write(&n, sizeof(n)); return *this; }
	CArchive& operator<<(unsigned short n) { Write(&n, sizeof(n)); return *this; }
	CArchive& operator<<(long n)       { Write(&n, sizeof(n)); return *this; }
	CArchive& operator<<(unsigned long n) { Write(&n, sizeof(n)); return *this; }
	CArchive& operator<<(float f)      { Write(&f, sizeof(f)); return *this; }
	CArchive& operator<<(double d)     { Write(&d, sizeof(d)); return *this; }
	CArchive& operator<<(char c)       { Write(&c, sizeof(c)); return *this; }
	CArchive& operator<<(unsigned char c) { Write(&c, sizeof(c)); return *this; }

	CArchive& operator>>(int& n)       { Read(&n, sizeof(n)); return *this; }
	CArchive& operator>>(unsigned& n)  { Read(&n, sizeof(n)); return *this; }
	CArchive& operator>>(short& n)     { Read(&n, sizeof(n)); return *this; }
	CArchive& operator>>(unsigned short& n) { Read(&n, sizeof(n)); return *this; }
	CArchive& operator>>(long& n)      { Read(&n, sizeof(n)); return *this; }
	CArchive& operator>>(unsigned long& n) { Read(&n, sizeof(n)); return *this; }
	CArchive& operator>>(float& f)     { Read(&f, sizeof(f)); return *this; }
	CArchive& operator>>(double& d)    { Read(&d, sizeof(d)); return *this; }
	CArchive& operator>>(char& c)      { Read(&c, sizeof(c)); return *this; }
	CArchive& operator>>(unsigned char& c) { Read(&c, sizeof(c)); return *this; }

	// ─── String operators ──────────────────────────────────────
	CArchive& operator<<(const CStringCompat& str)
	{
		size_t len = str.GetLength();
		if (len < 255)
		{
			BYTE b = (BYTE)len;
			Write(&b, 1);
		}
		else if (len < 0xFFFE)
		{
			BYTE b = 0xFF;
			WORD w = (WORD)len;
			Write(&b, 1);
			Write(&w, sizeof(w));
		}
		else
		{
			BYTE b = 0xFF;
			WORD w = 0xFFFF;
			DWORD dw = (DWORD)len;
			Write(&b, 1);
			Write(&w, sizeof(w));
			Write(&dw, sizeof(dw));
		}
		if (len > 0)
			Write(str.GetString(), (UINT)len);
		return *this;
	}

	CArchive& operator>>(CStringCompat& str)
	{
		UINT len;
		BYTE b; Read(&b, 1);
		if (b < 0xFF)
			len = b;
		else
		{
			WORD w; Read(&w, sizeof(w));
			if (w == 0xFFFF)
			{
				DWORD dw; Read(&dw, sizeof(dw));
				len = dw;
			}
			else
				len = w;
		}
		str.Empty();
		if (len > 0)
		{
			char* buf = str.GetBuffer(len);
			Read(buf, len);
			buf[len] = '\0';
			str.ReleaseBuffer(len);
		}
		return *this;
	}

	// Forward compat: operator<<(const string&) defined in EditorUtils.cpp delegates to CString
	// Forward compat: operator>>(string&) defined in EditorUtils.cpp delegates to CString

private:
	CFile* m_file;
	UINT   m_mode;
};

// ─── CMemFile — Memory-backed file ─────────────────────────────────
class CMemFile : public CFile
{
public:
	CMemFile(UINT nGrowBytes = 1024) : m_growBytes(nGrowBytes), m_position(0) {}
	CMemFile(BYTE* lpBuffer, UINT nBufferSize, UINT nGrowBytes = 0)
		: m_growBytes(nGrowBytes), m_position(0)
	{
		m_data.assign(lpBuffer, lpBuffer + nBufferSize);
	}
	virtual ~CMemFile() {}

	void Write(const void* lpBuf, UINT nCount)
	{
		if (nCount == 0) return;
		size_t endPos = m_position + nCount;
		if (endPos > m_data.size())
			m_data.resize(endPos);
		memcpy(m_data.data() + m_position, lpBuf, nCount);
		m_position = endPos;
	}

	UINT Read(void* lpBuf, UINT nCount)
	{
		if (m_position >= m_data.size()) return 0;
		size_t avail = m_data.size() - m_position;
		if (nCount > avail) nCount = (UINT)avail;
		memcpy(lpBuf, m_data.data() + m_position, nCount);
		m_position += nCount;
		return nCount;
	}

	ULONGLONG Seek(LONGLONG lOff, UINT nFrom)
	{
		switch (nFrom)
		{
		case begin:   m_position = (size_t)lOff; break;
		case current: m_position = (size_t)((LONGLONG)m_position + lOff); break;
		case end:     m_position = (size_t)((LONGLONG)m_data.size() + lOff); break;
		}
		return m_position;
	}

	ULONGLONG GetPosition() const { return m_position; }
	ULONGLONG GetLength() const   { return m_data.size(); }

	virtual void Close() { m_data.clear(); m_position = 0; }

	BYTE* m_lpBuffer = nullptr; // Backward compat

	BYTE* GetBufferPtr() { return m_data.data(); }

protected:
	virtual BYTE* Alloc(SIZE_T nBytes)   { m_data.resize(nBytes); return m_data.data(); }
	virtual void  Free(BYTE* lpMem)      { m_data.clear(); }
	virtual BYTE* Realloc(BYTE* lpMem, SIZE_T nBytes) { m_data.resize(nBytes); return m_data.data(); }

	std::vector<BYTE> m_data;
	UINT              m_growBytes;
	size_t            m_position;
};
#endif // !_AFX
