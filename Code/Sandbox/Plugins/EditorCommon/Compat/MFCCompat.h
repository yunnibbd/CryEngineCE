// MFC Compatibility Layer — Supplement (include AFTER CryAtlMfc.h)
#pragma once

// CStringCompat — CryString-backed alternative to MFC CString
#include "Compat/MFCStringCompat.h"

// GDI and geometry stubs (available when MFC types are not)
// (Included for forward compatibility — not used when real MFC is present)
#include "Compat/MFCGeometryCompat.h"
#include "Compat/MFCGdiCompat.h"

// CString override
#ifdef EDITOR_NO_MFC
	#undef CString
	using CString = CStringCompat;
#endif

// Message map stubs
#define DECLARE_MESSAGE_MAP()
#define BEGIN_MESSAGE_MAP(a,b)
#define END_MESSAGE_MAP()
#define ON_WM_PAINT()
#define ON_WM_SIZE()
#define ON_WM_CREATE()
#define ON_WM_DESTROY()
#define ON_WM_LBUTTONDOWN()
#define ON_WM_LBUTTONUP()
#define ON_WM_MOUSEMOVE()
#define ON_COMMAND(id,fn)
#define ON_BN_CLICKED(id,fn)
#define afx_msg
