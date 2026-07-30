// Copyright 2005-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <CryMath/ISplines.h>
#include <QPoint>
#include <QRect>
#include <QString>
#include <QWidget>
#include <functional>

class QMenu;
class QMouseEvent;
class QPaintEvent;
class QPainter;
class QResizeEvent;
struct IPhonemeLibrary;
struct SPhonemeInfo;

// Notify event sent when phoneme is being modified.
#define PHONEMECTRLN_CHANGE        (0x0001)
// Notify event sent just before when phoneme is modified.
#define PHONEMECTRLN_BEFORE_CHANGE (0x0002)
// Notify event sent just before when phoneme is modified.
#define PHONEMECTRLN_PREVIEW       (0x0003)
// The user has selected "clear all phonemes" from context menu
#define PHONEMECTRLN_CLEAR         (0x0004)
// The user wants to bake out the phonemes to curves.
#define PHONEMECTRLN_BAKE          (0x0005)

struct IPhonemeUndoContext
{
	//////////////////////////////////////////////////////////////////////////
	struct Phoneme
	{
		char sPhoneme[4]; // Phoneme name.

		// Start time and the length of the phoneme.
		int   time0;
		int   time1;
		float intensity;

		//////////////////////////////////////////////////////////////////////////
		bool bSelected;
		bool bActive;

		Phoneme() { bSelected = false; bActive = false; * sPhoneme = 0; time0 = time1 = 0; intensity = 1.0f; }
	};
	//////////////////////////////////////////////////////////////////////////

	virtual ~IPhonemeUndoContext() {}
	virtual void SetPhonemes(const std::vector<std::vector<Phoneme>>& phonemes) = 0;
	virtual void GetPhonemes(std::vector<std::vector<Phoneme>>& phonemes) = 0;
	virtual void OnPhonemeChangesUnOrRedone() = 0;
};

//////////////////////////////////////////////////////////////////////////
// Spline control.
//////////////////////////////////////////////////////////////////////////
class CPhonemesCtrl : public QWidget, public IPhonemeUndoContext
{
public:
	//////////////////////////////////////////////////////////////////////////
	struct Word
	{
		QString text; // word itself.
		// Start time and the length of the word.
		int     time0;
		int     time1;

		//////////////////////////////////////////////////////////////////////////
		bool bSelected;
		bool bActive;

		Word() { bSelected = false; bActive = false; time0 = time1 = 0; }
	};
	//////////////////////////////////////////////////////////////////////////

	explicit CPhonemesCtrl(QWidget* parent = nullptr);
	~CPhonemesCtrl() override;

	void SetNotifyCallback(std::function<void(int)> callback);

	//Phoneme.
	void        InsertPhoneme(QPoint point, int phonemeId);
	void        RenamePhoneme(int sentenceIndex, int index, int phonemeId);
	void        TrackPoint(QPoint point);
	void        RemovePhoneme(int sentenceIndex, int phonemeId);
	void        ClearAllPhonemes();
	void        BakeLipsynchCurves();
	void        StartTracking();
	void        StopTracking();

	void        SetTimeMarker(float fTime);

	const char* GetMouseOverPhoneme();

	int         AddSentence();
	void        DeleteSentence(int sentenceIndex);
	int         GetSentenceCount();
	void        SetSentenceStartTime(int sentenceIndex, float startTime);
	void        SetSentenceEndTime(int sentenceIndex, float endTime);

	int         GetPhonemeCount(int sentenceIndex)   { return (int)m_sentences[sentenceIndex].phonemes.size(); }
	Phoneme&    GetPhoneme(int sentenceIndex, int i) { return m_sentences[sentenceIndex].phonemes[i]; }
	void        RemoveAllPhonemes(int sentenceIndex) { m_sentences[sentenceIndex].phonemes.clear(); }
	void        AddPhoneme(int sentenceIndex, Phoneme& ph);

	void        AddWord(int sentenceIndex, const Word& w);
	int         GetWordCount(int sentenceIndex)   { return m_sentences[sentenceIndex].words.size(); }
	Word&       GetWord(int sentenceIndex, int i) { return m_sentences[sentenceIndex].words[i]; }
	void        RemoveAllWords(int sentenceIndex) { m_sentences[sentenceIndex].words.clear(); }

	void        UpdatePhonemeLengths();

	void        UpdateCurrentActivePhoneme();

	void        SetZoom(float fZoom);
	void        SetScrollOffset(float fOrigin);
	float       GetZoom() const         { return m_fZoom; }
	float       GetScrollOffset() const { return m_fOrigin; }

	// IPhonemeUndoContext
	virtual void SetPhonemes(const std::vector<std::vector<Phoneme>>& phonemes);
	virtual void GetPhonemes(std::vector<std::vector<Phoneme>>& phonemes);
	virtual void OnPhonemeChangesUnOrRedone();

protected:
	enum EditMode
	{
		NothingMode = 0,
		SelectMode,
		TrackingMode,
	};
	enum EHitCode
	{
		HIT_NOTHING,
		HIT_PHONEME,
		HIT_EDGE_LEFT,
		HIT_EDGE_RIGHT
	};

	void paintEvent(QPaintEvent* event) override;
	void resizeEvent(QResizeEvent* event) override;
	void mousePressEvent(QMouseEvent* event) override;
	void mouseMoveEvent(QMouseEvent* event) override;
	void mouseReleaseEvent(QMouseEvent* event) override;
	void mouseDoubleClickEvent(QMouseEvent* event) override;
	void leaveEvent(QEvent* event) override;

	// Drawing functions
	void                DrawPhonemes(QPainter& painter);
	void                DrawWords(QPainter& painter);
	void                DrawTimeMarker(QPainter& painter);

	EHitCode            HitTest(QPoint point);

	int                 TimeToClient(int time);
	int                 ClientToTime(int x);

	void                ClearSelection();

	void                SendNotifyEvent(int nEvent);

	void                AddPhonemes(QMenu& menu, int nBaseId);
	void                ShowContextMenu(QPoint point);
	void                PreviewMenuItem(int itemId);
	IPhonemeLibrary*    GetPhonemeLib();

	void                SetPhonemeTime(int sentenceIndex, int index, int t0, int t1);
	std::pair<int, int> PhonemeFromTime(int time);
	std::pair<int, int> WordFromTime(int time);

	void                StoreUndo();

private:
	struct Sentence
	{
		Sentence() : startTime(0.0f), endTime(0.0f) {}
		float                startTime;
		float                endTime;
		std::vector<Phoneme> phonemes;
		std::vector<Word>    words;
	};

	std::vector<Sentence> m_sentences;

	QRect                 m_rcPhonemes;
	QRect                 m_rcWords;
	QRect                 m_rcClient;

	QPoint                m_LButtonDown;
	EHitCode              m_hitCode;
	int                   m_nHitPhoneme;
	int                   m_nHitSentence;

	string                m_mouseOverPhoneme;

	float                 m_fTimeMarker;

	EditMode              m_editMode;

	float                 m_fZoom;
	float                 m_fOrigin;

	std::function<void(int)> m_notifyCallback;
};
