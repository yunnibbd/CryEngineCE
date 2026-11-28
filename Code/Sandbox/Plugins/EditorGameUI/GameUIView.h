#pragma once

#include <CryRenderer/IRenderer.h>
#include <CryRenderer/IUIRenderer.h>
#include <ICryGameUI.h>
#include <RenderLock.h>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QKeySequence>
#include <QMouseEvent>
#include <QPalette>
#include <QPointer>
#include <QWheelEvent>
#include <QWidget>

#include <algorithm>
#include <cstdint>
#include <optional>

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
		Clear();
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
		{
			ui->DestroyCanvas(m_previewPage);
			ui->DestroyCanvas(m_canvas);
			ui->DestroyCanvas(m_backdrop);
		}
		m_previewPage = m_canvas = m_backdrop = 0;
		m_backdropPath.clear();
		m_returning = false;
	}

	CanvasId GetCanvas() const { return m_canvas; }
	CanvasId ActiveCanvas() const { return m_previewPage && !m_returning ? m_previewPage : m_canvas; }
	bool IsPreviewingPage() const { return m_previewPage != 0; }
	void SetPreviewDensity(float density) { m_density = density; }
	void SetPreviewResolution(const QSize& resolution) { m_resolution = resolution; }
	const QSize& GetPreviewResolution() const { return m_resolution; }
	Vec2 PreviewClientSize() const
	{
		const QSize extent = m_resolution.isEmpty() ? size() : m_resolution;
		return Vec2(static_cast<float>(extent.width()), static_cast<float>(extent.height())) / m_density;
	}
	Vec2 ToPreviewClient(const QPointF& point) const
	{
		const Vec2 extent = PreviewClientSize();
		return Vec2(static_cast<float>(point.x()) * extent.x / std::max(1, width()),
		            static_cast<float>(point.y()) * extent.y / std::max(1, height()));
	}

	bool SetPreviewBackdrop(const char* path)
	{
		ICryGameUI* ui = GetGameUI();
		if (!ui)
			return false;
		if (m_backdropPath == path)
			return !*path || m_backdrop != 0;
		const CanvasId backdrop = *path ? ui->CreateCanvas(path) : 0;
		ui->DestroyCanvas(m_backdrop);
		m_backdrop = 0;
		m_backdropPath.clear();
		if (!*path)
			return true;
		if (!backdrop || !ui->SetViewportLayer(Viewport(), backdrop, 0, false, false))
		{
			ui->DestroyCanvas(backdrop);
			return false;
		}
		m_backdrop = backdrop;
		m_backdropPath = path;
		return true;
	}

	bool PreviewPage(const char* path)
	{
		ICryGameUI* ui = GetGameUI();
		if (!ui || !m_canvas || !path || !*path)
			return false;
		const CanvasId target = ui->CreateCanvas(path);
		if (!target)
			return false;
		ResetPagePreview(*ui);
		if (!ui->SetViewportLayer(Viewport(), target, 11, true, true))
		{
			ui->DestroyCanvas(target);
			return false;
		}
		m_previewPage = target;
		if (!ui->TransitionViewportPages(Viewport(), m_canvas, target))
			ui->RemoveViewportLayer(Viewport(), m_canvas);
		return true;
	}

	void ReturnToCanvas()
	{
		ICryGameUI* ui = GetGameUI();
		if (!ui || !m_previewPage || m_returning)
			return;
		if (ui->IsViewportTransitionActive(Viewport()))
			ui->RemoveViewportLayer(Viewport(), m_canvas);
		ui->SetViewportLayer(Viewport(), m_canvas, 12, true, true);
		m_returning = ui->TransitionViewportPages(Viewport(), m_previewPage, m_canvas, true);
		if (!m_returning)
			ResetPagePreview(*ui);
	}

	void StopPagePreview()
	{
		if (ICryGameUI* ui = GetGameUI(); ui && m_previewPage)
			ResetPagePreview(*ui);
	}

	void SetPlayback(Cry::GameUI::ECanvasPlaybackState state, float time = -1.0f)
	{
		if (ICryGameUI* ui = GetGameUI())
		{
			ui->SetCanvasPlayback(ActiveCanvas(), state, time);
			ui->SetCanvasPlayback(m_backdrop, state, time);
		}
	}

	Cry::GameUI::SCanvasPlaybackInfo Playback() const
	{
		Cry::GameUI::SCanvasPlaybackInfo active, backdrop;
		if (ICryGameUI* ui = GetGameUI())
		{
			ui->GetCanvasPlayback(ActiveCanvas(), active);
			ui->GetCanvasPlayback(m_backdrop, backdrop);
		}
		return backdrop.duration > active.duration ? backdrop : active;
	}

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

		if (!ui.SetViewportLayer(Viewport(), canvas, 10, true, true))
		{
			ui.DestroyCanvas(canvas);
			return false;
		}
		ui.DestroyCanvas(m_previewPage);
		m_previewPage = 0;
		m_returning = false;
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
		ui->RenderViewportRoute(Viewport(), PreviewClientSize(), m_output);
		gEnv->pSystem->RenderEnd(false);
		if (m_returning && !ui->IsViewportTransitionActive(Viewport()))
			ResetPagePreview(*ui);
	}

	QPaintEngine* paintEngine() const override { return nullptr; }

