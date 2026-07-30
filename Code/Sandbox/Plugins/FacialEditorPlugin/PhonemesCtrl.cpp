// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "PhonemesCtrl.h"
#include "IUndoManager.h"
#include "IUndoObject.h"

#include <CryAnimation/IFacialAnimation.h>
#include <CryAnimation/ICryAnimation.h>
#include <QAction>
#include <QCursor>
#include <QLinearGradient>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QResizeEvent>

#define MIN_TIME_EPSILON 0.01f

class CUndoPhonemeChange : public IUndoObject
{
public:
	CUndoPhonemeChange(IPhonemeUndoContext* pContext)
		: m_pContext(pContext)
	{
		if (m_pContext)
			m_pContext->GetPhonemes(m_undo);
	}

	// IUndoObject
	virtual const char* GetDescription()
	{
		return "PhonemeCtrl";
	}

	virtual void Undo(bool bUndo)
	{
		if (bUndo && m_pContext)
			m_pContext->GetPhonemes(m_redo);
		if (m_pContext)
			m_pContext->SetPhonemes(m_undo);
		if (m_pContext && bUndo)
			m_pContext->OnPhonemeChangesUnOrRedone();
	}

	virtual void Redo()
	{
		if (m_pContext)
			m_pContext->SetPhonemes(m_redo);
		if (m_pContext)
			m_pContext->OnPhonemeChangesUnOrRedone();
	}

private:
	IPhonemeUndoContext*                             m_pContext;
	std::vector<std::vector<CPhonemesCtrl::Phoneme>> m_undo;
	std::vector<std::vector<CPhonemesCtrl::Phoneme>> m_redo;
};

//////////////////////////////////////////////////////////////////////////
CPhonemesCtrl::CPhonemesCtrl(QWidget* parent)
	: QWidget(parent)
{
	setFocusPolicy(Qt::StrongFocus);
	setMouseTracking(true);
	setAttribute(Qt::WA_OpaquePaintEvent);

	m_editMode = NothingMode;

	m_nHitPhoneme = -1;
	m_nHitSentence = -1;

	m_fZoom = 1;
	m_fOrigin = 0;

	ClearSelection();

	m_fTimeMarker = -10;
}

CPhonemesCtrl::~CPhonemesCtrl()
{
}

