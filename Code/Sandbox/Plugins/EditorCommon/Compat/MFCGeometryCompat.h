// Copyright 2021 Crytek GmbH / Crytek Group. All rights reserved.
#ifndef _AFX
//
// MFC Geometry Compatibility Layer
// Provides MFC-compatible CRect, CPoint, CSize classes backed by Qt types.
// This header enables incremental removal of MFC dependency from Sandbox editor code.
//
// Important: CPoint, CRect, CSize inherit from Win32 POINT, RECT, SIZE
// respectively, exactly as MFC does. This ensures implicit reference
// conversions (CPoint& → POINT&) work correctly.

#pragma once

#include <QRect>
#include <QPoint>
#include <QSize>
// POINT, RECT, SIZE, BOOL are provided via platform.h → CryWindows.h

// ─── CSize ──────────────────────────────────────────────────────────
// MFC's CSize inherits from Win32 SIZE.
class CSize : public SIZE
{
public:
	// ── construction ──
	CSize() { cx = 0; cy = 0; }
	CSize(int initCX, int initCY) { cx = initCX; cy = initCY; }
	CSize(SIZE initSize) { cx = initSize.cx; cy = initSize.cy; }
	explicit CSize(const QSize& qs) { cx = qs.width(); cy = qs.height(); }
	CSize(POINT initPt) { cx = initPt.x; cy = initPt.y; }

	// ── Qt interop ──
	QSize ToQSize() const { return QSize(cx, cy); }
	static CSize FromQSize(const QSize& qs) { return CSize(qs.width(), qs.height()); }

	// ── operators ──
	BOOL operator==(SIZE size) const { return cx == size.cx && cy == size.cy; }
	BOOL operator!=(SIZE size) const { return !(*this == size); }
	void operator+=(SIZE size) { cx += size.cx; cy += size.cy; }
	void operator-=(SIZE size) { cx -= size.cx; cy -= size.cy; }
};

// ─── CPoint ─────────────────────────────────────────────────────────
// MFC's CPoint inherits from Win32 POINT.
class CPoint : public POINT
{
public:
	// ── construction ──
	CPoint() { x = 0; y = 0; }
	CPoint(int initX, int initY) { x = initX; y = initY; }
	CPoint(POINT initPt) { x = initPt.x; y = initPt.y; }
	explicit CPoint(const QPoint& qp) { x = qp.x(); y = qp.y(); }
	explicit CPoint(SIZE initSize) { x = initSize.cx; y = initSize.cy; }

	// ── Qt interop ──
	QPoint ToQPoint() const { return QPoint(x, y); }
	static CPoint FromQPoint(const QPoint& qp) { return CPoint(qp.x(), qp.y()); }

	// ── MFC-compatible methods ──
	void Offset(int xOffset, int yOffset) { x += xOffset; y += yOffset; }
	void Offset(POINT point) { x += point.x; y += point.y; }
	void SetPoint(int xPos, int yPos) { x = xPos; y = yPos; }
	void Offset(SIZE size) { x += size.cx; y += size.cy; }

	// ── operators ──
	BOOL operator==(POINT point) const { return x == point.x && y == point.y; }
	BOOL operator!=(POINT point) const { return !(*this == point); }
	void operator+=(SIZE size) { x += size.cx; y += size.cy; }
	void operator+=(POINT point) { x += point.x; y += point.y; }
	void operator-=(SIZE size) { x -= size.cx; y -= size.cy; }
	void operator-=(POINT point) { x -= point.x; y -= point.y; }
	CPoint operator+(SIZE size) const { return CPoint(x + size.cx, y + size.cy); }
	CPoint operator-(SIZE size) const { return CPoint(x - size.cx, y - size.cy); }
	CPoint operator+(POINT point) const { return CPoint(x + point.x, y + point.y); }
	CPoint operator-(POINT point) const { return CPoint(x - point.x, y - point.y); }
	CPoint operator-() const { return CPoint(-x, -y); }
};