protected:
	bool event(QEvent* event) override
	{
		if (event->type() == QEvent::ShortcutOverride || event->type() == QEvent::KeyPress)
		{
			if (ICryGameUI* ui = GetGameUI(); ui && ui->IsCapturingKey(ActiveCanvas()))
			{
				const auto& key = *static_cast<QKeyEvent*>(event);
				if (event->type() == QEvent::KeyPress && !key.isAutoRepeat())
				{
					if (key.key() == Qt::Key_Escape)
						ui->HandleKey(ActiveCanvas(), Cry::GameUI::EKey::Cancel);
					else if (key.key() != Qt::Key_Shift && key.key() != Qt::Key_Control && key.key() != Qt::Key_Alt
					         && key.key() != Qt::Key_Meta && key.key() != Qt::Key_unknown)
					{
						const QByteArray chord = QKeySequence(key.key() | int(key.modifiers())).toString(QKeySequence::PortableText).toUtf8();
						ui->CaptureNamedKey(ActiveCanvas(), chord.constData());
					}
				}
				event->accept();
				return true;
			}
		}
		if (event->type() == QEvent::ShortcutOverride && TextEditingShortcut(*static_cast<QKeyEvent*>(event)))
		{
			Vec2 position;
			Vec2 size;
			if (ICryGameUI* ui = GetGameUI(); ui && ui->GetTextInputRect(ActiveCanvas(), position, size))
			{
				event->accept();
				return true;
			}
		}
		if (event->type() == QEvent::ParentChange || event->type() == QEvent::WinIdChange
			|| event->type() == QEvent::PlatformSurface)
		{
			m_recreateOutput = true;
		}
		return QWidget::event(event);
	}

	void mousePressEvent(QMouseEvent* event) override
	{
		if (event->button() == Qt::LeftButton)
		{
			setFocus(Qt::MouseFocusReason);
			Pointer(EPointerEvent::Press, event->localPos(), event->modifiers().testFlag(Qt::ShiftModifier));
		}
		event->accept();
	}

	void mouseReleaseEvent(QMouseEvent* event) override
	{
		if (event->button() == Qt::LeftButton)
			Pointer(EPointerEvent::Release, event->localPos());
		else if (event->button() == Qt::RightButton)
			Pointer(EPointerEvent::Context, event->localPos());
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
		return (ui && (ui->IsViewportTransitionActive(Viewport())
		       || ui->HandleKey(ActiveCanvas(), next ? Cry::GameUI::EKey::Next : Cry::GameUI::EKey::Previous)))
		       || QWidget::focusNextPrevChild(next);
	}

	void keyPressEvent(QKeyEvent* event) override
	{
		using Cry::GameUI::EKey;
		if (ICryGameUI* ui = GetGameUI())
		{
			if (ui->IsViewportTransitionActive(Viewport()))
			{
				event->accept();
				return;
			}
			const CanvasId canvas = ActiveCanvas();
			bool handled = false;
			const bool extend = event->modifiers().testFlag(Qt::ShiftModifier);
			if (const auto shortcut = TextEditingShortcut(*event))
				handled = ui->HandleKey(canvas, *shortcut);
			else if (!event->modifiers().testFlag(Qt::ControlModifier)) switch (event->key())
			{
			case Qt::Key_Up:        handled = ui->HandleKey(canvas, EKey::Up, extend); break;
			case Qt::Key_Left:      handled = ui->HandleKey(canvas, EKey::Left, extend) || ui->HandleKey(canvas, EKey::Previous); break;
			case Qt::Key_Down:      handled = ui->HandleKey(canvas, EKey::Down, extend); break;
			case Qt::Key_Right:     handled = ui->HandleKey(canvas, EKey::Right, extend) || ui->HandleKey(canvas, EKey::Next); break;
			case Qt::Key_Return:
			case Qt::Key_Enter:     handled = ui->HandleKey(canvas, EKey::Activate); break;
			case Qt::Key_Space:
				if (!(event->modifiers() & (Qt::AltModifier | Qt::MetaModifier)))
					handled = ui->HandleKey(canvas, EKey::Space) || ui->HandleText(canvas, " ", false);
				break;
			case Qt::Key_Backspace: handled = ui->HandleKey(canvas, EKey::Backspace); break;
			case Qt::Key_Delete:    handled = ui->HandleKey(canvas, EKey::Delete); break;
			case Qt::Key_Home:      handled = ui->HandleKey(canvas, EKey::Home, extend); break;
			case Qt::Key_End:       handled = ui->HandleKey(canvas, EKey::End, extend); break;
			case Qt::Key_Escape:    handled = ui->HandleKey(canvas, EKey::Cancel); break;
			default:
				if (!event->text().isEmpty() && event->text().front().isPrint())
					handled = ui->HandleText(canvas, event->text().toUtf8().constData(), false);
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
		if (ICryGameUI* ui = GetGameUI(); ui && !ui->IsViewportTransitionActive(Viewport()))
		{
			if (!event->commitString().isEmpty())
				ui->HandleText(ActiveCanvas(), event->commitString().toUtf8().constData(), false);
			if (ui->HandleText(ActiveCanvas(), event->preeditString().toUtf8().constData(), true))
			{
				event->accept();
				return;
			}
		}
		QWidget::inputMethodEvent(event);
	}

	QVariant inputMethodQuery(Qt::InputMethodQuery query) const override
	{
		if (query == Qt::ImCursorRectangle)
		{
			Vec2 position;
			Vec2 size;
			if (ICryGameUI* ui = GetGameUI(); ui && ui->GetTextInputRect(ActiveCanvas(), position, size))
			{
				const Vec2 extent = PreviewClientSize();
				if (extent.x > 0.0f && extent.y > 0.0f)
					return QRectF(position.x * width() / extent.x, position.y * height() / extent.y,
					              size.x * width() / extent.x, size.y * height() / extent.y);
			}
		}
		return QWidget::inputMethodQuery(query);
	}

	void wheelEvent(QWheelEvent* event) override
	{
		if (ICryGameUI* ui = GetGameUI())
		{
			const QPointF point = event->posF();
			if (ui->IsViewportTransitionActive(Viewport()) || ui->HandleScroll(ActiveCanvas(), Vec2(static_cast<float>(point.x() / width()),
				static_cast<float>(point.y() / height())), event->angleDelta().y() / 120.0f))
			{
				event->accept();
				return;
			}
		}
		QWidget::wheelEvent(event);
	}

private:
	static std::optional<Cry::GameUI::EKey> TextEditingShortcut(const QKeyEvent& event)
	{
		using Cry::GameUI::EKey;
		const auto modifiers = event.modifiers();
		if (!modifiers.testFlag(Qt::ControlModifier) || modifiers.testFlag(Qt::AltModifier) || modifiers.testFlag(Qt::MetaModifier))
			return {};

		switch (event.key())
		{
		case Qt::Key_A: return EKey::SelectAll;
		case Qt::Key_C: return EKey::Copy;
		case Qt::Key_X: return EKey::Cut;
		case Qt::Key_V: return EKey::Paste;
		case Qt::Key_Z: return modifiers.testFlag(Qt::ShiftModifier) ? EKey::Redo : EKey::Undo;
		case Qt::Key_Y: return EKey::Redo;
		case Qt::Key_Return:
		case Qt::Key_Enter: return EKey::Submit;
		default: return {};
		}
	}

	uint64 Viewport() const { return uint64(1) << 63 | reinterpret_cast<std::uintptr_t>(this); }

	void ResetPagePreview(ICryGameUI& ui)
	{
		ui.DestroyCanvas(m_previewPage);
		m_previewPage = 0;
		m_returning = false;
		ui.SetViewportLayer(Viewport(), m_canvas, 10, true, true);
	}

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
		if (!m_recreateOutput && handle == m_window && topLevel == m_topLevel.data() && clearColor == m_clearColor)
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
		m_recreateOutput = false;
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

	void Pointer(EPointerEvent event, const QPointF& position = QPointF(), bool extendSelection = false)
	{
		if (width() <= 0 || height() <= 0)
			return;
		if (ICryGameUI* ui = GetGameUI())
			ui->RouteViewportPointerWithModifiers(Viewport(), event, Vec2(static_cast<float>(position.x() / width()),
				static_cast<float>(position.y() / height())), extendSelection);
	}

	QSize                 m_resolution;
	CanvasId              m_canvas = 0;
	CanvasId              m_backdrop = 0;
	CanvasId              m_previewPage = 0;
	string                m_backdropPath;
	bool                  m_returning = false;
	CRY_HWND              m_window = nullptr;
	QPointer<QWidget>     m_topLevel;
	QColor                m_clearColor;
	SDisplayContextKey    m_displayContext;
	SGraphicsPipelineKey  m_pipeline;
	QSize                 m_outputSize;
	SUIDisplayContext     m_output;
	uint32                m_deviceGeneration = 0;
	float                 m_density = 1.0f;
	bool                  m_recreateOutput = true;
};
}
