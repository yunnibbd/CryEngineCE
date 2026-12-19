// Preset authoring and viewport controls for the Environment Editor.
// Only edits to the preset participate in serialization and undo.
#pragma once

#include <CryRenderer/IRenderer.h>
#include <CryRenderer/PathTracingPreset.h>
#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QStandardItemModel>
#include <QTimer>
#include <QToolButton>
#include <QUndoStack>
#include <QVBoxLayout>
#include <functional>

class CPathTracingPanel final : public QWidget
{
	using Preset = CryPathTracing::Preset;
	using Status = CryPathTracing::PreviewStatus;
	using Phase = CryPathTracing::PreviewPhase;
	using Quality = Preset::ESampling;
	// The level undo manager marks the level dirty on every Accept(). These
	// changes belong only to the .env being edited. Keep history with that tab.
	class Edit final : public QUndoCommand
	{
	public:
		Edit(CPathTracingPanel& panel, const Preset& before, const Preset& after)
			: m_panel(panel), m_before(before), m_after(after) {}
		void undo() override { m_panel.m_edit(m_before); }
		void redo() override { m_panel.m_edit(m_after); }
	private:
		CPathTracingPanel& m_panel;
		Preset m_before, m_after;
	};
public:
	explicit CPathTracingPanel(std::function<void(const Preset&)> edit, QWidget* parent)
		: QWidget(parent), m_edit(std::move(edit))
	{
		m_history.setUndoLimit(100);
		setObjectName("pathTracingPanel");
		auto* layout = new QVBoxLayout(this);
		layout->setContentsMargins(4, 2, 4, 4);
		layout->setSpacing(4);
		m_header = new QToolButton();
		m_header->setObjectName("ptExpand");
		m_header->setText(tr("Path Tracing"));
		m_header->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
		m_header->setArrowType(Qt::RightArrow);
		m_header->setCheckable(true);
		m_header->setAutoRaise(true);
		m_header->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
		auto* header = new QHBoxLayout();
		header->addWidget(m_header, 1);
		for (auto* action : {m_history.createUndoAction(this, tr("Undo")), m_history.createRedoAction(this, tr("Redo"))})
		{
			addAction(action);
			auto* button = new QToolButton();
			button->setDefaultAction(action);
			button->setAutoRaise(true);
			button->hide();
			connect(m_header, &QToolButton::toggled, button, &QWidget::setVisible);
			header->addWidget(button);
		}
		layout->addLayout(header);

		m_scroll = new QScrollArea();
		m_scroll->setFrameShape(QFrame::NoFrame);
		m_scroll->setWidgetResizable(true);
		auto* body = new QWidget();
		m_form = new QFormLayout(body);
		m_form->setContentsMargins(4, 2, 6, 6);
		m_form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
		m_form->setRowWrapPolicy(QFormLayout::WrapLongRows);
		m_form->setVerticalSpacing(3);
		m_scroll->setWidget(body);
		m_scroll->setMinimumHeight(154);
		layout->addWidget(m_scroll, 1);
		m_scroll->hide();
		connect(m_header, &QToolButton::toggled, this, [this](bool open)
		{
			m_header->setArrowType(open ? Qt::DownArrow : Qt::RightArrow);
			m_scroll->setVisible(open);
			if (open) { UpdateStatus(); SyncControls(); }
		});

		m_use = Check("ptUsePreset", tr("Use preset settings"));
		m_use->setToolTip(tr("Editing a value enables the preset. Turn off to use console settings without losing your edits. Preview on/off is local to the viewport."));
		m_mode = Combo("ptMode", tr("Mode"));
		m_mode->addItem(tr("Progressive still"), 0);
		m_mode->addItem(tr("Real-time Vulkan"), 1);
		m_mode->addItem(tr("Real-time GPU Compute"), 2);
		m_mode->addItem(tr("Real-time DXR 1.1"), 3);
		m_device = Combo("ptDevice", tr("Device"));
		m_device->addItem(tr("Automatic"), 1);
		m_device->addItem(tr("GPU Compute"), 6);
		m_device->addItem(tr("CPU"), 2);
		m_device->addItem(tr("DXR 1.1"), 3);
		m_device->addItem(tr("Vulkan Ray Query"), 4);
		m_device->setToolTip(tr("Automatic tries hardware ray tracing, GPU Compute, then CPU. A specific device never silently falls back."));
		m_quality = Combo("ptQuality", tr("Quality"));
		m_quality->addItem(tr("Performance"), int(Quality::Performance));
		m_quality->addItem(tr("Balanced"), int(Quality::Balanced));
		m_quality->addItem(tr("Quality"), int(Quality::Quality));
		m_quality->addItem(tr("Cinematic"), int(Quality::Cinematic));
		m_quality->addItem(tr("Custom"), int(Quality::Custom));
		m_samples = Number("ptSamples", tr("Samples / pixel"), 1, 4096);
		m_samples->setToolTip(tr("Changing this number selects Custom. Stills accumulate up to 4096 samples. Live mode traces 1 to 4 new samples per frame."));
		m_reuse = Check("ptReuse", tr("Reuse indirect paths (ReSTIR GI)"));
		m_spatial = Check("ptSpatialGI", tr("Reuse neighbouring paths"));
		m_refine = Check("ptRefine", tr("Refine stable pixels at rest"));
		m_adaptive = Check("ptDynamic", tr("Dynamic tracing resolution"));
		m_target = Number("ptTargetFPS", tr("Target FPS"), 15, 240);
		m_min = Number("ptMinScale", tr("Minimum width (%)"), 25, 100);
		m_max = Number("ptMaxScale", tr("Maximum width (%)"), 25, 100);
		m_bounces = Number("ptBounces", tr("Bounces"), 1, 24);
		m_resolution = Combo("ptResolution", tr("Resolution"));
		m_resolution->addItem(tr("Match viewport"), 0);
		for (int w : {640, 960, 1280, 1920, 2560, 3840})
			m_resolution->addItem(tr("%1 px wide").arg(w), w);
		m_resolution->addItem(tr("Custom width"), -1);
		m_width = Number("ptWidth", tr("Width (px)"), 64, 4096);
		m_resolution->setToolTip(tr("The height follows the viewport aspect ratio."));
		m_texture = Combo("ptTexture", tr("Texture limit"));
		for (int size : {128, 256, 512, 1024})
			m_texture->addItem(tr("Up to %1 px").arg(size), size);
		m_texture->setToolTip(tr("Maximum diffuse map edge for software stills. Large scenes use a lower mip to stay within the snapshot budget."));
		m_filter = Combo("ptFilter", tr("Denoising"));
		m_filter->addItem(tr("Off"), 0);
		m_filter->addItem(tr("Compact 3 × 3"), 1);
		m_filter->addItem(tr("Edge-aware 5 × 5"), 2);
		m_liveFilter = Combo("ptLiveFilter", tr("Denoising"));
		m_liveFilter->addItem(tr("Off"), -1);
		m_liveFilter->addItem(tr("Built-in"), 0);
		m_liveFilter->addItem(tr("NRD REBLUR"), 1);
		m_liveFilter->addItem(tr("NRD RELAX"), 2);
		m_custom = Check("ptLighting", tr("Customize lighting and history"));
		m_data.values.Visit([this](float&, float lo, float hi, const char* key, const char* label)
		{
			auto* spin = new QDoubleSpinBox();
			spin->setObjectName(QString::fromLatin1(key));
			spin->setDecimals(2);
			spin->setRange(lo, hi);
			spin->setSingleStep(hi > 10.f ? 1. : .05);
			spin->setKeyboardTracking(false);
			m_form->addRow(tr(label), spin);
			m_lighting.push_back(spin);
			connect(spin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this,spin] { Changed(spin); });
		});