// ─── CRect ──────────────────────────────────────────────────────────
// MFC's CRect inherits from Win32 RECT.
class CRect : public RECT
{
public:
	// ── construction ──
	CRect() { left = 0; top = 0; right = 0; bottom = 0; }
	CRect(int l, int t, int r, int b) { left = l; top = t; right = r; bottom = b; }
	CRect(const RECT& srcRect) { left = srcRect.left; top = srcRect.top; right = srcRect.right; bottom = srcRect.bottom; }
	CRect(POINT topLeft, POINT bottomRight) { left = topLeft.x; top = topLeft.y; right = bottomRight.x; bottom = bottomRight.y; }
	CRect(POINT topLeft, SIZE size) { left = topLeft.x; top = topLeft.y; right = topLeft.x + size.cx; bottom = topLeft.y + size.cy; }
	explicit CRect(const QRect& qr) { left = qr.left(); top = qr.top(); right = qr.left() + qr.width(); bottom = qr.top() + qr.height(); }

	// ── Qt interop ──
	QRect ToQRect() const { return QRect(left, top, right - left, bottom - top); }
	static CRect FromQRect(const QRect& qr) { return CRect(qr.left(), qr.top(), qr.left() + qr.width(), qr.top() + qr.height()); }

	// ── MFC-compatible methods ──
	int Width()   const noexcept { return right - left; }
	int Height()  const noexcept { return bottom - top; }
	CSize Size()  const noexcept { return CSize(right - left, bottom - top); }

	CPoint& TopLeft()       { return *reinterpret_cast<CPoint*>(&left); }
	const CPoint& TopLeft() const { return *reinterpret_cast<const CPoint*>(&left); }
	CPoint& BottomRight()    { return *reinterpret_cast<CPoint*>(&right); }
	const CPoint& BottomRight() const { return *reinterpret_cast<const CPoint*>(&right); }

	CPoint CenterPoint() const { return CPoint((left + right) / 2, (top + bottom) / 2); }

	void SetRect(int x1, int y1, int x2, int y2) { left = x1; top = y1; right = x2; bottom = y2; }
	void SetRectEmpty() { left = top = right = bottom = 0; }

	BOOL IsRectEmpty() const noexcept { return left >= right || top >= bottom; }
	BOOL IsRectNull()  const noexcept { return left == 0 && top == 0 && right == 0 && bottom == 0; }

	BOOL PtInRect(POINT point) const noexcept { return point.x >= left && point.x < right && point.y >= top && point.y < bottom; }

	void InflateRect(int dx, int dy)         { left -= dx; top -= dy; right += dx; bottom += dy; }
	void InflateRect(SIZE size)              { InflateRect(size.cx, size.cy); }
	void InflateRect(const RECT* lpRect)     { left -= lpRect->left; top -= lpRect->top; right += lpRect->right; bottom += lpRect->bottom; }
	void InflateRect(int l, int t, int r, int b) { left -= l; top -= t; right += r; bottom += b; }

	void DeflateRect(int dx, int dy)         { InflateRect(-dx, -dy); }
	void DeflateRect(SIZE size)              { DeflateRect(size.cx, size.cy); }
	void DeflateRect(const RECT* lpRect)     { left += lpRect->left; top += lpRect->top; right -= lpRect->right; bottom -= lpRect->bottom; }
	void DeflateRect(int l, int t, int r, int b) { InflateRect(-l, -t, -r, -b); }

	void OffsetRect(int dx, int dy) { left += dx; right += dx; top += dy; bottom += dy; }
	void OffsetRect(SIZE size)      { OffsetRect(size.cx, size.cy); }
	void OffsetRect(POINT point)    { OffsetRect(point.x, point.y); }

	void MoveToX(int x) { right = (right - left) + x; left = x; }
	void MoveToY(int y) { bottom = (bottom - top) + y; top = y; }
	void MoveToXY(int x, int y) { MoveToX(x); MoveToY(y); }

	BOOL IntersectRect(const RECT* lpRect1, const RECT* lpRect2)
	{
		left   = (lpRect1->left > lpRect2->left) ? lpRect1->left : lpRect2->left;
		top    = (lpRect1->top > lpRect2->top)   ? lpRect1->top   : lpRect2->top;
		right  = (lpRect1->right < lpRect2->right)   ? lpRect1->right  : lpRect2->right;
		bottom = (lpRect1->bottom < lpRect2->bottom) ? lpRect1->bottom : lpRect2->bottom;
		return !IsRectEmpty();
	}