void CPhonemesCtrl::SetNotifyCallback(std::function<void(int)> callback)
{
	m_notifyCallback = std::move(callback);
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::resizeEvent(QResizeEvent* event)
{
	QWidget::resizeEvent(event);
	m_rcClient = rect();
	m_rcPhonemes = m_rcClient;
	m_rcWords = m_rcClient;

	const int wordBottom = m_rcClient.top() + m_rcClient.height() / 2;
	m_rcWords.setBottom(wordBottom);
	m_rcPhonemes.setTop(wordBottom);
}

//////////////////////////////////////////////////////////////////////////
int CPhonemesCtrl::TimeToClient(int time)
{
	return floor((time - m_fOrigin) * m_fZoom + 0.5f) + m_rcPhonemes.left();
}

//////////////////////////////////////////////////////////////////////////
int CPhonemesCtrl::ClientToTime(int x)
{
	return ((x - m_rcPhonemes.left()) / m_fZoom + m_fOrigin);
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::paintEvent(QPaintEvent* event)
{
	QPainter painter(this);
	painter.setClipRegion(event->region());

	QLinearGradient background(m_rcClient.topLeft(), m_rcClient.bottomLeft());
	background.setColorAt(0.0, QColor(160, 160, 160));
	background.setColorAt(1.0, QColor(110, 110, 110));
	painter.fillRect(m_rcClient, background);
	painter.setPen(Qt::white);
	painter.drawLine(m_rcWords.left(), m_rcWords.bottom(), m_rcWords.right(), m_rcWords.bottom());

	DrawWords(painter);
	DrawPhonemes(painter);
	DrawTimeMarker(painter);
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::DrawPhonemes(QPainter& painter)
{
	const QRect rcClip = painter.clipBoundingRect().toAlignedRect();
	painter.setPen(Qt::white);

	for (int sentenceIndex = 0, sentenceCount = m_sentences.size(); sentenceIndex < sentenceCount; ++sentenceIndex)
	{
		for (int i = 0; i < (int)m_sentences[sentenceIndex].phonemes.size(); i++)
		{
			Phoneme& ph = GetPhoneme(sentenceIndex, i);

			int x = TimeToClient(ph.time0 + m_sentences[sentenceIndex].startTime * 1000.0f);
			int x1 = TimeToClient(ph.time1 + m_sentences[sentenceIndex].startTime * 1000.0f);

			if (x1 < rcClip.left() - 2)
				continue;
			if (x > rcClip.right() + 2)
				break;

			QColor col(0, 100, 200);
			if (ph.bActive)
				col = QColor(200, 100, 0);

			QRect rc(QPoint(x, m_rcPhonemes.top()), QPoint(x1, m_rcPhonemes.bottom()));
			painter.setBrush(col);
			painter.drawRect(rc);

			if (ph.intensity < 0.99f)
			{
				QColor intensityColor(0, 100, 230);
				if (ph.bActive)
					intensityColor = QColor(200, 100, 30);
				const int h = ph.intensity * m_rcPhonemes.height();
				const QRect intensityRect(QPoint(x + 1, m_rcPhonemes.bottom() - h), QPoint(x1, m_rcPhonemes.bottom() - 1));
				painter.fillRect(intensityRect, intensityColor);
			}

			painter.setPen(Qt::white);
			painter.drawText(rc, Qt::AlignCenter, QString::fromLatin1(ph.sPhoneme));
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::DrawWords(QPainter& painter)
{
	const QRect rcClip = painter.clipBoundingRect().toAlignedRect();
	painter.setPen(Qt::white);

	for (int sentenceIndex = 0, sentenceCount = m_sentences.size(); sentenceIndex < sentenceCount; ++sentenceIndex)
	{
		for (int i = 0; i < (int)m_sentences[sentenceIndex].words.size(); i++)
		{
			Word& w = GetWord(sentenceIndex, i);

			int x = TimeToClient(w.time0 + m_sentences[sentenceIndex].startTime * 1000.0f);
			int x1 = TimeToClient(w.time1 + m_sentences[sentenceIndex].startTime * 1000.0f);

			if (x1 < rcClip.left() - 2)
				continue;
			if (x > rcClip.right() + 2)
				break;

			QColor col(0, 100, 200);
			if (w.bActive)
				col = QColor(200, 100, 0);

			const QRect rc(QPoint(x, m_rcWords.top()), QPoint(x1, m_rcWords.bottom()));
			painter.setBrush(col);
			painter.drawRect(rc);
			painter.drawText(rc, Qt::AlignCenter, w.text);
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::DrawTimeMarker(QPainter& painter)
{
	painter.setPen(QColor(255, 0, 255));
	int x = TimeToClient(m_fTimeMarker);
	if (x >= m_rcPhonemes.left() && x <= m_rcPhonemes.right())
		painter.drawLine(x, m_rcClient.top() + 1, x, m_rcClient.bottom() - 1);
}

#define MENU_CMD_INSERT 1
#define MENU_CMD_DELETE 2
#define MENU_CMD_RENAME 3
#define MENU_CMD_CLEAR  4
#define MENU_CMD_BAKE   5

//////////////////////////////////////////////////////////////////////////
static const int nInsertPhonemeId = 1000;
static const int nRenamePhonemeId = 2000;

void CPhonemesCtrl::mousePressEvent(QMouseEvent* event)
{
	if (event->button() == Qt::RightButton)
	{
		setFocus();
		ShowContextMenu(event->pos());
		event->accept();
		return;
	}
	if (event->button() != Qt::LeftButton)
	{
		QWidget::mousePressEvent(event);
		return;
	}

	setFocus();
	m_LButtonDown = event->pos();
	HitTest(m_LButtonDown);

	switch (m_hitCode)
	{
	case HIT_PHONEME:
	case HIT_EDGE_LEFT:
	case HIT_EDGE_RIGHT:
		StartTracking();
		break;
	case HIT_NOTHING:
		ClearSelection();
		break;
	}
	update();
	event->accept();
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::ShowContextMenu(QPoint point)
{
	QMenu menu(this);
	QMenu* addPhonemesMenu = menu.addMenu(tr("Insert"));
	AddPhonemes(*addPhonemesMenu, nInsertPhonemeId);
	connect(addPhonemesMenu, &QMenu::hovered, this, [this](QAction* action) { PreviewMenuItem(action->data().toInt()); });

	const std::pair<int, int> phonemeId = PhonemeFromTime(ClientToTime(point.x()));
	QMenu* renamePhonemesMenu = nullptr;

	if (m_sentences.empty())
		menu.removeAction(addPhonemesMenu->menuAction());
	if (phonemeId.first >= 0 && phonemeId.second >= 0)
	{
		const char* sPhoneme = GetPhoneme(phonemeId.first, phonemeId.second).sPhoneme;
		renamePhonemesMenu = menu.addMenu(tr("Change %1").arg(QString::fromLatin1(sPhoneme)));
		AddPhonemes(*renamePhonemesMenu, nRenamePhonemeId);
		connect(renamePhonemesMenu, &QMenu::hovered, this, [this](QAction* action) { PreviewMenuItem(action->data().toInt()); });
		menu.addSeparator();
		QAction* deleteAction = menu.addAction(tr("Delete %1").arg(QString::fromLatin1(sPhoneme)));
		deleteAction->setData(MENU_CMD_DELETE);
	}
	QAction* clearAction = menu.addAction(tr("Clear All"));
	clearAction->setData(MENU_CMD_CLEAR);
	if (!m_sentences.empty())
	{
		QAction* bakeAction = menu.addAction(tr("Bake Lipsynch Curves"));
		bakeAction->setData(MENU_CMD_BAKE);
	}

	// Set the vertex morph drag to 0 temporarily (hack to get the mouseover preview to work, since we dont update the preview in real-time).
	ICVar* pVar = GetISystem()->GetIConsole()->GetCVar("ca_lipsync_vertex_drag");
	const float old_vertex_drag = (pVar ? pVar->GetFVal() : 0.0f);
	if (pVar)
		pVar->Set(1000.0f);
	QAction* selectedAction = menu.exec(mapToGlobal(point));
	if (pVar)
		pVar->Set(old_vertex_drag);

	const int cmd = selectedAction ? selectedAction->data().toInt() : 0;
	switch (cmd)
	{
	case MENU_CMD_DELETE:
		RemovePhoneme(phonemeId.first, phonemeId.second);
		break;
	case MENU_CMD_CLEAR:
		ClearAllPhonemes();
		break;
	case MENU_CMD_BAKE:
		BakeLipsynchCurves();
		break;
	}
	if (cmd >= nInsertPhonemeId && cmd < nInsertPhonemeId + 1000)
	{
		int id = cmd - nInsertPhonemeId;
		InsertPhoneme(point, id);
	}
	if (cmd >= nRenamePhonemeId && cmd < nRenamePhonemeId + 1000)
	{
		int id = cmd - nRenamePhonemeId;
		RenamePhoneme(phonemeId.first, phonemeId.second, id);
	}
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::PreviewMenuItem(int itemId)
{
	int phonemeId = -1;
	if (itemId >= nInsertPhonemeId && itemId < nInsertPhonemeId + 1000)
		phonemeId = itemId - nInsertPhonemeId;
	else if (itemId >= nRenamePhonemeId && itemId < nRenamePhonemeId + 1000)
		phonemeId = itemId - nRenamePhonemeId;

	IPhonemeLibrary* pPhonemeLib = GetPhonemeLib();
	bool foundPhonemeInfo = pPhonemeLib && phonemeId >= 0 && phonemeId < pPhonemeLib->GetPhonemeCount();
	SPhonemeInfo phonemeInfo;
	foundPhonemeInfo = foundPhonemeInfo && pPhonemeLib->GetPhonemeInfo(phonemeId, phonemeInfo);
	m_mouseOverPhoneme = (foundPhonemeInfo && phonemeInfo.ASCII ? phonemeInfo.ASCII : "");
	SendNotifyEvent(PHONEMECTRLN_PREVIEW);
}

//////////////////////////////////////////////////////////////////////////
IPhonemeLibrary* CPhonemesCtrl::GetPhonemeLib()
{
	IPhonemeLibrary* pPhonemeLib = GetISystem()->GetIAnimationSystem()->GetIFacialAnimation()->GetPhonemeLibrary();
	return pPhonemeLib;
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::AddWord(int sentenceIndex, const Word& w)
{
	m_sentences[sentenceIndex].words.push_back(w);
	update();
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::AddPhonemes(QMenu& menu, int nBaseId)
{
	IPhonemeLibrary* pPhonemeLib = GetPhonemeLib();
	if (!pPhonemeLib)
		return;

	for (int i = 0; i < pPhonemeLib->GetPhonemeCount(); i++)
	{
		SPhonemeInfo phonemeInfo;
		if (!pPhonemeLib->GetPhonemeInfo(i, phonemeInfo))
			continue;

		QAction* action = menu.addAction(QStringLiteral("%1\t- %2")
		                                  .arg(QString::fromUtf8(phonemeInfo.ASCII), QString::fromUtf8(phonemeInfo.description)));
		action->setData(nBaseId + i);
	}
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::mouseDoubleClickEvent(QMouseEvent* event)
{
	if (event->button() == Qt::LeftButton)
	{
		event->accept();
		return;
	}
	QWidget::mouseDoubleClickEvent(event);
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::mouseMoveEvent(QMouseEvent* event)
{
	const QPoint point = event->pos();
	if (m_editMode == TrackingMode && QWidget::mouseGrabber() != this)
		StopTracking();

	std::pair<int, int> overPhoneme(-1, -1);

	switch (m_editMode)
	{
	case TrackingMode:
		TrackPoint(point);
		break;
	case NothingMode:
		{
			// Preview this phoneme.
			overPhoneme = PhonemeFromTime(ClientToTime(point.x()));
			switch (HitTest(point))
			{
			case HIT_EDGE_LEFT:
			case HIT_EDGE_RIGHT:
				setCursor(Qt::SizeHorCursor);
				break;
			case HIT_PHONEME:
				setCursor(Qt::OpenHandCursor);
				break;
			default:
				unsetCursor();
				break;
			}
		}
		break;
	}

	const char* phonemeString = "";
	if (overPhoneme.first >= 0 && overPhoneme.second >= 0)
		phonemeString = GetPhoneme(overPhoneme.first, overPhoneme.second).sPhoneme;
	if (stricmp(phonemeString, m_mouseOverPhoneme.c_str()) != 0)
	{
		m_mouseOverPhoneme = phonemeString;
		SendNotifyEvent(PHONEMECTRLN_PREVIEW);
	}

	event->accept();
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::mouseReleaseEvent(QMouseEvent* event)
{
	if (event->button() == Qt::LeftButton && m_editMode == TrackingMode)
		StopTracking();
	QWidget::mouseReleaseEvent(event);
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::leaveEvent(QEvent* event)
{
	unsetCursor();
	if (!m_mouseOverPhoneme.empty())
	{
		m_mouseOverPhoneme.clear();
		SendNotifyEvent(PHONEMECTRLN_PREVIEW);
	}
	QWidget::leaveEvent(event);
}

//////////////////////////////////////////////////////////////////////////////
CPhonemesCtrl::EHitCode CPhonemesCtrl::HitTest(QPoint point)
{
	int time = ClientToTime(point.x());
	int time0 = ClientToTime(point.x() - 2);
	int time1 = ClientToTime(point.x() + 2);

	m_hitCode = HIT_NOTHING;
	m_nHitSentence = -1;
	m_nHitPhoneme = -1;

	for (int sentenceIndex = 0, sentenceCount = m_sentences.size(); sentenceIndex < sentenceCount; ++sentenceIndex)
	{
		int i;
		int num = GetPhonemeCount(sentenceIndex);
		for (i = 0; i < num; i++)
		{
			Phoneme& ph = GetPhoneme(sentenceIndex, i);
			if (time0 <= ph.time0 + m_sentences[sentenceIndex].startTime * 1000.0f && time1 >= ph.time0 + m_sentences[sentenceIndex].startTime * 1000.0f)
			{
				m_nHitSentence = sentenceIndex;
				m_nHitPhoneme = i;
				m_hitCode = HIT_EDGE_LEFT;
				return m_hitCode;
			}
		}
		for (i = 0; i < num; i++)
		{
			Phoneme& ph = GetPhoneme(sentenceIndex, i);
			if (time0 <= ph.time1 + m_sentences[sentenceIndex].startTime * 1000.0f && time1 >= ph.time1 + m_sentences[sentenceIndex].startTime * 1000.0f)
			{
				m_nHitSentence = sentenceIndex;
				m_nHitPhoneme = i;
				m_hitCode = HIT_EDGE_RIGHT;
				return m_hitCode;
			}
		}
		for (i = 0; i < num; i++)
		{
			Phoneme& ph = GetPhoneme(sentenceIndex, i);
			if (time >= ph.time0 + m_sentences[sentenceIndex].startTime * 1000.0f && time <= ph.time1 + m_sentences[sentenceIndex].startTime * 1000.0f)
			{
				m_nHitSentence = sentenceIndex;
				m_nHitPhoneme = i;
				m_hitCode = HIT_PHONEME;
				return m_hitCode;
			}
		}
	}

	return m_hitCode;
}

///////////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::StartTracking()
{
	m_editMode = TrackingMode;
	grabMouse();

	GetIEditor()->GetIUndoManager()->Begin();
	StoreUndo();
	SendNotifyEvent(PHONEMECTRLN_BEFORE_CHANGE);
	setCursor(Qt::SizeHorCursor);
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::SetPhonemeTime(int sentenceIndex, int index, int t0, int t1)
{
	if (index < 0 || index >= GetPhonemeCount(sentenceIndex))
		return;

	Phoneme* pPrev = 0;
	Phoneme* pNext = 0;
	if (index > 0)
		pPrev = &GetPhoneme(sentenceIndex, index - 1);
	if (index < GetPhonemeCount(sentenceIndex) - 1)
		pNext = &GetPhoneme(sentenceIndex, index + 1);

	if (pPrev && (pPrev->time1 > t0 || pPrev->time1 == GetPhoneme(sentenceIndex, index).time0))
		pPrev->time1 = t0;
	if (pNext && (pNext->time0 < t1 || pNext->time0 == GetPhoneme(sentenceIndex, index).time1))
		pNext->time0 = t1;

	GetPhoneme(sentenceIndex, index).time0 = t0;
	GetPhoneme(sentenceIndex, index).time1 = t1;

}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::TrackPoint(QPoint point)
{
	GetIEditor()->GetIUndoManager()->Restore();
	StoreUndo();

	if (point.x() < m_rcPhonemes.left() && point.y() > m_rcPhonemes.right())
		return;

	int nSentenceIndex = m_nHitSentence;
	int nPhoneme = m_nHitPhoneme;

	if (nPhoneme >= 0 && nPhoneme < GetPhonemeCount(nSentenceIndex))
	{
		int time0 = GetPhoneme(nSentenceIndex, nPhoneme).time0 + m_sentences[nSentenceIndex].startTime * 1000.0f;
		int time1 = GetPhoneme(nSentenceIndex, nPhoneme).time1 + m_sentences[nSentenceIndex].startTime * 1000.0f;

		int time = ClientToTime(point.x());

		if (m_hitCode == HIT_EDGE_LEFT)
		{
			if (time <= time1)
				SetPhonemeTime(nSentenceIndex, nPhoneme, time - m_sentences[nSentenceIndex].startTime * 1000.0f, time1 - m_sentences[nSentenceIndex].startTime * 1000.0f);
		}
		else if (m_hitCode == HIT_EDGE_RIGHT)
		{
			if (time >= time0)
				SetPhonemeTime(nSentenceIndex, nPhoneme, time0 - m_sentences[nSentenceIndex].startTime * 1000.0f, time - m_sentences[nSentenceIndex].startTime * 1000.0f);
		}
		else if (m_hitCode == HIT_PHONEME)
		{
			int dt = ClientToTime(point.x()) - ClientToTime(m_LButtonDown.x());

			SetPhonemeTime(nSentenceIndex, nPhoneme, time0 + dt - m_sentences[nSentenceIndex].startTime * 1000.0f, time1 + dt - m_sentences[nSentenceIndex].startTime * 1000.0f);
		}

		SendNotifyEvent(PHONEMECTRLN_CHANGE);

		update();
	}
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::StopTracking()
{
	if (m_editMode != TrackingMode)
		return;

	GetIEditor()->GetIUndoManager()->Accept("Phoneme Move");

	if (m_nHitPhoneme >= 0)
	{
		const QPoint point = mapFromGlobal(QCursor::pos());
		const QRect expandedRect = rect().adjusted(-100, -100, 100, 100);
		if (!expandedRect.contains(point))
		{
			//RemovePhoneme(m_nHitPhoneme);
		}
	}

	UpdatePhonemeLengths();
	update();

	m_editMode = NothingMode;
	releaseMouse();
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::RemovePhoneme(int sentenceIndex, int phonemeId)
{
	if (!(sentenceIndex >= 0 && sentenceIndex < GetSentenceCount()))
		return;
	if (!(phonemeId >= 0 && phonemeId < GetPhonemeCount(sentenceIndex)))
		return;

	CUndo undo("Remove Phoneme");
	StoreUndo();

	SendNotifyEvent(PHONEMECTRLN_BEFORE_CHANGE);
	m_nHitSentence = -1;
	m_nHitPhoneme = -1;

	// Remove
	m_sentences[sentenceIndex].phonemes.erase(m_sentences[sentenceIndex].phonemes.begin() + phonemeId);

	SendNotifyEvent(PHONEMECTRLN_CHANGE);

	update();
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::BakeLipsynchCurves()
{
	SendNotifyEvent(PHONEMECTRLN_BAKE);
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::ClearAllPhonemes()
{
	SendNotifyEvent(PHONEMECTRLN_CLEAR);
}

inline bool ComparePhonemes(const CPhonemesCtrl::Phoneme& p1, const CPhonemesCtrl::Phoneme& p2)
{
	return p1.time0 < p2.time0;
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::UpdatePhonemeLengths()
{
	for (int sentenceIndex = 0, sentenceCount = m_sentences.size(); sentenceIndex < sentenceCount; ++sentenceIndex)
	{
		std::stable_sort(m_sentences[sentenceIndex].phonemes.begin(), m_sentences[sentenceIndex].phonemes.end(), ComparePhonemes);

		int i;
		for (i = 0; i < m_sentences[sentenceIndex].phonemes.size(); )
		{
			Phoneme& ph = GetPhoneme(sentenceIndex, i);
			if (ph.time0 >= ph.time1)
			{
				m_sentences[sentenceIndex].phonemes.erase(m_sentences[sentenceIndex].phonemes.begin() + i);
			}
			else
				i++;
		}

		for (i = 0; i < m_sentences[sentenceIndex].phonemes.size(); )
		{
			Phoneme& ph = GetPhoneme(sentenceIndex, i);
			if (ph.time0 >= ph.time1)
			{
				m_sentences[sentenceIndex].phonemes.erase(m_sentences[sentenceIndex].phonemes.begin() + i);
			}
			else
				i++;
		}

		// Clip phonemes.
		if (m_sentences[sentenceIndex].phonemes.size() > 1)
		{
			for (i = 0; i < m_sentences[sentenceIndex].phonemes.size() - 1; i++)
			{
				Phoneme& ph = GetPhoneme(sentenceIndex, i);
				Phoneme& phnext = GetPhoneme(sentenceIndex, i + 1);
				if (ph.time1 > phnext.time0)
				{
					ph.time1 = phnext.time0;
				}
			}
		}
	}

	UpdateCurrentActivePhoneme();
	update();
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::AddPhoneme(int sentenceIndex, Phoneme& phoneme)
{
	phoneme.bSelected = false;
	phoneme.bActive = false;
	m_sentences[sentenceIndex].phonemes.push_back(phoneme);
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::InsertPhoneme(QPoint point, int phonemeId)
{
	SPhonemeInfo phonemeInfo;
	IPhonemeLibrary* pPhonemeLib = GetPhonemeLib();
	if (!pPhonemeLib || !pPhonemeLib->GetPhonemeInfo(phonemeId, phonemeInfo))
		return;

	int time = ClientToTime(point.x());

	int sentenceIndex = -1;
	for (int i = 0, sentenceCount = m_sentences.size(); i < sentenceCount; ++i)
	{
		if (time >= m_sentences[i].startTime * 1000.0f && time <= m_sentences[i].endTime * 1000.0f)
			sentenceIndex = i;
	}

	if (sentenceIndex != -1)
	{
		Phoneme phoneme;
		phoneme.bSelected = false;
		phoneme.bActive = false;
		memcpy(phoneme.sPhoneme, phonemeInfo.ASCII, sizeof(phoneme.sPhoneme));

		SendNotifyEvent(PHONEMECTRLN_BEFORE_CHANGE);

		CUndo undo("Insert Phoneme");
		StoreUndo();

		ClearSelection();

		int endTime = time + 100;
		// Find phoneme after this time.
		int i;
		for (i = 0; i < GetPhonemeCount(sentenceIndex); i++)
		{
			Phoneme& ph = GetPhoneme(sentenceIndex, i);
			if (ph.time0 + m_sentences[sentenceIndex].startTime * 1000.0f > time)
			{
				if (endTime - m_sentences[sentenceIndex].startTime * 1000.0f >= ph.time0)
					endTime = ph.time0 - 10 + m_sentences[sentenceIndex].startTime * 1000.0f;
			}
		}

		if (endTime <= time)
			endTime = time + 1;

		phoneme.time0 = time - m_sentences[sentenceIndex].startTime * 1000.0f;
		phoneme.time1 = endTime - m_sentences[sentenceIndex].startTime * 1000.0f;
		m_sentences[sentenceIndex].phonemes.push_back(phoneme);

		UpdatePhonemeLengths();

		update();

		SendNotifyEvent(PHONEMECTRLN_CHANGE);
	}
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::RenamePhoneme(int sentenceIndex, int index, int phonemeId)
{
	SPhonemeInfo phonemeInfo;
	IPhonemeLibrary* pPhonemeLib = GetPhonemeLib();
	if (!pPhonemeLib || !pPhonemeLib->GetPhonemeInfo(phonemeId, phonemeInfo))
		return;

	SendNotifyEvent(PHONEMECTRLN_BEFORE_CHANGE);

	CUndo undo("Rename Phoneme");
	StoreUndo();

	Phoneme& phoneme = GetPhoneme(sentenceIndex, index);
	memcpy(phoneme.sPhoneme, phonemeInfo.ASCII, sizeof(phoneme.sPhoneme));

	update();
	SendNotifyEvent(PHONEMECTRLN_CHANGE);
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::ClearSelection()
{
	for (int sentenceIndex = 0, sentenceCount = m_sentences.size(); sentenceIndex < sentenceCount; ++sentenceIndex)
	{
		for (int i = 0; i < GetPhonemeCount(sentenceIndex); i++)
		{
			Phoneme& ph = GetPhoneme(sentenceIndex, i);
			ph.bSelected = false;
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::SetTimeMarker(float fTime)
{
	fTime = fTime * 1000;

	if (fTime == m_fTimeMarker)
		return;

	m_fTimeMarker = fTime;

	UpdateCurrentActivePhoneme();
	update();
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::UpdateCurrentActivePhoneme()
{
	bool bNoChangeToPhoneme = false;
	bool bNoChangeToWord = false;
	std::pair<int, int> id = PhonemeFromTime(m_fTimeMarker);
	if (id.first >= 0 && id.second >= 0)
	{
		if (GetPhoneme(id.first, id.second).bActive)
		{
			bNoChangeToPhoneme = true;
		}
	}

	bool bChanged = false;

	if (!bNoChangeToPhoneme)
	{
		for (int sentenceIndex = 0, sentenceCount = m_sentences.size(); sentenceIndex < sentenceCount; ++sentenceIndex)
		{
			int num = GetPhonemeCount(sentenceIndex);
			for (int i = 0; i < num; i++)
			{
				Phoneme& ph = GetPhoneme(sentenceIndex, i);
				if (ph.bActive)
					bChanged = true;
				ph.bActive = false;
			}
		}

		if (id.first >= 0 && id.second >= 0)
		{
			GetPhoneme(id.first, id.second).bActive = true;
			bChanged = true;
		}
	}

	{
		// Words
		id = WordFromTime(m_fTimeMarker);
		if (id.first >= 0 && id.second)
		{
			if (GetWord(id.first, id.second).bActive)
			{
				bNoChangeToWord = true;
			}
		}
		if (!bNoChangeToWord)
		{
			for (int sentenceIndex = 0, sentenceCount = m_sentences.size(); sentenceIndex < sentenceCount; ++sentenceIndex)
			{
				int num = GetWordCount(sentenceIndex);
				for (int i = 0; i < num; i++)
				{
					Word& w = GetWord(sentenceIndex, i);
					if (w.bActive)
						bChanged = true;
					w.bActive = false;
				}
			}
			if (id.first >= 0 && id.second)
			{
				GetWord(id.first, id.second).bActive = true;
				bChanged = true;
			}
		}
	}

	if (bChanged)
		update();
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::SendNotifyEvent(int nEvent)
{
	if (m_notifyCallback)
		m_notifyCallback(nEvent);
}

//////////////////////////////////////////////////////////////////////////
std::pair<int, int> CPhonemesCtrl::PhonemeFromTime(int time)
{
	int i;
	for (int sentenceIndex = 0, sentenceCount = m_sentences.size(); sentenceIndex < sentenceCount; ++sentenceIndex)
	{
		int num = GetPhonemeCount(sentenceIndex);
		for (i = 0; i < num; i++)
		{
			Phoneme& ph = GetPhoneme(sentenceIndex, i);
			if (time >= ph.time0 + m_sentences[sentenceIndex].startTime * 1000.0f && time <= ph.time1 + m_sentences[sentenceIndex].startTime * 1000.0f)
				return std::make_pair(sentenceIndex, i);
		}
	}
	return std::make_pair(-1, -1);
}

//////////////////////////////////////////////////////////////////////////
std::pair<int, int> CPhonemesCtrl::WordFromTime(int time)
{
	int i;
	for (int sentenceIndex = 0, sentenceCount = m_sentences.size(); sentenceIndex < sentenceCount; ++sentenceIndex)
	{
		int num = GetWordCount(sentenceIndex);
		for (i = 0; i < num; i++)
		{
			Word& ph = GetWord(sentenceIndex, i);
			if (time >= ph.time0 + m_sentences[sentenceIndex].startTime * 1000.0f && time <= ph.time1 + m_sentences[sentenceIndex].startTime * 1000.0f)
			{
				return std::make_pair(sentenceIndex, i);
			}
		}
	}
	return std::make_pair(-1, -1);
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::StoreUndo()
{
	if (CUndo::IsRecording())
		CUndo::Record(new CUndoPhonemeChange(this));
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::SetZoom(float fZoom)
{
	m_fZoom = fZoom;
	update();
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::SetScrollOffset(float fOrigin)
{
	m_fOrigin = fOrigin;
	update();
}

//////////////////////////////////////////////////////////////////////////
const char* CPhonemesCtrl::GetMouseOverPhoneme()
{
	return m_mouseOverPhoneme.c_str();
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::SetPhonemes(const std::vector<std::vector<Phoneme>>& phonemes)
{
	for (int sentenceIndex = 0, sentenceCount = m_sentences.size(); sentenceIndex < sentenceCount; ++sentenceIndex)
		m_sentences[sentenceIndex].phonemes = phonemes[sentenceIndex];
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::GetPhonemes(std::vector<std::vector<Phoneme>>& phonemes)
{
	phonemes.resize(m_sentences.size());
	for (int sentenceIndex = 0, sentenceCount = m_sentences.size(); sentenceIndex < sentenceCount; ++sentenceIndex)
		phonemes[sentenceIndex] = m_sentences[sentenceIndex].phonemes;
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::OnPhonemeChangesUnOrRedone()
{
	SendNotifyEvent(PHONEMECTRLN_CHANGE);
	update();
}

//////////////////////////////////////////////////////////////////////////
int CPhonemesCtrl::AddSentence()
{
	int sentenceIndex = m_sentences.size();
	m_sentences.resize(m_sentences.size() + 1);
	return sentenceIndex;
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::DeleteSentence(int sentenceIndex)
{
	m_sentences.erase(m_sentences.begin() + sentenceIndex);
}

//////////////////////////////////////////////////////////////////////////
int CPhonemesCtrl::GetSentenceCount()
{
	return m_sentences.size();
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::SetSentenceStartTime(int sentenceIndex, float startTime)
{
	m_sentences[sentenceIndex].startTime = startTime;
}

//////////////////////////////////////////////////////////////////////////
void CPhonemesCtrl::SetSentenceEndTime(int sentenceIndex, float endTime)
{
	m_sentences[sentenceIndex].endTime = endTime;
}
