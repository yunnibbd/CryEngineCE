// Copyright 2021 Crytek GmbH / Crytek Group. All rights reserved.
#ifndef _AFX
//
// MFC GDI Compatibility Layer
// Provides MFC-compatible CDC, CPaintDC, CClientDC, and GDI object classes
// backed by Qt QPainter / QPen / QBrush / QFont / QPixmap.
//
// Usage:
//   Replace #include <afxwin.h> with #include "Compat/MFCGdiCompat.h"
//   This header provides CPaintDC, CClientDC, CDC, CBrush, CPen, CFont, CBitmap.
//   Existing OnPaint handlers compile with minimal changes.
//   New code should prefer QPainter directly.

#pragma once

#include "MFCGeometryCompat.h"  // for CRect, CPoint, CSize
#include <QPainter>
#include <QPen>
#include <QBrush>
#include <QFont>
#include <QPixmap>
#include <QColor>
#include <QWidget>
// RECT, POINT, SIZE, BOOL provided via platform.h → CryWindows.h

// Qt internal helper for converting HICON to QPixmap
Q_GUI_EXPORT QPixmap qt_pixmapFromWinHICON(HICON icon);

// ─── Forward declarations ─────────────────────────────────────────
class CCompatDC;
class CWnd;
class CPen;
class CBrush;
class CFont;
class CBitmap;
class CPalette;
class CRgn;

// ─── CGdiObject ───────────────────────────────────────────────────
// Abstract base mirroring MFC's CGdiObject
class CGdiObject
{
public:
	virtual ~CGdiObject() = default;
	operator HGDIOBJ() const { return m_hObject; }
	HGDIOBJ GetSafeHandle() const { return m_hObject; }
	bool     IsNull() const { return m_hObject == nullptr; }
	void     DeleteObject() { m_hObject = nullptr; }

protected:
	HGDIOBJ m_hObject = nullptr;
};

// ─── CPen ─────────────────────────────────────────────────────────
// MFC CPen wrapped as QPen for painting + HBITMAP for GDI interop
class CPen : public CGdiObject
{
public:
	CPen() : m_pen(Qt::black) {}
	CPen(int nPenStyle, int nWidth, COLORREF crColor)
		: m_pen(QColor(GetRValue(crColor), GetGValue(crColor), GetBValue(crColor)))
	{
		m_pen.setStyle(ToQtPenStyle(nPenStyle));
		m_pen.setWidth(nWidth);
	}
	CPen(int nPenStyle, int nWidth, const LOGBRUSH* pLogBrush, int nStyleCount = 0, const DWORD* lpStyle = nullptr)
		: m_pen(Qt::black) { /* advanced pen — stub */ }

	static CPen* FromHandle(HPEN hPen)
	{
		CPen* p = new CPen();
		p->m_hObject = hPen;
		LOGPEN lp;
		if (GetObject(hPen, sizeof(lp), &lp))
			p->m_pen = QPen(QColor(GetRValue(lp.lopnColor), GetGValue(lp.lopnColor), GetBValue(lp.lopnColor)), lp.lopnWidth.x, ToQtPenStyle(lp.lopnStyle));
		return p;
	}

	operator HPEN() const { return (HPEN)m_hObject; }
	QPen& GetPen() { return m_pen; }
	const QPen& GetPen() const { return m_pen; }

private:
	static Qt::PenStyle ToQtPenStyle(int mfcStyle)
	{
		switch (mfcStyle)
		{
		case PS_SOLID:      return Qt::SolidLine;
		case PS_DASH:       return Qt::DashLine;
		case PS_DOT:        return Qt::DotLine;
		case PS_DASHDOT:    return Qt::DashDotLine;
		case PS_DASHDOTDOT: return Qt::DashDotDotLine;
		case PS_NULL:       return Qt::NoPen;
		default:            return Qt::SolidLine;
		}
	}
	QPen m_pen;
};

