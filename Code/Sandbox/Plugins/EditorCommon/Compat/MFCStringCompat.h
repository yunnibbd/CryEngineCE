// Copyright 2021 Crytek GmbH / Crytek Group. All rights reserved.
//
// MFC CString Compatibility Layer
// Provides an MFC-compatible CString class backed by CryString (string).
// This header enables incremental removal of MFC dependency from Sandbox editor code.
//
// Usage:
//   Replace #include <afxwin.h> / #include <afx.h> with #include "Compat/MFCStringCompat.h"
//   Existing code using CString compiles with minimal changes.
//   New code should prefer string (CryString) or QString directly.

#pragma once

#include <CryString/CryString.h>
#include <CryString/CryStringUtils.h>
#include <CryString/StringUtils.h>
#include <vector>
#include <cstdarg>
#include <cstdio>

// ─── CStringCompat ─────────────────────────────────────────────────
// MFC-compatible CString replacement backed by CryString.
// Covers all CString API used in the Sandbox codebase.
class CStringCompat
{
public:
	using size_type  = int;               // MFC uses int for indices
	using value_type = char;

	static const size_type npos = -1;

	// ── construction ─────────────────────────────────────────────
	CStringCompat() = default;
	CStringCompat(const char* s) : m_str(s ? s : "") {}
	CStringCompat(const string& s) : m_str(s) {}
	CStringCompat(const CStringCompat&) = default;
	CStringCompat(CStringCompat&&) = default;

	// ── assignment ───────────────────────────────────────────────
	CStringCompat& operator=(const char* s) { m_str = (s ? s : ""); return *this; }
	CStringCompat& operator=(const string& s) { m_str = s; return *this; }
	CStringCompat& operator=(const CStringCompat&) = default;

	// ── MFC-compatible conversion (LPCTSTR) ──────────────────────
	operator const char*() const { return m_str.data(); }
	const char* operator!() const { return m_str.data(); }

	// ── basic string info ────────────────────────────────────────
	int  GetLength() const { return (int)m_str.length(); }
	bool IsEmpty()  const { return m_str.empty(); }
	void Empty()          { m_str.clear(); }
	void Truncate(int nNewLength) { if (nNewLength >= 0) m_str.resize((size_t)nNewLength); }

	// ── character access ─────────────────────────────────────────
	char GetAt(int i) const { return m_str.at((size_t)i); }
	void SetAt(int i, char ch) { if (i >= 0 && (size_t)i < m_str.size()) m_str.replace((size_t)i, 1, 1, ch); }

	// ── raw buffer access (MFC pattern) ──────────────────────────
	char* GetBuffer(int nMinBufLength)
	{
		if (nMinBufLength > 0 && (size_t)nMinBufLength > m_str.capacity())
			m_str.reserve((size_t)nMinBufLength);
		return const_cast<char*>(m_str.data()); // CryString has contiguous storage
	}
	char* GetBuffer() { return const_cast<char*>(m_str.data()); }
	void  ReleaseBuffer(int nNewLength = -1)
	{
		if (nNewLength >= 0)
			m_str.resize((size_t)nNewLength);
		else
			m_str.resize(strlen(m_str.data()));
	}
	void  LockBuffer()   { /* CryString doesn't need this */ }
	void  UnlockBuffer() { /* CryString doesn't need this */ }
	void  FreeExtra()    { m_str.shrink_to_fit(); }
	void  Preallocate(int nLen) { if (nLen > 0) m_str.reserve((size_t)nLen); }

	// ── case change ──────────────────────────────────────────────
	void MakeLower()  { m_str.MakeLower(); }
	void MakeUpper()  { m_str.MakeUpper(); }
	void MakeReverse()
	{
		// CryString has no writable operator[]; build reversed via push_back
		string reversed;
		reversed.reserve(m_str.size());
		for (size_t i = m_str.size(); i > 0; --i)
			reversed.push_back(m_str.at(i - 1));
		m_str = reversed;
	}

	// ── trimming ─────────────────────────────────────────────────
	void TrimLeft()  { size_t p = m_str.find_first_not_of(" \t\r\n"); if (p != string::npos) m_str.erase(0, p); else m_str.clear(); }
	void TrimRight() { size_t p = m_str.find_last_not_of(" \t\r\n");  if (p != string::npos) m_str.erase(p + 1); else m_str.clear(); }
	void Trim()      { TrimRight(); TrimLeft(); }
	void TrimLeft(char chTarget)  { size_t p = m_str.find_first_not_of(chTarget); if (p != string::npos) m_str.erase(0, p); else m_str.clear(); }
	void TrimRight(char chTarget) { size_t p = m_str.find_last_not_of(chTarget);  if (p != string::npos) m_str.erase(p + 1); else m_str.clear(); }
	void Trim(char chTarget)      { TrimRight(chTarget); TrimLeft(chTarget); }

