#pragma once

#include "GameUIView.h"
#include <GameUIControlSchema.h>

#include <Controls/EditorDialog.h>
#include <QCheckBox>
#include <QComboBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTabWidget>
#include <QTableWidget>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <cstring>
#include <functional>

namespace EditorGameUI
{
class CCanvasDebugPane final : public CEditorDialog
{
	using UI = Cry::GameUI::ICryGameUI;
	using Node = Cry::GameUI::SCanvasDebugNode;
	using Snapshot = Cry::GameUI::SCanvasDebugSnapshot;

public:
	CCanvasDebugPane(QWidget* parent, CanvasId preferred, std::function<void(CanvasId, const QByteArray&)> editBinding)
		: CEditorDialog("GameUICanvasDebug", parent), m_current(preferred), m_editBinding(std::move(editBinding))
	{
		setWindowTitle(tr("Game UI Live Inspector"));
		setAttribute(Qt::WA_DeleteOnClose);
		resize(840, 540);
		auto* content = new QVBoxLayout(this);
		auto* controls = new QHBoxLayout();
		content->addLayout(controls);
		m_canvases = new QComboBox(this);
		controls->addWidget(m_canvases, 1);
		m_record = new QCheckBox(tr("Record input and actions"), this);
		controls->addWidget(m_record);
		auto* pick = new QPushButton(tr("Select pointer target"), this);
		pick->setMinimumWidth(pick->fontMetrics().horizontalAdvance(pick->text()) + 24);
		controls->addWidget(pick);
		auto* tabs = new QTabWidget(this);
		content->addWidget(tabs, 1);
		auto* treePage = new QWidget(tabs);
		auto* treeLayout = new QVBoxLayout(treePage);
		m_tree = new QTreeWidget(treePage);
		m_tree->setHeaderLabels({ tr("Node"), tr("Visibility"), tr("Input"), tr("Size") });
		m_tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
		treeLayout->addWidget(m_tree, 1);
		m_details = new QLabel(treePage);
		m_details->setTextFormat(Qt::PlainText);
		m_details->setWordWrap(true);
		treeLayout->addWidget(m_details);
		tabs->addTab(treePage, tr("Live hierarchy"));
		m_trace = new QTreeWidget(tabs);
		m_trace->setRootIsDecorated(false);
		m_trace->setHeaderLabels({ tr("Time"), tr("Event"), tr("Target"), tr("Detail") });
		tabs->addTab(m_trace, tr("Event history"));
		auto* bindingPage = new QWidget(tabs);
		auto* bindingLayout = new QVBoxLayout(bindingPage);
		m_bindings = new QTreeWidget(bindingPage);
		m_bindings->setRootIsDecorated(false);
		m_bindings->setHeaderLabels({ tr("Node"), tr("C++ field"), tr("Type"), tr("Live value"), tr("Action") });
		m_bindings->setColumnWidth(0, 148);
		m_bindings->setColumnWidth(1, 148);
		bindingLayout->addWidget(m_bindings, 1);
		auto* edit = new QPushButton(tr("Edit selected binding…"), bindingPage);
		edit->setMinimumWidth(edit->fontMetrics().horizontalAdvance(edit->text()) + 24);
		bindingLayout->addWidget(edit, 0, Qt::AlignLeft);
		tabs->addTab(bindingPage, tr("Bindings and actions"));
		connect(m_record, &QCheckBox::toggled, this, [this](bool enabled)
		{
			if (UI* ui = GetGameUI())
				ui->SetCanvasTraceEnabled(m_current, enabled);
		});
		connect(m_canvases, qOverload<int>(&QComboBox::activated), this, [this](int index)
		{
			if (UI* ui = GetGameUI(); ui && m_record->isChecked())
				ui->SetCanvasTraceEnabled(m_current, false);
			m_current = m_canvases->itemData(index).toULongLong();
			Refresh();
		});
		connect(m_tree, &QTreeWidget::currentItemChanged, this, [this] { UpdateDetails(); });
		connect(pick, &QPushButton::clicked, this, [this]
		{
			if (m_lastPointerTarget.isEmpty())
				return;
			const auto node = std::find_if(m_nodes.begin(), m_nodes.end(), [this](const QTreeWidgetItem* row)
			{ return row->text(0) == m_lastPointerTarget; });
			if (node != m_nodes.end())
			{
				m_tabs->setCurrentIndex(0);
				m_tree->setCurrentItem(*node);
			}
		});
		connect(edit, &QPushButton::clicked, this, [this]
		{
			if (const auto* item = m_bindings->currentItem(); item && m_editBinding)
				m_editBinding(m_current, item->text(0).toUtf8());
		});
		m_tabs = tabs;
		auto* timer = new QTimer(this);
		connect(timer, &QTimer::timeout, this, [this] { Refresh(); });
		timer->start(250);
		Refresh();
	}