// ─── CBrush ───────────────────────────────────────────────────────
class CBrush : public CGdiObject
{
public:
	CBrush() : m_brush(Qt::NoBrush) {}
	CBrush(COLORREF crColor) : m_brush(QColor(GetRValue(crColor), GetGValue(crColor), GetBValue(crColor))) {}
	CBrush(int nIndex, COLORREF crColor) : m_brush(QColor(GetRValue(crColor), GetGValue(crColor), GetBValue(crColor)), ToQtBrushStyle(nIndex)) {}
	CBrush(CBitmap* pBitmap) { /* patterned brush — stub */ m_brush = Qt::NoBrush; }

	static CBrush* FromHandle(HBRUSH hBrush)
	{
		CBrush* p = new CBrush();
		p->m_hObject = hBrush;
		p->m_brush = Qt::NoBrush; // can't extract style from HBRUSH easily
		return p;
	}

	operator HBRUSH() const { return (HBRUSH)m_hObject; }
	QBrush& GetBrush() { return m_brush; }
	const QBrush& GetBrush() const { return m_brush; }

private:
	static Qt::BrushStyle ToQtBrushStyle(int nIndex)
	{
		switch (nIndex)
		{
		case HS_BDIAGONAL: return Qt::BDiagPattern;
		case HS_CROSS:     return Qt::CrossPattern;
		case HS_DIAGCROSS: return Qt::DiagCrossPattern;
		case HS_FDIAGONAL: return Qt::FDiagPattern;
		case HS_HORIZONTAL:return Qt::HorPattern;
		case HS_VERTICAL:  return Qt::VerPattern;
		default:           return Qt::SolidPattern;
		}
	}
	QBrush m_brush;
};

// ─── CFont ────────────────────────────────────────────────────────
class CFont : public CGdiObject
{
public:
	CFont() = default;

	BOOL CreateFont(int nHeight, int nWidth, int nEscapement, int nOrientation,
	                int fnWeight, DWORD fdwItalic, DWORD fdwUnderline, DWORD fdwStrikeOut,
	                DWORD fdwCharSet, DWORD fdwOutputPrecision, DWORD fdwClipPrecision,
	                DWORD fdwQuality, DWORD fdwPitchAndFamily, const char* lpszFace)
	{
		m_font = QFont(QString::fromLatin1(lpszFace), abs(nHeight));
		m_font.setWeight((fnWeight >= FW_BOLD) ? QFont::Bold : QFont::Normal);
		m_font.setItalic(fdwItalic != 0);
		m_font.setUnderline(fdwUnderline != 0);
		m_font.setStrikeOut(fdwStrikeOut != 0);
		if (nEscapement != 0) {} // Qt handles orientation differently
		return TRUE;
	}

	BOOL CreateFontIndirect(const LOGFONT* lpLogFont)
	{
		if (!lpLogFont) return FALSE;
		return CreateFont(lpLogFont->lfHeight, lpLogFont->lfWidth,
			lpLogFont->lfEscapement, lpLogFont->lfOrientation,
			lpLogFont->lfWeight, lpLogFont->lfItalic, lpLogFont->lfUnderline,
			lpLogFont->lfStrikeOut, lpLogFont->lfCharSet,
			lpLogFont->lfOutPrecision, lpLogFont->lfClipPrecision,
			lpLogFont->lfQuality, lpLogFont->lfPitchAndFamily,
			lpLogFont->lfFaceName);
	}

	static CFont* FromHandle(HFONT hFont)
	{
		CFont* p = new CFont();
		p->m_hObject = hFont;
		LOGFONT lf;
		if (GetObject(hFont, sizeof(lf), &lf))
			p->CreateFontIndirect(&lf);
		return p;
	}

	operator HFONT() const { return (HFONT)m_hObject; }
	QFont& GetFont() { return m_font; }
	const QFont& GetFont() const { return m_font; }

private:
	QFont m_font;
};

// ─── CBitmap ──────────────────────────────────────────────────────
class CBitmap : public CGdiObject
{
public:
	CBitmap() = default;

