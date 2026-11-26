#pragma once

#include <CryRenderer/IRenderer.h>
#include <CryRenderer/IUIRenderer.h>
#include <ICryGameUI.h>
#include <RenderLock.h>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPalette>
#include <QPointer>
#include <QWheelEvent>
#include <QWidget>

#include <algorithm>

namespace EditorGameUI
{
using Cry::GameUI::CanvasId;
using Cry::GameUI::EPointerEvent;
using Cry::GameUI::ICryGameUI;

inline ICryGameUI* GetGameUI()
{
	if (!gEnv || !gEnv->pSystem)
		return nullptr;
	Cry::IPluginManager* const manager = gEnv->pSystem->GetIPluginManager();
	return manager ? manager->QueryPlugin<ICryGameUI>() : nullptr;
}

class CGameUIView : public QWidget
{
public:
	explicit CGameUIView(QWidget* parent)
		: QWidget(parent)
	{
		setAttribute(Qt::WA_NativeWindow);
		setAttribute(Qt::WA_PaintOnScreen);
		setAttribute(Qt::WA_NoSystemBackground);
		setAttribute(Qt::WA_InputMethodEnabled);
		setMouseTracking(true);
		setFocusPolicy(Qt::StrongFocus);
		setMinimumSize(240, 140);
	}

	~CGameUIView() override
	{
		if (ICryGameUI* ui = GetGameUI())
			ui->DestroyCanvas(m_canvas);
		ReleaseOutput();
	}

	bool Load(const char* path)
	{
		ICryGameUI* const ui = GetGameUI();
		if (!ui || !path || !*path)
			return false;
		const XmlNodeRef document = gEnv->pSystem->LoadXmlFromFile(path);
		return document && Replace(*ui, ui->CreateCanvas(document));
	}

	bool Load(const XmlNodeRef& document)
	{
		ICryGameUI* const ui = GetGameUI();
		return ui && Replace(*ui, ui->CreateCanvas(document));
	}

	void Clear()
	{
		if (ICryGameUI* ui = GetGameUI())
			ui->DestroyCanvas(m_canvas);
		m_canvas = 0;
	}

	CanvasId GetCanvas() const { return m_canvas; }
	void SetPreviewDensity(float density) { m_density = density; }

	Vec2 DesignPosition(const QPointF& point, const Vec2& size) const
	{
		const float scale = std::min(width() / size.x, height() / size.y);
		return Vec2((static_cast<float>(point.x()) - (width() - size.x * scale) * 0.5f) / scale,
			(static_cast<float>(point.y()) - (height() - size.y * scale) * 0.5f) / scale);
	}

	bool Replace(ICryGameUI& ui, CanvasId canvas)
	{
		if (!canvas)
			return false;

		ui.DestroyCanvas(m_canvas);
		m_canvas = canvas;
		return true;
	}

	void Draw()
	{
		if (!m_canvas || !isVisible() || width() <= 0 || height() <= 0 || !gEnv || !gEnv->pRenderer)
			return;
		ICryGameUI* const ui = GetGameUI();
		IRenderer& renderer = *gEnv->pRenderer;
		IUIRenderer* const output = renderer.GetUIRenderer();
		CScopedRenderLock lock;
		if (!ui || !output || !lock || !UpdateOutput(renderer))
			return;

		// Submit an overlay-only frame so the preview uses the game UI pipeline with no scene work.
		gEnv->pSystem->RenderBegin(m_displayContext, m_pipeline);
		if (!m_output.width || m_deviceGeneration != output->GetDeviceGeneration())
		{
			// BeginFrame selects the display context on the render thread. Read it only after that
			// command has executed, then retain the route while this surface has the same size.
			renderer.FlushRTCommands(true, true, true);
			output->GetActiveDisplayContext(m_output);
			m_deviceGeneration = output->GetDeviceGeneration();
		}
		ui->RenderCanvas(m_canvas, Vec2(static_cast<float>(width()), static_cast<float>(height())) / m_density, m_output);
		gEnv->pSystem->RenderEnd(false);
	}

