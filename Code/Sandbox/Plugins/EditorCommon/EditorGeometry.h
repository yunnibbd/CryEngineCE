// Copyright 2001-2026 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <CryCore/Platform/platform.h>

#include <algorithm>

//! MFC-free screen-space point with the small convenience API historically
//! supplied by CPoint. Inheriting POINT keeps Win32 API interop zero-cost.
struct SEditorPoint : POINT
{
	SEditorPoint() { x = 0; y = 0; }
	SEditorPoint(LONG xValue, LONG yValue) { x = xValue; y = yValue; }
	SEditorPoint(const POINT& point) { x = point.x; y = point.y; }

	void SetPoint(LONG xValue, LONG yValue) { x = xValue; y = yValue; }
	void Offset(LONG xOffset, LONG yOffset) { x += xOffset; y += yOffset; }
	void Offset(const POINT& offset) { Offset(offset.x, offset.y); }

	SEditorPoint& operator=(const POINT& point) { x = point.x; y = point.y; return *this; }
	SEditorPoint& operator+=(const POINT& point) { x += point.x; y += point.y; return *this; }
	SEditorPoint& operator-=(const POINT& point) { x -= point.x; y -= point.y; return *this; }
};

inline SEditorPoint operator+(const SEditorPoint& lhs, const POINT& rhs) { return SEditorPoint(lhs.x + rhs.x, lhs.y + rhs.y); }
inline SEditorPoint operator-(const SEditorPoint& lhs, const POINT& rhs) { return SEditorPoint(lhs.x - rhs.x, lhs.y - rhs.y); }
inline bool operator==(const SEditorPoint& lhs, const POINT& rhs) { return lhs.x == rhs.x && lhs.y == rhs.y; }
inline bool operator!=(const SEditorPoint& lhs, const POINT& rhs) { return !(lhs == rhs); }

//! MFC-free screen-space rectangle with CRect-compatible convenience methods.
//! Inheriting RECT allows direct use with Win32 rectangle functions.
struct SEditorRect : RECT
{
	SEditorRect() { SetRectEmpty(); }
	SEditorRect(LONG leftValue, LONG topValue, LONG rightValue, LONG bottomValue)
	{
		SetRect(leftValue, topValue, rightValue, bottomValue);
	}
	SEditorRect(const POINT& topLeft, const POINT& bottomRight)
	{
		SetRect(topLeft.x, topLeft.y, bottomRight.x, bottomRight.y);
	}
	SEditorRect(const RECT& rect)
	{
		SetRect(rect.left, rect.top, rect.right, rect.bottom);
	}

	SEditorRect& operator=(const RECT& rect)
	{
		SetRect(rect.left, rect.top, rect.right, rect.bottom);
		return *this;
	}

	operator RECT*() { return this; }
	operator const RECT*() const { return this; }

	LONG Width() const  { return right - left; }
	LONG Height() const { return bottom - top; }
	bool IsRectEmpty() const { return ::IsRectEmpty(this) != FALSE; }
	bool PtInRect(const POINT& point) const { return ::PtInRect(this, point) != FALSE; }

	void SetRect(LONG leftValue, LONG topValue, LONG rightValue, LONG bottomValue)
	{
		left = leftValue;
		top = topValue;
		right = rightValue;
		bottom = bottomValue;
	}
	void SetRect(const POINT& topLeft, const POINT& bottomRight)
	{
		SetRect(topLeft.x, topLeft.y, bottomRight.x, bottomRight.y);
	}
	void SetRectEmpty() { ::SetRectEmpty(this); }
	void NormalizeRect()
	{
		if (left > right)
			std::swap(left, right);
		if (top > bottom)
			std::swap(top, bottom);
	}
	bool IntersectRect(const RECT* first, const RECT* second) { return ::IntersectRect(this, first, second) != FALSE; }
	bool IntersectRect(const RECT& first, const RECT& second) { return IntersectRect(&first, &second); }
	bool UnionRect(const RECT* first, const RECT* second) { return ::UnionRect(this, first, second) != FALSE; }
	bool UnionRect(const RECT& first, const RECT& second) { return UnionRect(&first, &second); }
	void InflateRect(LONG x, LONG y) { ::InflateRect(this, x, y); }
	void InflateRect(LONG leftAmount, LONG topAmount, LONG rightAmount, LONG bottomAmount)
	{
		left -= leftAmount;
		top -= topAmount;
		right += rightAmount;
		bottom += bottomAmount;
	}
	void DeflateRect(LONG x, LONG y) { InflateRect(-x, -y); }
	void DeflateRect(LONG leftAmount, LONG topAmount, LONG rightAmount, LONG bottomAmount)
	{
		InflateRect(-leftAmount, -topAmount, -rightAmount, -bottomAmount);
	}
	void OffsetRect(LONG x, LONG y) { ::OffsetRect(this, x, y); }
	void OffsetRect(const POINT& point) { OffsetRect(point.x, point.y); }

	SEditorPoint TopLeft() const { return SEditorPoint(left, top); }
	SEditorPoint BottomRight() const { return SEditorPoint(right, bottom); }
	SEditorPoint CenterPoint() const { return SEditorPoint((left + right) / 2, (top + bottom) / 2); }

	SEditorRect& operator&=(const RECT& rect)
	{
		SEditorRect intersection;
		intersection.IntersectRect(*this, rect);
		*this = intersection;
		return *this;
	}
};

inline SEditorRect operator&(const SEditorRect& lhs, const RECT& rhs)
{
	SEditorRect intersection;
	intersection.IntersectRect(lhs, rhs);
	return intersection;
}

inline SEditorRect operator+(const SEditorRect& rect, const POINT& offset)
{
	SEditorRect result(rect);
	result.OffsetRect(offset);
	return result;
}

inline SEditorRect operator-(const SEditorRect& rect, const POINT& offset)
{
	SEditorRect result(rect);
	result.OffsetRect(-offset.x, -offset.y);
	return result;
}