	BOOL LoadBitmap(const char* lpszResourceName)
	{
		m_pixmap = QPixmap(QString::fromLatin1(lpszResourceName));
		return !m_pixmap.isNull();
	}

	BOOL CreateCompatibleBitmap(CCompatDC* pDC, int nWidth, int nHeight)
	{
		m_pixmap = QPixmap(nWidth, nHeight);
		return !m_pixmap.isNull();
	}

	BOOL GetBitmap(BITMAP* pBitMap)
	{
		if (!pBitMap) return FALSE;
		memset(pBitMap, 0, sizeof(BITMAP));
		pBitMap->bmWidth = m_pixmap.width();
		pBitMap->bmHeight = m_pixmap.height();
		pBitMap->bmBitsPixel = m_pixmap.depth();
		return TRUE;
	}

	static CBitmap* FromHandle(HBITMAP hBitmap)
	{
		CBitmap* p = new CBitmap();
		p->m_hObject = hBitmap;
		// Qt 5 has no public fromWinHBITMAP; use internal qt_pixmapFromWinHBITMAP if available
		// Stub: real conversion requires platform-specific code. Use FromHandle only during transition.
		return p;
	}

	operator HBITMAP() const { return (HBITMAP)m_hObject; }
	QPixmap& GetPixmap() { return m_pixmap; }
	const QPixmap& GetPixmap() const { return m_pixmap; }

private:
	QPixmap m_pixmap;
};

// ─── CPalette ─────────────────────────────────────────────────────
class CPalette : public CGdiObject
{
public:
	CPalette() = default;
	operator HPALETTE() const { return (HPALETTE)m_hObject; }
};

// ─── CRgn ─────────────────────────────────────────────────────────
class CRgn : public CGdiObject
{
public:
	CRgn() = default;
	BOOL CreateRectRgn(int x1, int y1, int x2, int y2)
	{
		m_region = QRegion(x1, y1, x2 - x1, y2 - y1);
		return TRUE;
	}
	BOOL PtInRegion(int x, int y) const { return m_region.contains(QPoint(x, y)); }
	BOOL PtInRegion(POINT point) const { return m_region.contains(QPoint(point.x, point.y)); }
	operator HRGN() const { return (HRGN)m_hObject; }
	QRegion& GetRegion() { return m_region; }

private:
	QRegion m_region;
};

// ─── CCompatDC (CDC replacement) ──────────────────────────────────
// MFC-compatible device context backed by QPainter.
// Covers all CDC methods actually used in the Sandbox codebase.
class CCompatDC
{
public:
	CCompatDC() : m_painter(nullptr), m_ownsPainter(false), m_hWnd(nullptr), m_hDC(nullptr) {}
	virtual ~CCompatDC() { DetachPainter(); }

	// ── construction ─────────────────────────────────────────────
	BOOL CreateCompatibleDC(CCompatDC* pDC)
	{
		// For off-screen compatible DCs, we use a QImage-based painter
		if (m_ownsPainter) { delete m_painter; m_painter = nullptr; }
		QImage* img = new QImage(1, 1, QImage::Format_ARGB32);
		m_painter = new QPainter(img);
		m_ownsPainter = true;
		m_image = img;
		return TRUE;
	}

	BOOL CreateDC(const char* lpszDriverName, const char* lpszDeviceName,
	              const char* lpszOutput, const void* lpInitData)
	{
		// Printer or display DC creation — stub for non-printing cases
		return TRUE;
	}

	BOOL Attach(HDC hDC) { m_hDC = hDC; return TRUE; }
	HDC  Detach() { HDC h = m_hDC; m_hDC = nullptr; return h; }
	void DeleteDC() { DetachPainter(); m_hDC = nullptr; }