	// ── find ─────────────────────────────────────────────────────
	int Find(char ch, int nStart = 0) const { return (int)m_str.find(ch, (size_t)nStart); }
	int Find(const char* pszSub, int nStart = 0) const { return (int)m_str.find(pszSub, (size_t)nStart); }
	int ReverseFind(char ch) const { return (int)m_str.rfind(ch); }
	int FindOneOf(const char* pszCharSet) const { return (int)m_str.find_first_of(pszCharSet); }

	// ── comparison ───────────────────────────────────────────────
	int Compare(const char* psz) const { return m_str.compare(psz); }
	int Compare(const CStringCompat& s) const { return m_str.compare(s.m_str); }
	int CompareNoCase(const char* psz) const { return m_str.CompareNoCase(psz); }
	int CompareNoCase(const CStringCompat& s) const { return m_str.CompareNoCase(s.m_str); }

	// ── substring extraction ─────────────────────────────────────
	CStringCompat Left(int nCount) const
	{
		if (nCount <= 0) return CStringCompat();
		if (nCount >= (int)m_str.size()) return *this;
		return CStringCompat(m_str.substr(0, (size_t)nCount));
	}
	CStringCompat Right(int nCount) const
	{
		if (nCount <= 0) return CStringCompat();
		size_t len = m_str.size();
		if ((size_t)nCount >= len) return *this;
		return CStringCompat(m_str.substr(len - (size_t)nCount, (size_t)nCount));
	}
	CStringCompat Mid(int nFirst) const
	{
		if (nFirst < 0) nFirst = 0;
		if ((size_t)nFirst >= m_str.size()) return CStringCompat();
		return CStringCompat(m_str.substr((size_t)nFirst));
	}
	CStringCompat Mid(int nFirst, int nCount) const
	{
		if (nFirst < 0) { nCount += nFirst; nFirst = 0; }
		if (nCount <= 0 || (size_t)nFirst >= m_str.size()) return CStringCompat();
		return CStringCompat(m_str.substr((size_t)nFirst, (size_t)nCount));
	}

	// ── modification ─────────────────────────────────────────────
	int  Delete(int nIndex, int nCount = 1)
	{
		if (nIndex < 0 || nCount <= 0 || (size_t)nIndex >= m_str.size()) return (int)m_str.size();
		m_str.erase((size_t)nIndex, (size_t)nCount);
		return (int)m_str.size();
	}
	int  Insert(int nIndex, char ch)
	{
		if (nIndex < 0 || (size_t)nIndex > m_str.size()) return (int)m_str.size();
		m_str.insert((size_t)nIndex, 1, ch);
		return (int)m_str.size();
	}
	int  Insert(int nIndex, const char* psz)
	{
		if (nIndex < 0 || (size_t)nIndex > m_str.size() || !psz) return (int)m_str.size();
		m_str.insert((size_t)nIndex, psz);
		return (int)m_str.size();
	}
	int  Remove(char ch)
	{
		// Use index-based removal since CryString::erase only takes indices
		int count = 0;
		for (size_t i = 0; i < m_str.size(); )
		{
			if (m_str[i] == ch)
			{
				m_str.erase(i, 1);
				++count;
			}
			else
			{
				++i;
			}
		}
		return count;
	}
	int  Replace(char chOld, char chNew)
	{
		// Use CryString's built-in character replace (replaces all occurrences)
		m_str.replace(chOld, chNew);
		return 0; // CryString::replace doesn't return count; approximate
	}
	int  Replace(const char* pszOld, const char* pszNew)
	{
		if (!pszOld || !pszNew || !*pszOld) return 0;
		int count = 0;
		string oldStr(pszOld), newStr(pszNew);
		size_t pos = 0;
		while ((pos = m_str.find(oldStr, pos)) != string::npos)
		{
			m_str.replace(pos, oldStr.size(), newStr);
			pos += newStr.size();
			++count;
		}
		return count;
	}

	// ── append ───────────────────────────────────────────────────
	void Append(const char* psz) { if (psz) m_str.append(psz); }
	void Append(const char* psz, int nLength) { if (psz && nLength > 0) m_str.append(psz, (size_t)nLength); }
	void AppendChar(char ch) { m_str.push_back(ch); }
	void AppendFormat(const char* pszFormat, ...)
	{
		va_list args;
		va_start(args, pszFormat);
		string temp;
		temp.FormatV(pszFormat, args);
		m_str.append(temp);
		va_end(args);
	}

