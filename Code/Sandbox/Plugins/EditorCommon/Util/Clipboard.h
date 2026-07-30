// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "EditorCommonAPI.h"

#include <CryString/CryString.h>
#include <CrySystem/XML/IXml.h>

class CImageEx;

/** Use this class to put and get editor data from the system clipboard. */
class EDITOR_COMMON_API CClipboard
{
public:
	//! Put an XML node into the clipboard.
	void       Put(XmlNodeRef& node, const string& title = "");
	//! Get an XML node from the clipboard.
	XmlNodeRef Get() const;

	//! Put UTF-8 text into the system clipboard.
	void   PutString(const string& text, const string& title = "");
	//! Get UTF-8 text from the system clipboard.
	string GetString() const;

	//! Return the name of what was last put into the clipboard by the editor.
	string GetTitle() const;

	//! Put an image into the system clipboard.
	void PutImage(const CImageEx& img);

	//! Get an image from the system clipboard.
	bool GetImage(CImageEx& img);

	//! Return true if the clipboard contains no text.
	bool IsEmpty() const;

private:
	static XmlNodeRef m_node;
	static string     m_title;
};