	// ── painting operations ──────────────────────────────────────
	void FillSolidRect(int x, int y, int cx, int cy, COLORREF clr)
	{
		QColor c(GetRValue(clr), GetGValue(clr), GetBValue(clr));
		if (m_painter) m_painter->fillRect(x, y, cx, cy, c);
	}
	void FillSolidRect(const RECT* lpRect, COLORREF clr)
	{
		FillSolidRect(lpRect->left, lpRect->top,
			lpRect->right - lpRect->left, lpRect->bottom - lpRect->top, clr);
	}

	void FillRect(const RECT* lpRect, CBrush* pBrush)
	{
		if (m_painter && pBrush)
		{
			m_painter->fillRect(lpRect->left, lpRect->top,
				lpRect->right - lpRect->left, lpRect->bottom - lpRect->top,
				pBrush->GetBrush());
		}
	}

	void Draw3dRect(int x, int y, int cx, int cy, COLORREF clrTopLeft, COLORREF clrBottomRight)
	{
		if (!m_painter) return;
		QColor tl(GetRValue(clrTopLeft), GetGValue(clrTopLeft), GetBValue(clrTopLeft));
		QColor br(GetRValue(clrBottomRight), GetGValue(clrBottomRight), GetBValue(clrBottomRight));
		m_painter->setPen(QPen(tl));
		m_painter->drawLine(x, y, x + cx - 1, y);
		m_painter->drawLine(x, y, x, y + cy - 1);
		m_painter->setPen(QPen(br));
		m_painter->drawLine(x, y + cy - 1, x + cx - 1, y + cy - 1);
		m_painter->drawLine(x + cx - 1, y, x + cx - 1, y + cy - 1);
	}
	void Draw3dRect(const RECT* lpRect, COLORREF clrTopLeft, COLORREF clrBottomRight)
	{
		Draw3dRect(lpRect->left, lpRect->top,
			lpRect->right - lpRect->left, lpRect->bottom - lpRect->top,
			clrTopLeft, clrBottomRight);
	}

	void MoveTo(int x, int y) { m_penPos = QPoint(x, y); }
	void MoveTo(POINT point) { MoveTo(point.x, point.y); }
	CPoint GetCurrentPosition() const { return CPoint(m_penPos.x(), m_penPos.y()); }

	BOOL LineTo(int x, int y)
	{
		if (m_painter) m_painter->drawLine(m_penPos, QPoint(x, y));
		m_penPos = QPoint(x, y);
		return TRUE;
	}
	BOOL LineTo(POINT point) { return LineTo(point.x, point.y); }

	BOOL Rectangle(int x1, int y1, int x2, int y2)
	{
		if (m_painter) m_painter->drawRect(x1, y1, x2 - x1, y2 - y1);
		return TRUE;
	}
	BOOL Rectangle(const RECT* lpRect)
	{
		return Rectangle(lpRect->left, lpRect->top, lpRect->right, lpRect->bottom);
	}

	BOOL Ellipse(int x1, int y1, int x2, int y2)
	{
		if (m_painter) m_painter->drawEllipse(x1, y1, x2 - x1, y2 - y1);
		return TRUE;
	}
	BOOL Ellipse(const RECT* lpRect)
	{
		return Ellipse(lpRect->left, lpRect->top, lpRect->right, lpRect->bottom);
	}

	BOOL RoundRect(int x1, int y1, int x2, int y2, int x3, int y3)
	{
		if (m_painter) m_painter->drawRoundedRect(x1, y1, x2 - x1, y2 - y1, (qreal)x3, (qreal)y3);
		return TRUE;
	}
	BOOL RoundRect(const RECT* lpRect, POINT point)
	{
		return RoundRect(lpRect->left, lpRect->top, lpRect->right, lpRect->bottom, point.x, point.y);
	}

	BOOL Polygon(const POINT* lpPoints, int nCount)
	{
		if (!m_painter || !lpPoints || nCount < 2) return FALSE;
		QPolygon polygon;
		for (int i = 0; i < nCount; ++i)
			polygon << QPoint(lpPoints[i].x, lpPoints[i].y);
		m_painter->drawPolygon(polygon);
		return TRUE;
	}