	// ── tokenize ─────────────────────────────────────────────────
	// MFC's Tokenize: repeatedly call to get tokens separated by delimiters.
	// Returns empty string when done. On first call, _Tokenize is reset.
	CStringCompat Tokenize(const char* pszTokens, int& nStart) const
	{
		if (pszTokens == nullptr || pszTokens[0] == '\0')
		{
			if (nStart < (int)m_str.size())
			{
				CStringCompat result(m_str.substr((size_t)nStart));
				nStart = (int)m_str.size();
				return result;
			}
			return CStringCompat();
		}

		size_t tokenStart = (size_t)nStart;
		// Skip leading delimiters
		while (tokenStart < m_str.size() && strchr(pszTokens, m_str[tokenStart]) != nullptr)
			++tokenStart;

		if (tokenStart >= m_str.size())
		{
			nStart = -1;
			return CStringCompat();
		}

		size_t tokenEnd = tokenStart;
		while (tokenEnd < m_str.size() && strchr(pszTokens, m_str[tokenEnd]) == nullptr)
			++tokenEnd;

		nStart = (int)tokenEnd;
		return CStringCompat(m_str.substr(tokenStart, tokenEnd - tokenStart));
	}

	// ── span ─────────────────────────────────────────────────────
	CStringCompat SpanIncluding(const char* pszCharSet) const
	{
		size_t i = 0;
		while (i < m_str.size() && strchr(pszCharSet, m_str[i])) ++i;
		return CStringCompat(m_str.substr(0, i));
	}
	CStringCompat SpanExcluding(const char* pszCharSet) const
	{
		size_t i = 0;
		while (i < m_str.size() && !strchr(pszCharSet, m_str[i])) ++i;
		return CStringCompat(m_str.substr(0, i));
	}

	// ── core string access ───────────────────────────────────────
	const char* GetString() const { return m_str.data(); }
	string& GetRawString() { return m_str; }
	const string& GetRawString() const { return m_str; }

	// ── Format (static-like) ─────────────────────────────────────
	void Format(const char* pszFormat, ...)
	{
		va_list args;
		va_start(args, pszFormat);
		m_str.FormatV(pszFormat, args);
		va_end(args);
	}

	void SetString(const char* psz) { m_str = (psz ? psz : ""); }

	// ── operators ────────────────────────────────────────────────
	const char& operator[](int i) const { return m_str.at((size_t)i); }
	char        operator[](int i)       { return m_str.at((size_t)i); }  // read-only; use SetAt() for mutation

	bool operator==(const char* psz) const { return m_str == (psz ? psz : ""); }
	bool operator!=(const char* psz) const { return !(*this == psz); }
	bool operator==(const CStringCompat& s) const { return m_str == s.m_str; }
	bool operator!=(const CStringCompat& s) const { return !(*this == s); }
	bool operator<(const CStringCompat& s) const { return m_str < s.m_str; }

	CStringCompat& operator+=(const char* psz) { Append(psz); return *this; }
	CStringCompat& operator+=(char ch) { AppendChar(ch); return *this; }
	CStringCompat& operator+=(const CStringCompat& s) { m_str.append(s.m_str); return *this; }

	friend CStringCompat operator+(const CStringCompat& lhs, const char* rhs)
	{
		CStringCompat result(lhs);
		result.Append(rhs);
		return result;
	}
	friend CStringCompat operator+(const CStringCompat& lhs, const CStringCompat& rhs)
	{
		CStringCompat result(lhs);
		result += rhs;
		return result;
	}
	friend CStringCompat operator+(const char* lhs, const CStringCompat& rhs)
	{
		CStringCompat result(lhs);
		result += rhs;
		return result;
	}

	// ── LoadString (Win32 resource — no direct replacement) ──────
	// In MFC, LoadString loads from the module's STRINGTABLE resource.
	// Without MFC, this would need a custom implementation.
	// For compatibility, we provide a stub that should be replaced per-use.
	BOOL LoadString(UINT nID) {
		CRY_ASSERT(false, "CString::LoadString is deprecated — replace with localized string system");
		m_str = "";
		return FALSE;
	}

private:
	string m_str;
};

// In non-MFC builds, alias CString to CStringCompat
// If the codebase still uses real MFC CString via <afx.h>, this alias is NOT used.
#ifndef _AFX
	using CString = CStringCompat;
#endif