		m_status = new QLabel();
		m_status->setObjectName("ptStatus");
		m_status->setWordWrap(true);
		m_progress = new QProgressBar();
		m_progress->setObjectName("ptProgress");
		// The Sandbox theme renders the bar without its built-in text.
		m_progress->setTextVisible(false);
		m_count = new QLabel();
		m_count->setObjectName("ptSampleCount");
		m_eta = new QLabel();
		m_eta->setObjectName("ptRemaining");
		m_eta->setWordWrap(true);
		layout->addWidget(m_status);
		layout->addWidget(m_progress);
		auto* progressText = new QHBoxLayout();
		progressText->addWidget(m_count);
		progressText->addWidget(m_eta, 1);
		m_eta->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
		layout->addLayout(progressText);
		auto* actions = new QHBoxLayout();
		m_preview = new QPushButton(tr("Preview"));
		m_preview->setObjectName("ptPreview");
		m_refresh = new QPushButton(tr("Recapture Scene"));
		m_refresh->setObjectName("ptRecapture");
		actions->addWidget(m_preview);
		actions->addWidget(m_refresh);
		layout->addLayout(actions);
		connect(m_preview, &QPushButton::clicked, this, [this]
		{
			if (ICVar* var = gEnv->pConsole->GetCVar("r_PathTracing"))
				var->Set(var->GetIVal() ? 0 : PreviewMode());
			UpdateStatus();
		});
		connect(m_refresh, &QPushButton::clicked, this, [] {
			if (ICVar* var = gEnv->pConsole->GetCVar("r_PathTracingRefresh"))
				var->Set(var->GetIVal() ? 0 : 1);
		});
		m_poll.setInterval(200);
		connect(&m_poll, &QTimer::timeout, this, [this] { if (isVisible()) UpdateStatus(); });
		m_syncing = false;
		hide();
	}

	void Attach(const Preset* preset)
	{
		if (m_bound != preset)
		{
			m_history.clear();
			m_bound = preset;
		}
		const bool available = preset && gEnv->pRenderer && gEnv->pConsole->GetCVar("r_PathTracingStillFilter");
		setVisible(available);
		if (!available) { m_poll.stop(); return; }
		m_data = *preset;
		if (!m_data.authored)
		{
			// Seed old assets from the running preview without dirtying them.
			const int mode = Read("r_PathTracing");
			m_data.live = mode == 5 || mode == 7 || mode == 8;
			m_data.liveCompute = mode == 7;
			m_data.liveDXR = mode == 8;
			m_data.adaptive = Read("r_PathTracingDynamic")!=0;
			m_data.refineStill = Read("r_PathTracingRefineStill")!=0;
			m_data.spatialGI = Read("r_PathTracingSpatialGI")!=0;
			m_data.targetFPS = Read("r_PathTracingTargetFPS");
			m_data.minScale = Read("r_PathTracingMinScale");
			m_data.maxScale = Read("r_PathTracingMaxScale");
			if (mode > 0 && !m_data.live && mode<=6) m_data.device = Preset::EDevice(mode);
			m_data.width = Read("r_PathTracingWidth");
			m_data.bounces = Read("r_PathTracingBounces");
			m_data.stillSamples = Read("r_PathTracingSamples");
			m_data.quality = Quality::Custom;
			for (Quality q : {Quality::Performance, Quality::Balanced, Quality::Quality, Quality::Cinematic})
			{
				Preset check;
				check.quality = q;
				if (check.StillSamples()==m_data.stillSamples) m_data.quality=q;
			}
			m_data.liveDenoise = Read("r_PathTracingDenoise")!=0;
			m_data.liveFilter = Read("r_PathTracingDenoiser");
		}
		UpdateStatus();
		SyncControls();
		m_poll.start();
	}