	BOOL Polyline(const POINT* lpPoints, int nCount)
	{
		if (!m_painter || !lpPoints || nCount < 2) return FALSE;
		QPolygon polyline;
		for (int i = 0; i < nCount; ++i)
			polyline << QPoint(lpPoints[i].x, lpPoints[i].y);
		m_painter->drawPolyline(polyline);
		return TRUE;
	}

	BOOL PolyBezier(const POINT* lpPoints, int nCount)
	{
		if (!m_painter || !lpPoints || nCount < 4) return FALSE;
		QPainterPath path;
		path.moveTo(lpPoints[0].x, lpPoints[0].y);
		for (int i = 1; i + 2 < nCount; i += 3)
			path.cubicTo(lpPoints[i].x, lpPoints[i].y,
				lpPoints[i + 1].x, lpPoints[i + 1].y,
				lpPoints[i + 2].x, lpPoints[i + 2].y);
		m_painter->drawPath(path);
		return TRUE;
	}

	BOOL Arc(int x1, int y1, int x2, int y2, int x3, int y3, int x4, int y4)
	{
		if (!m_painter) return FALSE;
		m_painter->drawArc(x1, y1, x2 - x1, y2 - y1, 0, 0); // simplified
		return TRUE;
	}

	BOOL Pie(int x1, int y1, int x2, int y2, int x3, int y3, int x4, int y4)
	{
		if (!m_painter) return FALSE;
		m_painter->drawPie(x1, y1, x2 - x1, y2 - y1, 0, 0); // simplified
		return TRUE;
	}

	void DrawFocusRect(const RECT* lpRect)
	{
		if (m_painter)
		{
			QPen pen(Qt::DotLine);
			pen.setColor(Qt::black);
			m_painter->setPen(pen);
			m_painter->drawRect(lpRect->left, lpRect->top,
				lpRect->right - lpRect->left, lpRect->bottom - lpRect->top);
		}
	}

	BOOL DrawIcon(int x, int y, HICON hIcon) { return DrawIcon(CPoint(x, y), hIcon); }
	BOOL DrawIcon(POINT point, HICON hIcon)
	{
		if (m_painter && hIcon)
		{
			QPixmap pixmap = qt_pixmapFromWinHICON(hIcon);
			m_painter->drawPixmap(point.x, point.y, pixmap);
		}
		return TRUE;
	}

	int DrawText(const char* lpszString, int nCount, const RECT* lpRect, UINT nFormat)
	{
		if (!m_painter || !lpszString || !lpRect) return 0;
		QString text = (nCount > 0) ? QString::fromLatin1(lpszString, nCount) : QString::fromLatin1(lpszString);
		int flags = 0;
		if (nFormat & DT_LEFT)       flags |= Qt::AlignLeft;
		if (nFormat & DT_CENTER)     flags |= Qt::AlignHCenter;
		if (nFormat & DT_RIGHT)      flags |= Qt::AlignRight;
		if (nFormat & DT_VCENTER)    flags |= Qt::AlignVCenter;
		if (nFormat & DT_BOTTOM)     flags |= Qt::AlignBottom;
		if (nFormat & DT_SINGLELINE) { /* Qt draws single line by default */ }
		if (nFormat & DT_WORDBREAK)  flags |= Qt::TextWordWrap;
		m_painter->drawText(QRect(lpRect->left, lpRect->top,
			lpRect->right - lpRect->left, lpRect->bottom - lpRect->top), flags, text);
		return 1;
	}

	BOOL TextOut(int x, int y, const char* lpszString, int nCount = -1)
	{
		if (!m_painter || !lpszString) return FALSE;
		QString text = (nCount > 0) ? QString::fromLatin1(lpszString, nCount) : QString::fromLatin1(lpszString);
		m_painter->drawText(x, y, text);
		return TRUE;
	}