	QPaintEngine* paintEngine() const override { return nullptr; }

protected:
	void mousePressEvent(QMouseEvent* event) override
	{
		if (event->button() == Qt::LeftButton)
		{
			setFocus(Qt::MouseFocusReason);
			Pointer(EPointerEvent::Press, event->localPos());
		}
		event->accept();
	}

	void mouseReleaseEvent(QMouseEvent* event) override
	{
		if (event->button() == Qt::LeftButton)
			Pointer(EPointerEvent::Release, event->localPos());
		event->accept();
	}

	void mouseMoveEvent(QMouseEvent* event) override
	{
		Pointer(EPointerEvent::Move, event->localPos());
		event->accept();
	}

	void leaveEvent(QEvent* event) override
	{
		Pointer(EPointerEvent::Leave);
		QWidget::leaveEvent(event);
	}

	void focusOutEvent(QFocusEvent* event) override
	{
		Pointer(EPointerEvent::Cancel);
		QWidget::focusOutEvent(event);
	}

	bool focusNextPrevChild(bool next) override
	{
		ICryGameUI* ui = GetGameUI();
		return (ui && ui->HandleKey(m_canvas, next ? Cry::GameUI::EKey::Next : Cry::GameUI::EKey::Previous))
		       || QWidget::focusNextPrevChild(next);
	}

	void keyPressEvent(QKeyEvent* event) override
	{
		using Cry::GameUI::EKey;
		if (ICryGameUI* ui = GetGameUI())
		{
			bool handled = false;
			const bool extend = event->modifiers().testFlag(Qt::ShiftModifier);
			if (event->modifiers().testFlag(Qt::ControlModifier))
			{
				switch (event->key())
				{
				case Qt::Key_A: handled = ui->HandleKey(m_canvas, EKey::SelectAll); break;
				case Qt::Key_C: handled = ui->HandleKey(m_canvas, EKey::Copy); break;
				case Qt::Key_X: handled = ui->HandleKey(m_canvas, EKey::Cut); break;
				case Qt::Key_V: handled = ui->HandleKey(m_canvas, EKey::Paste); break;
				default: break;
				}
			}
			else switch (event->key())
			{
			case Qt::Key_Up:        handled = ui->HandleKey(m_canvas, EKey::Previous); break;
			case Qt::Key_Left:      handled = ui->HandleKey(m_canvas, EKey::Left, extend) || ui->HandleKey(m_canvas, EKey::Previous); break;
			case Qt::Key_Down:      handled = ui->HandleKey(m_canvas, EKey::Next); break;
			case Qt::Key_Right:     handled = ui->HandleKey(m_canvas, EKey::Right, extend) || ui->HandleKey(m_canvas, EKey::Next); break;
			case Qt::Key_Return:
			case Qt::Key_Enter:     handled = ui->HandleKey(m_canvas, EKey::Activate); break;
			case Qt::Key_Backspace: handled = ui->HandleKey(m_canvas, EKey::Backspace); break;
			case Qt::Key_Delete:    handled = ui->HandleKey(m_canvas, EKey::Delete); break;
			case Qt::Key_Home:      handled = ui->HandleKey(m_canvas, EKey::Home, extend); break;
			case Qt::Key_End:       handled = ui->HandleKey(m_canvas, EKey::End, extend); break;
			case Qt::Key_Escape:    handled = ui->HandleKey(m_canvas, EKey::Cancel); break;
			default:
				if (!event->text().isEmpty() && event->text().front().isPrint())
					handled = ui->HandleText(m_canvas, event->text().toUtf8().constData(), false);
				break;
			}
			if (handled)
			{
				event->accept();
				return;
			}
		}
		QWidget::keyPressEvent(event);
	}