private:
	bool event(QEvent* event) override
	{
		// Handle only shortcuts reaching this panel. An actively edited text
		// field can still handle its own undo first.
		if (event->type()==QEvent::ShortcutOverride || event->type()==QEvent::KeyPress)
		{
			const auto* key = static_cast<QKeyEvent*>(event);
			const bool undo = key->matches(QKeySequence::Undo);
			if (undo || key->matches(QKeySequence::Redo))
			{
				if (event->type()==QEvent::KeyPress)
				{
					if (undo) m_history.undo();
					else m_history.redo();
				}
				event->accept();
				return true;
			}
		}
		return QWidget::event(event);
	}

	int PreviewMode() const { return m_data.authored && !m_data.configured ? 1 : m_data.Mode(); }
	static int Read(const char* name)
	{
		ICVar* v = gEnv->pConsole->GetCVar(name);
		return v ? v->GetIVal() : 0;
	}
	QComboBox* Combo(const char* name, const QString& label)
	{
		auto* box = new QComboBox();
		box->setObjectName(name);
		box->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
		box->setMinimumContentsLength(12);
		m_form->addRow(label,box);
		connect(box, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this,box] { Changed(box); });
		return box;
	}
	QCheckBox* Check(const char* name, const QString& text)
	{
		auto* check = new QCheckBox(text);
		check->setObjectName(name);
		m_form->addRow(check);
		connect(check, &QCheckBox::toggled, this, [this,check] { Changed(check); });
		return check;
	}
	QSpinBox* Number(const char* name, const QString& label, int lo, int hi)
	{
		auto* field = new QSpinBox();
		field->setObjectName(name);
		field->setRange(lo,hi);
		field->setKeyboardTracking(false);
		m_form->addRow(label,field);
		connect(field, QOverload<int>::of(&QSpinBox::valueChanged), this, [this,field] { Changed(field); });
		return field;
	}
	void Row(QWidget* field, bool show)
	{
		field->setVisible(show);
		if (auto* label = m_form->labelForField(field)) label->setVisible(show);
	}
	static void Enable(QComboBox* box, int value, bool enabled)
	{
		auto* model = qobject_cast<QStandardItemModel*>(box->model());
		if (model)
			if (auto* item = model->item(box->findData(value))) item->setEnabled(enabled);
	}
	static void Select(QComboBox* box, int value) { box->setCurrentIndex(box->findData(value)); }
	void Changed(QWidget* from)
	{
		if (m_syncing || !m_bound) return;
		auto& p = m_data;
		p.authored = true;
		p.configured = from!=m_use || m_use->isChecked();
		if (from==m_mode)
		{
			p.live = m_mode->currentData().toInt()!=0;
			p.liveCompute = m_mode->currentData().toInt()==2;
			p.liveDXR = m_mode->currentData().toInt()==3;
		}
		else if (from==m_adaptive) p.adaptive = m_adaptive->isChecked();
		else if (from==m_spatial) p.spatialGI = m_spatial->isChecked();
		else if (from==m_refine) p.refineStill = m_refine->isChecked();
		else if (from==m_target) p.targetFPS = m_target->value();
		else if (from==m_min) p.minScale = qMin(p.maxScale,m_min->value());
		else if (from==m_max) p.maxScale = qMax(p.minScale,m_max->value());
		else if (from==m_device) p.device = Preset::EDevice(m_device->currentData().toInt());
		else if (from==m_quality)
		{
			auto& q = p.live ? p.sampling : p.quality;
			q = Quality(m_quality->currentData().toInt());
			if (q==Quality::Custom)
			{
				(p.live ? p.samples : p.stillSamples) = m_samples->value();
			}
		}
		else if (from==m_samples)
		{
			(p.live ? p.sampling : p.quality) = Quality::Custom;
			(p.live ? p.samples : p.stillSamples) = m_samples->value();
		}
		else if (from==m_reuse) p.reuseGI = m_reuse->isChecked();
		else if (from==m_bounces) p.bounces = m_bounces->value();
		else if (from==m_resolution)
		{
			const int width = m_resolution->currentData().toInt();
			if (width<0)
			{
				Row(m_width,true);
				m_width->setFocus();
				m_width->selectAll();
				return;
			}
			p.width = width;
		}
		else if (from==m_width) p.width = m_width->value();
		else if (from==m_texture) p.textureLimit = m_texture->currentData().toInt();
		else if (from==m_filter) p.filter = Preset::EFilter(m_filter->currentData().toInt());
		else if (from==m_liveFilter)
		{
			const int algorithm = m_liveFilter->currentData().toInt();
			p.liveDenoise = algorithm>=0;
			if (p.liveDenoise) p.liveFilter=algorithm;
		}
		else if (from==m_custom) p.custom = m_custom->isChecked();
		else
		{
			size_t i=0;
			p.values.Visit([&](float& value, float, float, const char*, const char*)
			{
				auto* field = m_lighting[i++];
				if (from==field) { value = float(field->value()); p.custom = true; }
			});
		}
		p.stillSamples = p.StillSamples();
		m_history.push(new Edit(*this, *m_bound, p));
	}

	void SyncControls()
	{
		m_syncing = true;
		const auto& p = m_data;
		m_use->setChecked(p.configured);
		Select(m_mode, p.live ? (p.liveCompute ? 2 : p.liveDXR ? 3 : 1) : 0);
		Select(m_device,int(p.device));
		Row(m_device,!p.live);
		const auto quality = p.live ? p.sampling : p.quality;
		Select(m_quality,int(quality));
		m_samples->setMaximum(p.live ? 4 : 4096);
		int spp = p.StillSamples();
		if (p.live)
		{
			switch (quality)
			{
			case Quality::Performance: spp=1; break;
			case Quality::Balanced: spp=Read("r_PathTracingLiveSamples"); break;
			case Quality::Quality: spp=2; break;
			case Quality::Cinematic: spp=4; break;
			case Quality::Custom: spp=p.samples; break;
			}
		}
		m_samples->setValue(spp);
		m_samples->setSuffix(p.live ? tr(" / frame") : QString());
		m_reuse->setChecked(p.reuseGI);
		Row(m_reuse,p.live && quality==Quality::Custom);
		m_spatial->setChecked(p.spatialGI);
		m_refine->setChecked(p.refineStill);
		m_adaptive->setChecked(p.adaptive);
		m_target->setValue(p.targetFPS);
		m_min->setValue(p.minScale);
		m_max->setValue(p.maxScale);
		Row(m_spatial,p.live && quality!=Quality::Performance && (quality!=Quality::Custom || p.reuseGI));
		Row(m_refine,p.live && p.liveDenoise);
		Row(m_adaptive,p.live);
		for (auto* field : {m_target,m_min,m_max}) Row(field,p.live && p.adaptive);
		m_bounces->setMaximum(p.live ? 8 : 24);
		m_bounces->setValue(p.bounces);
		const bool manualWidth = m_resolution->findData(p.width)<0;
		Select(m_resolution,manualWidth ? -1 : p.width);
		m_width->setValue(p.width ? p.width : 1280);
		Row(m_width,manualWidth);
		Select(m_filter,int(p.filter));
		Select(m_liveFilter,p.liveDenoise ? ((p.liveCompute || p.liveDXR) ? 0 : p.liveFilter) : -1);
		Enable(m_liveFilter,1,m_nrd && !p.liveCompute && !p.liveDXR);
		Enable(m_liveFilter,2,m_nrd && !p.liveCompute && !p.liveDXR);
		const bool software = !p.live && (p.device==Preset::EDevice::Compute || p.device==Preset::EDevice::CPU ||
			(p.device==Preset::EDevice::Auto && !(m_modes & (BIT(3)|BIT(4)))));
		Select(m_texture, p.textureLimit);
		Row(m_texture,software);
		Row(m_filter,software);
		Row(m_liveFilter,p.live);
		m_custom->setChecked(p.custom);
		m_custom->setText(p.live ? tr("Customize lighting and history") : tr("Customize lighting"));
		size_t i=0;
		auto display = p.custom ? p.values : CryPathTracing::LiveEnvironment{};
		display.Visit([&](float& value, float, float, const char* key, const char*)
		{
			auto* field = m_lighting[i++];
			field->setValue(value);
			const bool history = strstr(key,"History") || strstr(key,"Detail");
			const bool indirect = strstr(key,"Indirect")!=nullptr;
			const bool strength = strstr(key,"Denoise")!=nullptr;
			const bool exposure = strstr(key,"Exposure")!=nullptr;
			const bool filterActive = p.live ? p.liveDenoise : software && p.filter!=Preset::EFilter::Off;
			Row(field, exposure || (strength ? filterActive :
				p.custom && (!history || p.live) && (!indirect || p.live || software)));
		});
		m_syncing = false;
	}

	void UpdateStatus()
	{
		Status s;
		gEnv->pRenderer->EF_Query(EFQ_GetPathTracingPreview,s);
		if (m_modes!=s.modes || m_nrd!=s.nrd)
		{
			m_modes = s.modes;
			for (int i : {1,2,3,4,6}) Enable(m_device,i,(m_modes & BIT(i))!=0);
			Enable(m_mode,1,(m_modes & BIT(5))!=0);
			Enable(m_mode,2,(m_modes & BIT(7))!=0);
			Enable(m_mode,3,(m_modes & BIT(8))!=0);
			m_nrd = s.nrd;
			Enable(m_liveFilter,1,m_nrd && !m_data.liveCompute && !m_data.liveDXR);
			Enable(m_liveFilter,2,m_nrd && !m_data.liveCompute && !m_data.liveDXR);
		}
		const int active = Read("r_PathTracing");
		const bool supported = (m_modes & BIT(PreviewMode()))!=0;
		m_preview->setText(active ? tr("Stop preview") : tr("Start preview"));
		m_preview->setEnabled(active || supported);
		m_refresh->setEnabled(active && supported);
		const bool showProgress = active && active!=5 && active!=7 && s.target && s.phase!=Phase::Off &&
			s.phase!=Phase::Live && s.phase!=Phase::Failed;
		m_progress->setVisible(showProgress);
		m_count->setVisible(showProgress);
		m_eta->setVisible(showProgress && (s.phase==Phase::Sampling || s.phase==Phase::Complete));
		if (!m_eta->isVisible()) m_eta->clear();
		if (showProgress)
		{
			m_count->setText(tr("%1 / %2 spp   %3%").arg(s.completed).arg(s.target).arg(100*s.completed/s.target));
			m_progress->setRange(0,int(s.target));
			m_progress->setValue(int(s.completed));
		}
		if (!active)
		{
			m_status->setText(!supported ? tr("Selected device unavailable on this computer") :
				m_data.authored && !m_data.configured ? tr("Raster view · preset disabled") : tr("Raster view"));
			return;
		}
		const QString device = s.device==8 ? tr("DXR Live") : s.device==7 ? tr("Compute Live") : s.device==6 ? tr("GPU Compute") : s.device==5 ? tr("Vulkan Live") :
			s.device==4 ? tr("Vulkan") : s.device==3 ? tr("DXR") : s.device==2 ? tr("CPU") : tr("Path tracing");
		QString status;
		switch (s.phase)
		{
		case Phase::Off:
		case Phase::Waiting:   status=tr("Waiting for a stable view"); break;
		case Phase::Capturing: status=tr("Capturing scene…"); break;
		case Phase::Building:  status=tr("Preparing renderer…"); break;
		case Phase::Failed:
			if (s.device==7 && !(m_modes & BIT(7)))
				status=tr("Compute Live requires D3D11 and a compatible GPU. Raster retained.");
			else if (s.device==7 && uint32(s.deviceError)==0x8007000eu)
				status=tr("Not enough GPU memory. Reduce tracing width. Raster retained.");
			else if (s.deviceError)
				status=tr("Preview failed (0x%1). Raster retained. See Console.").arg(uint32(s.deviceError),8,16,QChar('0'));
			else
				status=tr("Preview failed. Raster retained. See Console.");
			break;
		case Phase::Live:
			status=tr("%1 · %2 spp / frame").arg(device).arg(s.target);
			if (s.internalWidth)
				status+=tr(" · %1 × %2 · %3 FPS · still history %4").arg(s.internalWidth).arg(s.internalHeight)
					.arg(s.liveFPS,0,'f',1).arg(s.historyFrames);
			if (s.adapter[0])
				status+=tr("\n%1").arg(QString::fromUtf8(s.adapter));
			if (s.hostTransfer)
				status+=tr(" · CPU transfer");
			break;
		case Phase::Sampling:
		case Phase::Complete:
			status=tr("%1 · %2 × %3").arg(device).arg(s.width).arg(s.height);
			if (s.phase==Phase::Complete) m_eta->setText(tr("Complete"));
			else if (s.completed==s.target) m_eta->setText(tr("Resolving image…"));
			else if (s.remainingSeconds<0) m_eta->setText(tr("Estimating…"));
			else
			{
				const int secs = int(ceilf(s.remainingSeconds));
				m_eta->setText(tr("About %1:%2 left").arg(secs/60).arg(secs%60,2,10,QLatin1Char('0')));
			}
			break;
		}
		m_status->setText(status);
	}

	std::function<void(const Preset&)> m_edit;
	QUndoStack m_history;
	const Preset* m_bound = nullptr;
	Preset m_data;
	bool m_syncing = true;
	uint32 m_modes = 0;
	QTimer m_poll;
	QToolButton* m_header;
	QScrollArea* m_scroll;
	QFormLayout* m_form;
	QCheckBox *m_use, *m_reuse, *m_custom;
	QCheckBox *m_adaptive, *m_refine, *m_spatial;
	QSpinBox *m_target, *m_min, *m_max;
	bool m_nrd = false;
	QComboBox *m_mode, *m_device, *m_quality, *m_resolution, *m_texture, *m_filter, *m_liveFilter;
	QSpinBox *m_samples, *m_width, *m_bounces;
	std::vector<QDoubleSpinBox*> m_lighting;
	QLabel *m_status, *m_count, *m_eta;
	QProgressBar* m_progress;
	QPushButton *m_preview, *m_refresh;
};
