// Copyright 2017-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

EQuestionResult CryMessageBoxImpl(const char* szText, const char* szCaption, EMessageBox type)
{
	CFStringRef strText = CFStringCreateWithCString(nullptr, szText ? szText : "", kCFStringEncodingUTF8);
	CFStringRef strCaption = CFStringCreateWithCString(nullptr, szCaption ? szCaption : "", kCFStringEncodingUTF8);

	CFOptionFlags kResult = 0;
	const SInt32 result = CFUserNotificationDisplayAlert(
		0,                                 // no timeout
		kCFUserNotificationNoteAlertLevel, //change it depending message_type flags ( MB_ICONASTERISK.... etc.)
		NULL,                              //icon url, use default, you can change it depending message_type flags
		NULL,                              //not used
		NULL,                              //localization of strings
		strCaption,                        // header text
		strText,                           // message text
		NULL,                              //default "ok" text in button
		CFSTR("Cancel"),                   //alternate button title
		NULL,                              //other button title, null--> no other button
		&kResult                           //response flags
	);

	if (strCaption)
		CFRelease(strCaption);
	if (strText)
		CFRelease(strText);
	if (result != 0)
		return eQR_None;

	if (kResult == kCFUserNotificationDefaultResponse)
		return eQR_Yes;
	else
		return eQR_Cancel;
}