	~CCanvasDebugPane() override
	{
		if (UI* ui = GetGameUI(); ui && m_record->isChecked())
			ui->SetCanvasTraceEnabled(m_current, false);
	}

private:
	static QString Name(const string& value) { return QString::fromUtf8(value.c_str()); }

	static QString Value(const Cry::GameUI::SBindingValue& value)
	{
		using Cry::GameUI::EBindingType;
		switch (value.type)
		{
		case EBindingType::Text: return Name(value.text);
		case EBindingType::Number: return QString::number(value.number);
		case EBindingType::Toggle: return value.toggle ? tr("On") : tr("Off");
		}
		return {};
	}

	void Refresh()
	{
		UI* ui = GetGameUI();
		if (!ui)
			return;
		using Instance = std::pair<CanvasId, QString>;
		std::vector<Instance> instances;
		ui->VisitCanvasInstances([](CanvasId id, const char* source, void* context)
		{
			static_cast<std::vector<Instance>*>(context)->emplace_back(id,
				QString("%1 · %2").arg(id).arg(*source ? QString::fromUtf8(source) : tr("Preview")));
		}, &instances);
		std::sort(instances.begin(), instances.end());
		{
			const QSignalBlocker block(m_canvases);
			if (instances != m_instances)
			{
				m_canvases->clear();
				for (const auto& entry : instances)
					m_canvases->addItem(entry.second, QVariant::fromValue<qulonglong>(entry.first));
				int index = m_canvases->findData(QVariant::fromValue<qulonglong>(m_current));
				if (index < 0)
					index = m_canvases->count() - 1;
				m_canvases->setCurrentIndex(index);
				m_current = m_canvases->currentData().toULongLong();
				m_instances = std::move(instances);
			}
		}
		if (!ui->VisitCanvasDebugSnapshot(m_current, [](const Snapshot& snapshot, void* context)
		{
			static_cast<CCanvasDebugPane*>(context)->UpdateSnapshot(snapshot);
		}, this))
			UpdateSnapshot({});
	}