	// ── bitmap operations ────────────────────────────────────────
	BOOL BitBlt(int x, int y, int nWidth, int nHeight, CCompatDC* pSrcDC,
	            int xSrc, int ySrc, DWORD dwRop)
	{
		if (!m_painter || !pSrcDC) return FALSE;
		const QPixmap* srcImage = pSrcDC->GetPixmap();
		if (srcImage)
			m_painter->drawPixmap(x, y, nWidth, nHeight, *srcImage, xSrc, ySrc, nWidth, nHeight);
		return TRUE;
	}

	BOOL StretchBlt(int x, int y, int nWidth, int nHeight, CCompatDC* pSrcDC,
	                int xSrc, int ySrc, int nSrcWidth, int nSrcHeight, DWORD dwRop)
	{
		if (!m_painter || !pSrcDC) return FALSE;
		const QPixmap* srcImage = pSrcDC->GetPixmap();
		if (srcImage)
			m_painter->drawPixmap(x, y, nWidth, nHeight, *srcImage, xSrc, ySrc, nSrcWidth, nSrcHeight);
		return TRUE;
	}

	int SetStretchBltMode(int nStretchMode) { return COLORONCOLOR; }
	BOOL PatBlt(int x, int y, int nWidth, int nHeight, DWORD dwRop) { return TRUE; }

	// ── GDI object selection ─────────────────────────────────────
	CGdiObject* SelectObject(CGdiObject* pObject)
	{
		if (!pObject || !m_painter) return nullptr;
		CGdiObject* pOld = m_pCurrentObject;
		m_pCurrentObject = pObject;

		if (CPen* pPen = dynamic_cast<CPen*>(pObject))
			m_painter->setPen(pPen->GetPen());
		else if (CBrush* pBrush = dynamic_cast<CBrush*>(pObject))
			m_painter->setBrush(pBrush->GetBrush());
		else if (CFont* pFont = dynamic_cast<CFont*>(pObject))
			m_painter->setFont(pFont->GetFont());

		return pOld;
	}

	CGdiObject* SelectStockObject(int nIndex)
	{
		m_stockPen = QPen(Qt::black);
		m_stockBrush = QBrush(Qt::NoBrush);
		if (m_painter)
		{
			m_painter->setPen(m_stockPen);
			m_painter->setBrush(m_stockBrush);
		}
		return nullptr;
	}

	// ── color and mode settings ──────────────────────────────────
	COLORREF SetTextColor(COLORREF crColor)
	{
		if (m_painter)
		{
			QPen pen = m_painter->pen();
			pen.setColor(QColor(GetRValue(crColor), GetGValue(crColor), GetBValue(crColor)));
			m_painter->setPen(pen);
		}
		return crColor;
	}

	COLORREF SetBkColor(COLORREF crColor)
	{
		if (m_painter)
			m_painter->setBackground(QColor(GetRValue(crColor), GetGValue(crColor), GetBValue(crColor)));
		return crColor;
	}

	int SetBkMode(int nBkMode)
	{
		if (m_painter)
			m_painter->setBackgroundMode((nBkMode == TRANSPARENT) ? Qt::TransparentMode : Qt::OpaqueMode);
		return OPAQUE;
	}

	int SetROP2(int nDrawMode) { return R2_COPYPEN; }

	COLORREF GetPixel(int x, int y) const
	{
		if (m_image) { QColor c = m_image->pixelColor(x, y); return RGB(c.red(), c.green(), c.blue()); }
		return 0;
	}
	COLORREF SetPixel(int x, int y, COLORREF crColor)
	{
		if (m_image) { m_image->setPixelColor(x, y, QColor(GetRValue(crColor), GetGValue(crColor), GetBValue(crColor))); }
		return crColor;
	}
	COLORREF SetPixelV(int x, int y, COLORREF crColor) { return SetPixel(x, y, crColor); }

