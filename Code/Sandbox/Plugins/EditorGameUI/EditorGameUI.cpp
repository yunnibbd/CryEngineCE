#include "StdAfx.h"

#include <CryCore/Platform/platform_impl.inl>
#include <CryRenderer/IRenderer.h>
#include <CryRenderer/IUIRenderer.h>
#include <CrySystem/IConsole.h>
#include <ICryGameUI.h>
#include <IPlugin.h>
#include <QtViewPane.h>
#include <RenderLock.h>

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPushButton>
#include <QSplitter>
#include <QTimer>
#include <QVBoxLayout>

#include "GameUIView.h"
#include <IViewportManager.h>
#include <Include/IRenderListener.h>
#include <Viewport.h>

namespace
{
using namespace EditorGameUI;

class CGameUIPreview final : public CDockableWidget
{
public:
	CGameUIPreview()
	{
		auto* outer = new QVBoxLayout(this);
		auto* controls = new QHBoxLayout();
		m_path = new QLineEdit(this);
		m_path->setPlaceholderText(tr("Project asset path, e.g. UI/Preview.uicanvas"));
		controls->addWidget(m_path, 1);
		auto* open = new QPushButton(tr("Open Canvas"), this);
		controls->addWidget(open);
		m_split = new QPushButton(tr("Split Preview"), this);
		m_split->setEnabled(false);
		controls->addWidget(m_split);
		outer->addLayout(controls);

		m_status = new QLabel(this);
		outer->addWidget(m_status);
		m_views = new QSplitter(Qt::Horizontal, this);
		m_view = new CGameUIView(m_views);
		m_views->addWidget(m_view);
		outer->addWidget(m_views, 1);
		resize(840, 600);

		connect(open, &QPushButton::clicked, this, [this] { Load(); });
		connect(m_path, &QLineEdit::returnPressed, this, [this] { Load(); });
		connect(m_split, &QPushButton::clicked, this, [this] { ToggleSecondPreview(); });
		const ICVar* path = gEnv->pConsole ? gEnv->pConsole->GetCVar(Cry::GameUI::StartupCanvasCVar) : nullptr;
		if (path && path->GetString()[0])
		{
			m_path->setText(QString::fromUtf8(path->GetString()));
			Load();
		}
		else if (!GetGameUI())
			m_status->setText(tr("Enable CryGameUI in the current project's .cryproject."));
		else
			m_status->hide();

		auto* timer = new QTimer(this);
		connect(timer, &QTimer::timeout, this, [this]
		{
			m_view->Draw();
			if (m_secondView)
				m_secondView->Draw();
		});
		timer->start(33);
	}

	const char* GetPaneTitle() const override { return "Game UI Preview"; }

private:
	void Load()
	{
		const QByteArray path = m_path->text().trimmed().toUtf8();
		if (!GetGameUI())
			m_status->setText(tr("Enable CryGameUI in the current project's .cryproject."));
		else if (!m_view->Load(path.constData()))
			m_status->setText(tr("Could not open this .uicanvas. Check the path and the Sandbox log."));
		else
		{
			CloseSecondPreview();
			m_openedAsset = path;
			m_split->setEnabled(true);
			m_status->hide();
			return;
		}
		m_status->show();
	}

	void ToggleSecondPreview()
	{
		if (m_secondView)
		{
			CloseSecondPreview();
			return;
		}

		auto* view = new CGameUIView(m_views);
		if (!view->Load(m_openedAsset.constData()))
		{
			delete view;
			m_status->setText(tr("Could not open the canvas in a second preview."));
			m_status->show();
			return;
		}
		m_secondView = view;
		m_views->addWidget(view);
		m_views->setSizes({ 1, 1 });
		m_split->setText(tr("Close Split"));
		m_status->hide();
	}

	void CloseSecondPreview()
	{
		delete m_secondView;
		m_secondView = nullptr;
		m_split->setText(tr("Split Preview"));
	}

	QLineEdit*   m_path       = nullptr;
	QLabel*      m_status     = nullptr;
	QPushButton* m_split      = nullptr;
	QSplitter*   m_views      = nullptr;
	CGameUIView* m_view       = nullptr;
	CGameUIView* m_secondView = nullptr;
	QByteArray   m_openedAsset;
};

class CEditorGameUIPlugin final : public IPlugin, private IEditorNotifyListener, private IRenderListener
{
public:
	CEditorGameUIPlugin()
	{
		GetIEditor()->RegisterNotifyListener(this);
	}

	~CEditorGameUIPlugin() override
	{
		if (IViewportManager* views = GetIEditor()->GetViewportManager())
			if (CViewport* view = views->GetGameViewport())
				view->UnregisterRenderListener(this);
		GetIEditor()->UnregisterNotifyListener(this);
	}

	int32       GetPluginVersion() override { return 1; }
	const char* GetPluginName() override { return "EditorGameUI"; }
	const char* GetPluginDescription() override { return "Preview native CryGameUI canvas assets."; }

private:
	void OnEditorNotifyEvent(EEditorNotifyEvent event) override
	{
		if (event == eNotify_OnIdleUpdate)
			if (IViewportManager* views = GetIEditor()->GetViewportManager())
				if (CViewport* view = views->GetGameViewport())
					if (!view->IsRenderListenerRegistered(this))
						view->RegisterRenderListener(this);
	}

	void Render(SDisplayContext&) override
	{
		if (ICryGameUI* ui = GetGameUI())
			ui->RenderWorldPreviews();
	}
};
}

REGISTER_VIEWPANE_FACTORY(CGameUIPreview, "Game UI Preview", "Tools", false)
REGISTER_PLUGIN(CEditorGameUIPlugin)