	BOOL UnionRect(const RECT* lpRect1, const RECT* lpRect2)
	{
		left   = (lpRect1->left < lpRect2->left)   ? lpRect1->left   : lpRect2->left;
		top    = (lpRect1->top < lpRect2->top)     ? lpRect1->top    : lpRect2->top;
		right  = (lpRect1->right > lpRect2->right) ? lpRect1->right  : lpRect2->right;
		bottom = (lpRect1->bottom > lpRect2->bottom) ? lpRect1->bottom : lpRect2->bottom;
		return !IsRectEmpty();
	}

	BOOL SubtractRect(const RECT* lpRectSrc1, const RECT* lpRectSrc2) { return IntersectRect(lpRectSrc1, lpRectSrc2) == FALSE; }

	void NormalizeRect()
	{
		if (left > right)  { int t = left; left = right; right = t; }
		if (top > bottom)  { int t = top; top = bottom; bottom = t; }
	}

	void CopyRect(const RECT* lpSrcRect) { static_cast<RECT&>(*this) = *lpSrcRect; }
	BOOL EqualRect(const RECT* lpRect) const { return *this == *lpRect; }

	// ── operators ──
	CRect& operator=(const RECT& srcRect) { static_cast<RECT&>(*this) = srcRect; return *this; }
	BOOL operator==(const RECT& rect) const { return left == rect.left && top == rect.top && right == rect.right && bottom == rect.bottom; }
	BOOL operator!=(const RECT& rect) const { return !(*this == rect); }

	void operator+=(POINT point) { OffsetRect(point.x, point.y); }
	void operator+=(SIZE size)   { OffsetRect(size.cx, size.cy); }
	void operator+=(const RECT* lpRect) { left += lpRect->left; top += lpRect->top; right += lpRect->right; bottom += lpRect->bottom; }
	void operator-=(POINT point) { OffsetRect(-point.x, -point.y); }
	void operator-=(SIZE size)   { OffsetRect(-size.cx, -size.cy); }
	void operator-=(const RECT* lpRect) { left -= lpRect->left; top -= lpRect->top; right -= lpRect->right; bottom -= lpRect->bottom; }

	// Implicit pointer conversion (MFC compat: CRect value → RECT*)
	operator LPRECT() { return this; }
	operator LPCRECT() const { return this; }
};


// ─── Non-member operator overloads ─────────────────────────────────
inline CPoint operator+(POINT pt, SIZE sz) { return CPoint(pt.x + sz.cx, pt.y + sz.cy); }
inline CPoint operator-(POINT pt, SIZE sz) { return CPoint(pt.x - sz.cx, pt.y - sz.cy); }
inline CPoint operator+(POINT a, POINT b)  { return CPoint(a.x + b.x, a.y + b.y); }
inline CPoint operator-(POINT a, POINT b)  { return CPoint(a.x - b.x, a.y - b.y); }

inline CSize operator+(SIZE a, SIZE b) { return CSize(a.cx + b.cx, a.cy + b.cy); }
inline CSize operator-(SIZE a, SIZE b) { return CSize(a.cx - b.cx, a.cy - b.cy); }
inline CSize operator-(SIZE s)         { return CSize(-s.cx, -s.cy); }

inline CRect operator+(const RECT& rc, POINT pt)      { CRect r(rc); r += pt; return r; }
inline CRect operator-(const RECT& rc, POINT pt)      { CRect r(rc); r -= pt; return r; }
inline CRect operator+(const RECT& rc, SIZE sz)       { CRect r(rc); r += sz; return r; }
inline CRect operator-(const RECT& rc, SIZE sz)       { CRect r(rc); r -= sz; return r; }
inline CRect operator+(const RECT& rc, const RECT* lp) { CRect r(rc); r += lp; return r; }
inline CRect operator-(const RECT& rc, const RECT* lp) { CRect r(rc); r -= lp; return r; }
#endif // !_AFX