	// ── coordinate mapping ───────────────────────────────────────
	BOOL LPtoDP(LPPOINT lpPoints, int nCount = 1) { return TRUE; } // Qt handles this internally
	BOOL DPtoLP(LPPOINT lpPoints, int nCount = 1) { return TRUE; }
	int  SetMapMode(int nMapMode) { return MM_TEXT; }
	CSize SetWindowExt(int cx, int cy) { return CSize(0, 0); }
	CSize SetViewportExt(int cx, int cy) { return CSize(0, 0); }
	CPoint SetViewportOrg(int x, int y) { return CPoint(0, 0); }
	CPoint OffsetViewportOrg(int nWidth, int nHeight) { return CPoint(0, 0); }
	CPoint SetWindowOrg(int x, int y) { return CPoint(0, 0); }

	// ── info / state ─────────────────────────────────────────────
	HDC  GetSafeHdc() const { return m_hDC; }
	int  GetClipBox(LPRECT lpRect) const { lpRect->left = lpRect->top = lpRect->right = lpRect->bottom = 0; return NULLREGION; }
	CSize GetTextExtent(const char* lpszString, int nCount = -1) const
	{
		if (!m_painter || !lpszString) return CSize(0, 0);
		QString text = (nCount > 0) ? QString::fromLatin1(lpszString, nCount) : QString::fromLatin1(lpszString);
		QRect r = m_painter->fontMetrics().boundingRect(text);
		return CSize(r.width(), r.height());
	}
	int  SaveDC() { if (m_painter) m_painter->save(); return 0; }
	BOOL RestoreDC(int nSavedDC) { if (m_painter) m_painter->restore(); return TRUE; }
	BOOL IsPrinting() const { return FALSE; }
	CWnd* GetWindow() const { return nullptr; }

	// ── Qt accessors ─────────────────────────────────────────────
	QPainter* GetPainter() { return m_painter; }
	const QPixmap* GetPixmap() const { return m_pixmap; }

protected:
	QPainter* m_painter;
	bool      m_ownsPainter;
	HWND      m_hWnd;
	HDC       m_hDC;
	QPixmap*  m_pixmap = nullptr;
	QImage*   m_image = nullptr;
	QPoint    m_penPos;
	CGdiObject* m_pCurrentObject = nullptr;

	// Stock objects for selection
	QPen   m_stockPen;
	QBrush m_stockBrush;

	void DetachPainter()
	{
		if (m_ownsPainter && m_painter)
		{
			m_painter->end();
			delete m_painter;
			m_painter = nullptr;
			m_ownsPainter = false;
		}
		delete m_image; m_image = nullptr;
		delete m_pixmap; m_pixmap = nullptr;
	}
};

// ─── CPaintDC ─────────────────────────────────────────────────────
// MFC-compatible CPaintDC for WM_PAINT handlers.
// QPainter on a QWidget — single-argument constructor for OnPaint use.
class CPaintDC : public CCompatDC
{
public:
	CPaintDC(QWidget* pWnd)
	{
		if (pWnd)
		{
			m_painter = new QPainter(pWnd);
			m_ownsPainter = true;
			m_hWnd = (HWND)pWnd->winId();
		}
	}
	CPaintDC(CWnd* pWnd) // MFC CWnd version — for transition period
	{
		// To be implemented when CWnd is available — uses HWND from CWnd::GetSafeHwnd()
		// For now: stub
	}
};

// ─── CClientDC ────────────────────────────────────────────────────
// MFC-compatible CClientDC for obtaining a DC to a window's client area.
class CClientDC : public CCompatDC
{
public:
	CClientDC(QWidget* pWnd)
	{
		if (pWnd)
		{
			m_painter = new QPainter(pWnd);
			m_ownsPainter = true;
			m_hWnd = (HWND)pWnd->winId();
		}
	}
	CClientDC(CWnd* pWnd) // MFC CWnd version — for transition period
	{
		// Stub during transition
	}
};

// ─── Type aliases for transition ──────────────────────────────────
// In non-MFC builds, map MFC type names to our compat classes.
// When MFC headers are included (via CryAtlMfc.h), these are not defined.
#ifndef _AFX
	using CDC       = CCompatDC;
	// CPaintDC and CClientDC are class names, not aliases, to allow two-phase construction
#endif
#endif // !_AFX