	void inputMethodEvent(QInputMethodEvent* event) override
	{
		if (ICryGameUI* ui = GetGameUI())
		{
			if (!event->commitString().isEmpty())
				ui->HandleText(m_canvas, event->commitString().toUtf8().constData(), false);
			if (ui->HandleText(m_canvas, event->preeditString().toUtf8().constData(), true))
			{
				event->accept();
				return;
			}
		}
		QWidget::inputMethodEvent(event);
	}

	void wheelEvent(QWheelEvent* event) override
	{
		if (ICryGameUI* ui = GetGameUI())
		{
			const QPointF point = event->posF();
			if (ui->HandleScroll(m_canvas, Vec2(static_cast<float>(point.x() / width()),
				static_cast<float>(point.y() / height())), event->angleDelta().y() / 120.0f))
			{
				event->accept();
				return;
			}
		}
		QWidget::wheelEvent(event);
	}

private:
	bool UpdateOutput(IRenderer& renderer)
	{
		const CRY_HWND handle = reinterpret_cast<CRY_HWND>(winId());
		QWidget* const topLevel = window();
		const QColor clearColor = palette().color(QPalette::Active, QPalette::Base);
		const qreal dpiScale = devicePixelRatioF();
		const QSize pixels(qRound(width() * dpiScale), qRound(height() * dpiScale));
		if (!handle || pixels.isEmpty())
			return false;

		// Docking can change the top-level window while retaining the native child handle.
		if (handle == m_window && topLevel == m_topLevel.data() && clearColor == m_clearColor)
		{
			if (pixels != m_outputSize)
			{
				renderer.ResizePipelineAndContext(m_pipeline, m_displayContext, pixels.width(), pixels.height());
				m_outputSize = pixels;
				m_output = {};
			}
			return true;
		}

		ReleaseOutput();
		IRenderer::SGraphicsPipelineDescription pipeline;
		pipeline.type = EGraphicsPipelineType::Standard;
		m_pipeline = renderer.CreateGraphicsPipeline(pipeline);
		if (m_pipeline.key == SGraphicsPipelineKey::InvalidGraphicsPipelineKey)
			return false;

		IRenderer::SDisplayContextDescription display;
		display.handle = handle;
		display.type = IRenderer::eViewportType_Secondary;
		display.renderFlags = FRT_CLEAR | FRT_OVERLAY_DEPTH;
		display.clearColor = ColorF(float(clearColor.redF()), float(clearColor.greenF()), float(clearColor.blueF()), 1.0f);
		display.screenResolution.x = pixels.width();
		display.screenResolution.y = pixels.height();
		m_displayContext = renderer.CreateSwapChainBackedContext(display);
		m_window = handle;
		m_topLevel = topLevel;
		m_clearColor = clearColor;
		m_outputSize = pixels;
		m_output = {};
		return true;
	}

	void ReleaseOutput()
	{
		if (m_window && gEnv && gEnv->pRenderer)
		{
			gEnv->pRenderer->DeleteContext(m_displayContext);
			gEnv->pRenderer->DeleteGraphicsPipeline(m_pipeline);
		}
		m_window = nullptr;
		m_topLevel.clear();
		m_displayContext = {};
		m_pipeline = {};
		m_output = {};
	}

	void Pointer(EPointerEvent event, const QPointF& position = QPointF())
	{
		if (width() <= 0 || height() <= 0)
			return;
		if (ICryGameUI* ui = GetGameUI())
			ui->HandlePointer(m_canvas, event, Vec2(static_cast<float>(position.x() / width()),
				static_cast<float>(position.y() / height())));
	}

	CanvasId              m_canvas = 0;
	CRY_HWND              m_window = nullptr;
	QPointer<QWidget>     m_topLevel;
	QColor                m_clearColor;
	SDisplayContextKey    m_displayContext;
	SGraphicsPipelineKey  m_pipeline;
	QSize                 m_outputSize;
	SUIDisplayContext     m_output;
	uint32                m_deviceGeneration = 0;
	float                 m_density = 1.0f;
};
}