	void UpdateSnapshot(const Snapshot& snapshot)
	{
		m_pointerCaptured = snapshot.pointerCaptured;
		{
			const QSignalBlocker block(m_record);
			m_record->setChecked(snapshot.recording);
		}
		m_record->setEnabled(m_current != 0);
		if (m_displayed != m_current || m_nodes.size() != snapshot.nodes.size())
			RebuildNodes(snapshot);
		for (size_t index = 0; index < m_nodes.size(); ++index)
		{
			const auto& info = snapshot.nodes[index].inspection;
			const auto visible = info.visibility.effective;
			m_nodes[index]->setText(1, visible == Cry::GameUI::ENodeVisibility::Visible ? tr("Visible")
				: visible == Cry::GameUI::ENodeVisibility::Hidden ? tr("Hidden") : tr("Collapsed"));
			m_nodes[index]->setText(2, info.focused ? tr("Focused") : info.pressed ? tr("Pressed")
				: info.hovered ? tr("Pointer") : info.visibility.hitTestable ? tr("Hit test") : QString());
			m_nodes[index]->setText(3, QString("%1 × %2").arg(qRound(info.size.x)).arg(qRound(info.size.y)));
			m_nodes[index]->setData(0, Qt::UserRole, tr("Position %1, %2  ·  Clip %3, %4 (%5 × %6)\n%7")
				.arg(qRound(info.position.x)).arg(qRound(info.position.y)).arg(qRound(info.clipPosition.x)).arg(qRound(info.clipPosition.y))
				.arg(qRound(info.clipSize.x)).arg(qRound(info.clipSize.y)).arg(Name(info.asset)));
		}
		if (m_displayed != m_traceCanvas || snapshot.events.size() != m_eventCount
		    || (!snapshot.events.empty() && snapshot.events.back().time != m_lastEvent))
		{
			m_trace->clear();
			m_lastPointerTarget.clear();
			for (const auto& event : snapshot.events)
			{
				new QTreeWidgetItem(m_trace, { QString::number(event.time, 'f', 3), Name(event.event), Name(event.target), Name(event.detail) });
				if (std::strncmp(event.event.c_str(), "Pointer", 7) == 0 && !event.target.empty())
					m_lastPointerTarget = Name(event.target);
			}
			m_trace->scrollToBottom();
			m_traceCanvas = m_displayed;
			m_eventCount = snapshot.events.size();
			m_lastEvent = snapshot.events.empty() ? 0 : snapshot.events.back().time;
		}
		for (int index = 0; index < m_bindings->topLevelItemCount(); ++index)
		{
			auto* row = m_bindings->topLevelItem(index);
			const Node& node = snapshot.nodes[row->data(0, Qt::UserRole).toUInt()];
			row->setText(2, node.hasBindingValue ? QString::fromLatin1(Cry::GameUI::BindingTypeName(node.bindingValue.type)) : QString());
			row->setText(3, node.hasBindingValue ? Value(node.bindingValue) : QString());
		}
		UpdateDetails();
	}

	void RebuildNodes(const Snapshot& snapshot)
	{
		const QSignalBlocker block(m_tree);
		m_tree->clear();
		m_nodes.clear();
		m_bindings->clear();
		m_displayed = m_current;
		for (size_t index = 0; index < snapshot.nodes.size(); ++index)
		{
			const Node& node = snapshot.nodes[index];
			auto* row = node.parent >= 0 && node.parent < static_cast<int>(m_nodes.size())
				? new QTreeWidgetItem(m_nodes[node.parent]) : new QTreeWidgetItem(m_tree);
			row->setText(0, node.id.empty() ? tr("Unnamed control") : Name(node.id));
			m_nodes.push_back(row);
			if (!node.inspection.binding.empty() || !node.inspection.action.empty())
			{
				auto* binding = new QTreeWidgetItem(m_bindings, { Name(node.id), Name(node.inspection.binding), QString(), QString(), Name(node.inspection.action) });
				binding->setData(0, Qt::UserRole, static_cast<uint>(index));
			}
		}
		m_tree->expandToDepth(1);
	}

	void UpdateDetails()
	{
		const auto* row = m_tree->currentItem();
		m_details->setText(row ? row->data(0, Qt::UserRole).toString()
			: m_pointerCaptured ? tr("This canvas has pointer capture") : tr("Select a live control."));
	}

	CanvasId m_current = 0;
	CanvasId m_displayed = 0;
	CanvasId m_traceCanvas = 0;
	size_t m_eventCount = 0;
	double m_lastEvent = 0;
	std::function<void(CanvasId, const QByteArray&)> m_editBinding;
	std::vector<std::pair<CanvasId, QString>> m_instances;
	QString m_lastPointerTarget;
	bool m_pointerCaptured = false;
	std::vector<QTreeWidgetItem*> m_nodes;
	QComboBox* m_canvases = nullptr;
	QCheckBox* m_record = nullptr;
	QTreeWidget* m_tree = nullptr;
	QTreeWidget* m_trace = nullptr;
	QTreeWidget* m_bindings = nullptr;
	QTabWidget* m_tabs = nullptr;
	QLabel* m_details = nullptr;
};
}
