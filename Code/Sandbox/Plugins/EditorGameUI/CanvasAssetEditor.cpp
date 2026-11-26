#include "StdAfx.h"
#include "GameUIView.h"

#include <AssetSystem/AssetEditor.h>
#include <AssetSystem/AssetType.h>
#include <AssetSystem/Browser/AssetBrowserDialog.h>
#include <AssetSystem/EditableAsset.h>
#include <DragDrop.h>
#include <IUndoObject.h>
#include <PathUtils.h>
#include <QSearchBox.h>
#include <QtViewPane.h>

#include <QDataStream>
#include <QColorDialog>
#include <QComboBox>
#include <QDoubleValidator>
#include <QDragEnterEvent>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QFont>
#include <QFrame>
#include <QHeaderView>
#include <QLabel>
#include <QListWidget>
#include <QLineEdit>
#include <QMimeData>
#include <QMenu>
#include <QPointer>
#include <QPixmap>
#include <QPushButton>
#include <QSaveFile>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStyledItemDelegate>
#include <QTabBar>
#include <QTableWidget>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <cstring>
#include <functional>
#include <map>

namespace
{
using namespace EditorGameUI;

constexpr char EditorName[] = "Game UI Canvas Editor";
constexpr char CanvasType[] = "GameUICanvas";
constexpr char WidgetType[] = "GameUIWidget";
constexpr char StyleType[] = "GameUIStyle";
constexpr char ElementMime[] = "application/x-crygameui-element";
const char* const ElementTags[] = { "Panel", "Label", "Button", "ToggleButton", "ProgressBar", "TextField", "List",
                                  "Slider", "Dropdown", "Tabs", "Scrollbar", "Image" };

using TNodePath = QVector<int>;

constexpr int FollowSelectionPreview = 0;
constexpr int RuntimeDefaultsPreview = 1;

QLabel* SectionTitle(const QString& text)
{
	auto* label = new QLabel(text);
	QFont font = label->font();
	font.setBold(true);
	label->setFont(font);
	return label;
}

QFrame* WorkPanel()
{
	auto* panel = new QFrame();
	panel->setFrameShape(QFrame::StyledPanel);
	return panel;
}

TNodePath ItemPath(const QTreeWidgetItem* item)
{
	TNodePath path;
	if (item)
		for (const QVariant& index : item->data(0, Qt::UserRole).toList())
			path.push_back(index.toInt());
	return path;
}

bool ContainsPath(const TNodePath& parent, const TNodePath& child)
{
	return parent.size() <= child.size() && std::equal(parent.begin(), parent.end(), child.begin());
}

XmlNodeRef NodeAt(const XmlNodeRef& root, const TNodePath& path)
{
	XmlNodeRef node = root;
	for (const int index : path)
	{
		if (!node || index < 0 || index >= node->getChildCount())
			return {};
		node = node->getChild(index);
	}
	return node;
}

bool FindPath(const XmlNodeRef& root, const std::function<bool(const XmlNodeRef&)>& match, TNodePath& path)
{
	if (match(root))
		return true;
	for (int i = 0; i < root->getChildCount(); ++i)
	{
		path.push_back(i);
		if (FindPath(root->getChild(i), match, path))
			return true;
		path.pop_back();
	}
	return false;
}

class CLayoutTree final : public QTreeWidget
{
public:
	std::function<void(const QList<QTreeWidgetItem*>&, QTreeWidgetItem*, int)> moveNodes;

protected:
	void dropEvent(QDropEvent* event) override
	{
		if (event->source() != this || !moveNodes)
			return;
		QTreeWidgetItem* target = itemAt(event->pos());
		const int side = dropIndicatorPosition() == AboveItem ? -1 : dropIndicatorPosition() == BelowItem ? 1 : 0;
		moveNodes(selectedItems(), target, side);
		event->acceptProposedAction();
	}
};

class CPropertyDelegate final : public QStyledItemDelegate
{
public:
	using QStyledItemDelegate::QStyledItemDelegate;

	QWidget* createEditor(QWidget* parent, const QStyleOptionViewItem& option, const QModelIndex& index) const override
	{
		const QString name = index.sibling(index.row(), 0).data(Qt::UserRole).toString();
		QStringList items;
		if (name == "layout") items = QStringList{ "", "absolute", "horizontal", "vertical", "grid", "overlay", "scroll" };
		if (name == "scale") items = QStringList{ "", "fit", "expand", "pixel" };
		if (name == "bindType") items = QStringList{ "", "text", "number", "toggle" };
		if (name == "easing") items = QStringList{ "", "linear", "easeIn", "easeOut", "smooth" };
		if (name == "hidden" || name == "disabled" || name == "checked" || name == "clip" || name == "animateOnShow")
			items = QStringList{ "", "0", "1" };
		if (items.isEmpty())
		{
			QWidget* editor = QStyledItemDelegate::createEditor(parent, option, index);
			if (auto* input = qobject_cast<QLineEdit*>(editor))
				if (name == "gap" || name == "fontSize" || name == "time" || name == "flex" || name == "rowHeight" || name == "fadeIn")
					input->setValidator(new QDoubleValidator(0, 8192, 4, input));
			return editor;
		}
		auto* control = new QComboBox(parent);
		control->addItems(items);
		return control;
	}

	void setEditorData(QWidget* editor, const QModelIndex& index) const override
	{
		if (auto* combo = qobject_cast<QComboBox*>(editor))
			combo->setCurrentText(index.data(Qt::EditRole).toString());
		else
			QStyledItemDelegate::setEditorData(editor, index);
	}

	void setModelData(QWidget* editor, QAbstractItemModel* model, const QModelIndex& index) const override
	{
		if (auto* combo = qobject_cast<QComboBox*>(editor))
			model->setData(index, combo->currentText());
		else
			QStyledItemDelegate::setModelData(editor, model, index);
	}
};

bool SaveDocument(const XmlNodeRef& document, const string& path)
{
	QSaveFile file(QString::fromUtf8(PathUtil::Make(PathUtil::GetGameProjectAssetsPath(), path).c_str()));
	const XmlString xml = document->getXML();
	return file.open(QIODevice::WriteOnly) && file.write(xml.c_str(), xml.size()) == xml.size() && file.commit();
}

class CGameUIAssetType : public CAssetType
{
public:
	bool CanBeCreated() const override { return true; }
	bool CanBeEdited() const override { return true; }
	CAssetEditor* Edit(CAsset* asset) const override { return CAssetEditor::OpenAssetForEdit(EditorName, asset); }

protected:
	CryIcon GetIconInternal() const override { return CryIcon("icons:General/File.ico"); }

	bool OnCreate(INewAsset& asset, const SCreateParams*) const override
	{
		const bool widget = std::strcmp(GetTypeName(), WidgetType) == 0;
		const bool styles = std::strcmp(GetTypeName(), StyleType) == 0;
		const string path = PathUtil::RemoveExtension(asset.GetMetadataFile());
		const XmlNodeRef document = gEnv->pSystem->CreateXmlNode(styles ? "Styles" : "Canvas");
		document->setAttr("version", 2);
		if (!styles)
		{
			document->setAttr("size", widget ? Vec2(320, 64) : Vec2(1280, 720));
			document->setAttr("backdrop", widget ? "#00000000" : "#192233");
		}
		if (!SaveDocument(document, path))
			return false;
		asset.AddFile(path);
		return true;
	}
};

class CCanvasAssetType final : public CGameUIAssetType
{
public:
	DECLARE_ASSET_TYPE_DESC(CCanvasAssetType);
	const char* GetTypeName() const override { return CanvasType; }
	const char* GetUiTypeName() const override { return "Game UI Canvas"; }
	const char* GetFileExtension() const override { return "uicanvas"; }
};

class CWidgetAssetType final : public CGameUIAssetType
{
public:
	DECLARE_ASSET_TYPE_DESC(CWidgetAssetType);
	const char* GetTypeName() const override { return WidgetType; }
	const char* GetUiTypeName() const override { return "Game UI Widget"; }
	const char* GetFileExtension() const override { return "uiwidget"; }
};

class CStyleAssetType final : public CGameUIAssetType
{
public:
	DECLARE_ASSET_TYPE_DESC(CStyleAssetType);
	const char* GetTypeName() const override { return StyleType; }
	const char* GetUiTypeName() const override { return "Game UI Style Sheet"; }
	const char* GetFileExtension() const override { return "uistyle"; }
};

class CElementPalette final : public QListWidget
{
public:
	CElementPalette()
	{
		for (const char* tag : ElementTags)
			addItem(QString::fromLatin1(tag));
		setDragEnabled(true);
		setSpacing(2);
	}

protected:
	QMimeData* mimeData(const QList<QListWidgetItem*> items) const override
	{
		auto* data = new QMimeData();
		if (!items.isEmpty())
			data->setData(ElementMime, items.front()->text().toLatin1());
		return data;
	}
};

QByteArray WidgetPath(const QMimeData* mime)
{
	auto* data = CDragDropData::FromMimeData(mime);
	if (!data->HasCustomData("Assets"))
		return {};
	QDataStream stream(data->GetCustomData("Assets"));
	QVector<quintptr> pointers;
	stream >> pointers;
	if (pointers.size() != 1 || !pointers.front())
		return {};
	const auto* asset = reinterpret_cast<const CAsset*>(pointers.front());
	if (std::strcmp(asset->GetType()->GetTypeName(), WidgetType) != 0 || asset->GetFilesCount() != 1)
		return {};
	return QByteArray(asset->GetFile(0));
}

class CAuthoringView final : public CGameUIView
{
public:
	explicit CAuthoringView(QWidget* parent) : CGameUIView(parent) { setAcceptDrops(true); }

	std::function<void(const QByteArray&, const QByteArray&, const QPointF&)> onDrop;
	std::function<void(const QPointF&)> onSelect;
	bool interact = false;

protected:
	void dragEnterEvent(QDragEnterEvent* event) override
	{
		if (event->mimeData()->hasFormat(ElementMime) || !WidgetPath(event->mimeData()).isEmpty())
			event->acceptProposedAction();
	}

	void dropEvent(QDropEvent* event) override
	{
		const QByteArray widget = WidgetPath(event->mimeData());
		const QByteArray tag = widget.isEmpty() ? event->mimeData()->data(ElementMime) : QByteArray("Instance");
		if (!tag.isEmpty() && onDrop)
		{
			onDrop(tag, widget, event->posF());
			event->acceptProposedAction();
		}
	}

	void mousePressEvent(QMouseEvent* event) override
	{
		if (interact)
			CGameUIView::mousePressEvent(event);
		else if (event->button() == Qt::LeftButton && onSelect)
			onSelect(event->localPos());
	}

	void mouseReleaseEvent(QMouseEvent* event) override
	{
		if (interact)
			CGameUIView::mouseReleaseEvent(event);
	}

	void mouseMoveEvent(QMouseEvent* event) override
	{
		if (interact)
			CGameUIView::mouseMoveEvent(event);
	}
};

class CCanvasAssetEditor final : public CAssetEditor
{
	class CDocumentUndo final : public IUndoObject
	{
	public:
		CDocumentUndo(CCanvasAssetEditor& editor, const XmlNodeRef& before, const XmlNodeRef& after,
		              const TNodePath& afterSelection, const char* description)
			: m_editor(&editor), m_before(before), m_after(after), m_beforeSelection(editor.m_selection),
			  m_afterSelection(afterSelection), m_description(description), m_session(editor.m_session)
		{}

		const char* GetDescription() override { return m_description.c_str(); }
		void Undo(bool) override { Restore(m_before, m_beforeSelection); }
		void Redo() override { Restore(m_after, m_afterSelection); }

	private:
		void Restore(const XmlNodeRef& document, const TNodePath& selection)
		{
			if (m_editor && m_editor->m_session == m_session)
				m_editor->SetDocument(document, selection);
		}

		QPointer<CCanvasAssetEditor> m_editor;
		XmlNodeRef m_before;
		XmlNodeRef m_after;
		TNodePath m_beforeSelection;
		TNodePath m_afterSelection;
		string m_description;
		uint64 m_session;
	};

public:
	const char* GetEditorName() const override { return EditorName; }

	CCanvasAssetEditor() : CAssetEditor(QStringList{ CanvasType, WidgetType, StyleType })
	{
		auto* workspace = new QWidget();
		auto* layout = new QVBoxLayout(workspace);
		layout->setContentsMargins(10, 8, 10, 8);
		layout->setSpacing(8);
		auto* actions = new QHBoxLayout();
		auto* save = new QPushButton(tr("Save"));
		auto* undo = new QPushButton(tr("Undo"));
		auto* redo = new QPushButton(tr("Redo"));
		auto* test = new QPushButton(tr("Test Input"));
		auto* addOverride = new QPushButton(tr("Add Child"));
		auto* duplicate = new QPushButton(tr("Duplicate"));
		auto* remove = new QPushButton(tr("Delete"));
		addOverride->setToolTip(tr("Add a choice, template override or animation key to the selected node."));
		test->setCheckable(true);
		for (auto* button : { save, undo, redo, addOverride, duplicate, remove })
			actions->addWidget(button);
		actions->addStretch();
		actions->addWidget(test);
		layout->addLayout(actions);
		auto* previewOptions = new QHBoxLayout();
		m_groups = new QComboBox();
		m_groups->setToolTip(tr("Preview a canvas group"));
		m_groups->setMinimumContentsLength(12);
		m_groups->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
		auto* aspect = new QComboBox();
		aspect->addItem(tr("Fit canvas"), -1.0f);
		aspect->addItem(tr("Fill pane"), 0.0f);
		aspect->addItem("16:9", 16.0f / 9.0f);
		aspect->addItem("4:3", 4.0f / 3.0f);
		aspect->addItem("21:9", 21.0f / 9.0f);
		aspect->addItem("9:16", 9.0f / 16.0f);
		aspect->setToolTip(tr("Choose a preview aspect ratio"));
		previewOptions->addWidget(aspect);
		auto* dpi = new QComboBox();
		dpi->addItems({ "100%", "125%", "150%", "200%" });
		dpi->setToolTip(tr("Preview density"));
		previewOptions->addWidget(dpi);
		auto* overlay = new QPushButton(tr("Layout"));
		overlay->setCheckable(true);
		overlay->setToolTip(tr("Show layout bounds, pointer hit and keyboard focus"));
		previewOptions->addWidget(overlay);
		auto* more = new QPushButton(tr("More"));
		more->setToolTip(tr("Preview languages, mock data and animations."));
		auto* previewMenu = new QMenu(more);
		auto* languageMenu = previewMenu->addMenu(tr("Language"));
		for (const auto& locale : { qMakePair(tr("Project language"), QString()),
		                            qMakePair(tr("English"), QString("en")),
		                            qMakePair(QString::fromUtf8("简体中文"), QString("zh-CN")) })
			languageMenu->addAction(locale.first, this, [this, value = locale.second]
			{
				m_locale = value.toUtf8();
				if (ICryGameUI* ui = GetGameUI())
					ui->SetCanvasLocale(m_view->GetCanvas(), m_locale.constData());
			});
		previewMenu->addAction(tr("Mock selected control"), this, [this] { MockSelection(); });
		previewMenu->addAction(tr("Play selected animation"), this, [this] { PreviewAnimation(false); });
		previewMenu->addAction(tr("Reverse selected animation"), this, [this] { PreviewAnimation(true); });
		previewMenu->addSeparator();
		previewMenu->addAction(tr("Add translation"), this, [this] { AddTranslation(); });
		more->setMenu(previewMenu);
		previewOptions->addWidget(more);
		previewOptions->addStretch();

		auto* panes = new QSplitter(Qt::Horizontal);
		panes->setChildrenCollapsible(false);
		panes->setHandleWidth(7);
		auto* navigation = new QSplitter(Qt::Vertical);
		navigation->setChildrenCollapsible(false);
		navigation->setHandleWidth(6);
		auto* hierarchyPanel = WorkPanel();
		auto* hierarchyLayout = new QVBoxLayout(hierarchyPanel);
		hierarchyLayout->setContentsMargins(8, 8, 8, 8);
		hierarchyLayout->addWidget(SectionTitle(tr("Hierarchy")));
		auto* treeSearch = new QSearchBox();
		treeSearch->setPlaceholderText(tr("Find a node…"));
		treeSearch->EnableContinuousSearch(true);
		hierarchyLayout->addWidget(treeSearch);
		auto* palettePanel = WorkPanel();
		auto* paletteLayout = new QVBoxLayout(palettePanel);
		paletteLayout->setContentsMargins(8, 8, 8, 8);
		paletteLayout->addWidget(SectionTitle(tr("Controls")));
		auto* palette = new CElementPalette();
		palette->setToolTip(tr("Drag a control onto the canvas or double-click to add it."));
		paletteLayout->addWidget(palette, 1);
		m_layers = new CLayoutTree();
		m_layers->setHeaderHidden(true);
		m_layers->setIndentation(13);
		m_layers->setUniformRowHeights(true);
		m_layers->setSelectionMode(QAbstractItemView::ExtendedSelection);
		m_layers->setDragDropMode(QAbstractItemView::InternalMove);
		hierarchyLayout->addWidget(m_layers, 1);
		navigation->addWidget(hierarchyPanel);
		navigation->addWidget(palettePanel);
		navigation->setSizes({ 420, 190 });
		navigation->setStretchFactor(0, 1);
		panes->addWidget(navigation);

		auto* previewPanel = WorkPanel();
		auto* previewLayout = new QVBoxLayout(previewPanel);
		previewLayout->setContentsMargins(8, 8, 8, 8);
		auto* previewBar = new QHBoxLayout();
		previewBar->addWidget(SectionTitle(tr("Preview")));
		previewBar->addWidget(m_groups);
		previewBar->addStretch();
		m_previewReadout = new QLabel();
		previewBar->addWidget(m_previewReadout);
		previewLayout->addLayout(previewBar);
		previewLayout->addLayout(previewOptions);
		auto* previewHost = new QWidget();
		previewHost->setBackgroundRole(QPalette::Dark);
		previewHost->setAutoFillBackground(true);
		previewHost->setMinimumSize(250, 140);
		m_view = new CAuthoringView(previewHost);
		m_view->setMinimumSize(1, 1);
		m_view->hide();
		previewLayout->addWidget(previewHost, 1);
		panes->addWidget(previewPanel);

		auto* inspector = WorkPanel();
		auto* inspectorLayout = new QVBoxLayout(inspector);
		inspectorLayout->setContentsMargins(8, 8, 8, 8);
		inspectorLayout->addWidget(SectionTitle(tr("Inspector")));
		m_selectedNode = new QLabel();
		inspectorLayout->addWidget(m_selectedNode);
		m_propertyPages = new QTabBar();
		m_propertyPages->setExpanding(true);
		m_propertyPages->addTab(tr("Layout"));
		m_propertyPages->addTab(tr("Appearance"));
		m_propertyPages->addTab(tr("Behavior"));
		inspectorLayout->addWidget(m_propertyPages);
		m_properties = new QTableWidget();
		m_properties->setColumnCount(2);
		m_properties->setHorizontalHeaderLabels({ tr("Property"), tr("Value") });
		m_properties->horizontalHeader()->setStretchLastSection(true);
		m_properties->horizontalHeader()->resizeSection(0, 105);
		m_properties->verticalHeader()->hide();
		m_properties->verticalHeader()->setDefaultSectionSize(26);
		m_properties->setShowGrid(false);
		m_properties->setMinimumWidth(164);
		m_properties->setItemDelegateForColumn(1, new CPropertyDelegate(m_properties));
		inspectorLayout->addWidget(m_properties, 1);
		panes->addWidget(inspector);
		panes->setSizes({ 212, 560, 276 });
		panes->setStretchFactor(1, 1);
		layout->addWidget(panes, 1);
		m_status = new QLabel();
		m_status->setWordWrap(true);
		m_status->setText(tr("Open a Game UI asset from the Asset Browser."));
		layout->addWidget(m_status);
		auto* content = new QVBoxLayout();
		content->setContentsMargins(0, 0, 0, 0);
		content->addWidget(workspace);
		SetContent(content);
		resize(1240, 790);

		connect(save, &QPushButton::clicked, this, [this] { OnSave(); });
		connect(undo, &QPushButton::clicked, this, [] { GetIEditor()->GetIUndoManager()->Undo(); });
		connect(redo, &QPushButton::clicked, this, [] { GetIEditor()->GetIUndoManager()->Redo(); });
		connect(test, &QPushButton::toggled, this, [this](bool on) { m_view->interact = on; });
		connect(addOverride, &QPushButton::clicked, this, [this] { AddOverride(); });
		connect(duplicate, &QPushButton::clicked, this, [this] { DuplicateSelection(); });
		connect(remove, &QPushButton::clicked, this, [this] { DeleteSelection(); });
		connect(m_propertyPages, &QTabBar::currentChanged, this, [this](int) { RefreshProperties(); });
		treeSearch->SetSearchFunction([this](const QString& text)
		{
			m_treeFilter = text;
			FilterHierarchy();
		});
		connect(m_groups, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) { RefreshPreview(); });
		connect(dpi, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int index)
		{
			const float densities[] = { 1.0f, 1.25f, 1.5f, 2.0f };
			m_view->SetPreviewDensity(densities[index]);
		});
		connect(overlay, &QPushButton::toggled, this, [this](bool enabled)
		{
			m_overlay = enabled;
			UpdateOverlay();
		});
		m_layers->moveNodes = [this](const QList<QTreeWidgetItem*>& items, QTreeWidgetItem* target, int side)
		{
			MoveSelection(items, target, side);
		};
		connect(palette, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item)
		{
			AddElement(item->text().toLatin1(), {}, QPointF(m_view->width() / 2, m_view->height() / 2));
		});
		connect(m_layers, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem* current, QTreeWidgetItem*)
		{
			m_selection = ItemPath(current);
			RefreshProperties();
			if (m_document && (m_document->isTag("Styles") || PreviewGroup() != m_shownGroup))
				RefreshPreview();
			else
				UpdateOverlay();
		});
		connect(m_properties, &QTableWidget::itemChanged, this, [this](QTableWidgetItem* item)
		{
			if (item->column() != 1 || !m_document)
				return;
			const QByteArray name = m_properties->item(item->row(), 0)->data(Qt::UserRole).toString().toLatin1();
			const QByteArray value = item->text().toUtf8();
			const XmlNodeRef edited = m_document->clone();
			XmlNodeRef node = NodeAt(edited, m_selection);
			if (!node)
				return;
			if (value.isEmpty() && (name != "text" || !node->isTag("Override")))
				node->delAttr(name.constData());
			else
				node->setAttr(name.constData(), value.constData());
			Commit(edited, m_selection, "Edit Game UI property");
		});
		connect(m_properties, &QTableWidget::cellDoubleClicked, this, [this](int row, int column)
		{
			if (column == 0)
				PickProperty(row);
		});

		m_view->onDrop = [this](const QByteArray& tag, const QByteArray& path, const QPointF& point) { AddElement(tag, path, point); };
		m_view->onSelect = [this](const QPointF& point) { SelectAt(point); };
		auto* timer = new QTimer(this);
		connect(timer, &QTimer::timeout, this, [this, aspect, previewHost]
		{
			if (!m_view->GetCanvas())
				return;

			float ratio = aspect->currentData().toFloat();
			if (ratio < 0.0f)
				ratio = m_previewSize.y > 0.0f ? m_previewSize.x / m_previewSize.y : 16.0f / 9.0f;
			QSize size = previewHost->contentsRect().size();
			if (!size.isEmpty())
			{
				if (ratio > 0.0f)
				{
					size = QSize(std::max(1, static_cast<int>(std::min<float>(size.width(), size.height() * ratio))),
					             std::max(1, static_cast<int>(std::min<float>(size.height(), size.width() / ratio))));
				}
				const QRect geometry(QPoint((previewHost->width() - size.width()) / 2, (previewHost->height() - size.height()) / 2), size);
				if (geometry != m_view->geometry() || m_previewReadout->text().isEmpty())
				{
					m_view->setGeometry(geometry);
					m_previewReadout->setText(QString("%1 × %2").arg(size.width()).arg(size.height()));
				}
			}
			m_view->Draw();
		});
		timer->start(33);
		connect(&m_watch, &QFileSystemWatcher::fileChanged, this, [this](const QString& file)
		{
			QTimer::singleShot(100, this, [this, file]
			{
				if (!m_document)
					return;
				CAsset* asset = GetAssetBeingEdited();
				if (asset && file == m_sourceFile)
				{
					if (!asset->IsModified())
						OnOpenAsset(asset);
				}
				else
					RefreshPreview();
				WatchFiles();
			});
		});
	}

protected:
	bool IsDockingSystemEnabled() const override { return false; }

	bool OnOpenAsset(CAsset* asset) override
	{
		if (asset->GetFilesCount() != 1)
			return false;
		const XmlNodeRef root = gEnv->pSystem->LoadXmlFromFile(asset->GetFile(0));
		if (!root || (!root->isTag("Canvas") && !root->isTag("Styles")))
			return false;
		++m_session;
		m_sourceFile = QString::fromUtf8(PathUtil::Make(PathUtil::GetGameProjectAssetsPath(), asset->GetFile(0)).c_str());
		m_saved = root->getXML().c_str();
		SetDocument(root, {});
		return true;
	}

	void OnCloseAsset() override
	{
		++m_session;
		m_saved.clear();
		m_sourceFile.clear();
		SetDocument({}, {});
	}

	void OnDiscardAssetChanges(CEditableAsset& asset) override
	{
		OnOpenAsset(&asset.GetAsset());
	}

	bool OnSaveAsset(CEditableAsset& asset) override
	{
		if (!m_document || !m_valid || !SaveDocument(m_document, asset.GetAsset().GetFile(0)))
		{
			m_status->setText(tr("Save failed. Check the canvas and the asset file permissions."));
			return false;
		}
		std::vector<SAssetDependencyInfo> dependencies;
		VisitDependencies(m_document, [&dependencies](const char* path)
		{
			for (SAssetDependencyInfo& dependency : dependencies)
			{
				if (dependency.path.CompareNoCase(path) == 0)
				{
					++dependency.usageCount;
					return;
				}
			}
			dependencies.emplace_back(path, 1);
		});
		asset.SetDependencies(dependencies);
		m_saved = m_document->getXML().c_str();
		WatchFiles();
		m_status->clear();
		return true;
	}

private:
	static void VisitDependencies(const XmlNodeRef& node, const std::function<void(const char*)>& visit)
	{
		for (const char* name : { "styles", "source", "rowTemplate", "font" })
			if (const char* path = node->getAttr(name); *path)
				visit(path);
		for (int i = 0; i < node->getChildCount(); ++i)
			VisitDependencies(node->getChild(i), visit);
	}

	void WatchFiles()
	{
		if (!m_watch.files().isEmpty())
			m_watch.removePaths(m_watch.files());
		QStringList files;
		if (!m_sourceFile.isEmpty() && QFileInfo::exists(m_sourceFile))
			files.push_back(m_sourceFile);
		if (m_document)
			VisitDependencies(m_document, [&files](const char* path)
			{
				const bool engine = std::strncmp(path, "%ENGINE%/", 9) == 0;
				const string physical = engine ? PathUtil::Make("Engine", path + 9) : PathUtil::Make(PathUtil::GetGameProjectAssetsPath(), path);
				const QString file = QFileInfo(QString::fromUtf8(physical.c_str())).absoluteFilePath();
				if (!files.contains(file) && QFileInfo::exists(file))
					files.push_back(file);
			});
		if (!files.isEmpty())
			m_watch.addPaths(files);
	}

	void SetDocument(const XmlNodeRef& document, TNodePath selection)
	{
		m_document = document;
		while (!selection.isEmpty() && !NodeAt(document, selection))
			selection.pop_back();
		m_selection = selection;
		RebuildHierarchy();
		const int previousMode = m_groups->currentIndex();
		const QString previousGroup = m_groups->currentData().toString();
		const QSignalBlocker block(m_groups);
		m_groups->clear();
		m_groups->addItem(tr("Follow selection"));
		m_groups->addItem(tr("Runtime defaults"));
		if (document)
		{
			std::function<void(const XmlNodeRef&)> addGroups = [&](const XmlNodeRef& node)
			{
				const QString group = QString::fromUtf8(node->getAttr("group"));
				if (!group.isEmpty() && m_groups->findData(group) < 0)
					m_groups->addItem(group, group);
				for (int i = 0; i < node->getChildCount(); ++i)
					addGroups(node->getChild(i));
			};
			addGroups(document);
		}
		const int namedGroup = previousGroup.isEmpty() ? -1 : m_groups->findData(previousGroup);
		m_groups->setCurrentIndex(namedGroup >= 0 ? namedGroup
			: (previousMode == RuntimeDefaultsPreview ? RuntimeDefaultsPreview : FollowSelectionPreview));
		RefreshPreview();
		WatchFiles();
		if (CAsset* asset = GetAssetBeingEdited(); asset && document)
			asset->SetModified(m_saved != document->getXML().c_str());
	}

	void Commit(const XmlNodeRef& edited, const TNodePath& selection, const char* description)
	{
		const CUndo undo(description);
		CUndo::Record(new CDocumentUndo(*this, m_document, edited, selection, description));
		SetDocument(edited, selection);
	}

	QByteArray PreviewGroup() const
	{
		if (m_groups->currentIndex() != FollowSelectionPreview)
			return m_groups->currentData().toString().toUtf8();

		// Show the closest hidden group that contains the selected node.
		QByteArray group;
		XmlNodeRef node = m_document;
		for (const int index : m_selection)
		{
			if (!node || index < 0 || index >= node->getChildCount())
				break;
			node = node->getChild(index);
			bool hidden = false;
			const char* name = node->getAttr("group");
			if (*name && node->getAttr("hidden", hidden) && hidden)
				group = name;
		}
		return group;
	}

	void RefreshPreview()
	{
		if (!m_document)
		{
			m_view->Clear();
			m_view->hide();
			m_previewSize = Vec2(ZERO);
			m_shownGroup.clear();
			m_previewReadout->clear();
			m_status->setText(tr("Open a Game UI asset from the Asset Browser."));
			return;
		}
		ICryGameUI* ui = GetGameUI();
		Cry::GameUI::SAssetDiagnostic diagnostic;
		const CAsset* asset = GetAssetBeingEdited();
		if (!ui || !ui->ValidateAsset(m_document, asset ? asset->GetFile(0) : "", diagnostic))
		{
			m_valid = false;
			m_status->setText(ui ? QString("%1:%2 [%3.%4] %5")
				.arg(QString::fromUtf8(diagnostic.path.c_str())).arg(diagnostic.line)
				.arg(QString::fromUtf8(diagnostic.node.c_str()), QString::fromUtf8(diagnostic.property.c_str()),
				     QString::fromUtf8(diagnostic.message.c_str())) : tr("CryGameUI is unavailable."));
			return;
		}
		XmlNodeRef preview = m_document;
		if (m_document->isTag("Styles"))
		{
			preview = gEnv->pSystem->CreateXmlNode("Canvas");
			preview->setAttr("version", 2);
			preview->setAttr("size", Vec2(640, 360));
			preview->setAttr("backdrop", "#00000000");
			XmlNodeRef sample = preview->newChild("Button");
			const XmlNodeRef style = NodeAt(m_document, m_selection);
			if (style && style->isTag("Style"))
				for (int i = 0; i < style->getNumAttributes(); ++i)
				{
					const char* name = nullptr;
					const char* value = nullptr;
					if (style->getAttributeByIndex(i, &name, &value))
						sample->setAttr(name, value);
				}
			sample->setAttr("id", "stylePreview");
			sample->setAttr("size", Vec2(288, 60));
			sample->setAttr("position", Vec2(176, 150));
			sample->setAttr("text", "Style preview");
		}
		m_valid = m_view->Load(preview);
		m_status->setText(!m_valid ? tr("The asset is invalid. The preview still shows the last valid version.") : QString());
		if (!m_valid)
			return;
		preview->getAttr("size", m_previewSize);
		ui->SetCanvasLocale(m_view->GetCanvas(), m_locale.constData());
		m_shownGroup = PreviewGroup();
		if (!m_shownGroup.isEmpty())
			ui->SetGroupPreview(m_view->GetCanvas(), m_shownGroup.constData(), true);
		UpdateOverlay();
		m_view->show();
	}

	void RebuildHierarchy()
	{
		const QSignalBlocker block(m_layers);
		m_layers->clear();
		if (m_document)
		{
			auto* root = new QTreeWidgetItem(m_layers, { QString::fromUtf8(m_document->getTag()) });
			root->setFlags(root->flags() & ~Qt::ItemIsDragEnabled);
			auto* selected = root;
			std::function<void(const XmlNodeRef&, QTreeWidgetItem*, TNodePath)> populate;
			populate = [&](const XmlNodeRef& parent, QTreeWidgetItem* branch, TNodePath path)
			{
				for (int i = 0; i < parent->getChildCount(); ++i)
				{
					const XmlNodeRef element = parent->getChild(i);
					const char* id = element->getAttr(element->isTag("Override") ? "target" : "id");
					auto* item = new QTreeWidgetItem(branch, { QString::fromUtf8(*id ? id : element->getTag()) });
					item->setToolTip(0, QString::fromUtf8(element->getTag()));
					path.push_back(i);
					QVariantList indices;
					for (const int index : path)
						indices.push_back(index);
					item->setData(0, Qt::UserRole, indices);
					if (m_selection == path)
						selected = item;
					populate(element, item, path);
					path.pop_back();
				}
			};
			populate(m_document, root, {});
			m_layers->expandAll();
			m_layers->setCurrentItem(selected);
		}
		RefreshProperties();
		FilterHierarchy();
	}

	void FilterHierarchy()
	{
		if (!m_layers->topLevelItemCount())
			return;
		std::function<bool(QTreeWidgetItem*)> visit = [&](QTreeWidgetItem* page)
		{
			bool visible = m_treeFilter.trimmed().isEmpty() ||
				page->text(0).contains(m_treeFilter, Qt::CaseInsensitive) ||
				page->toolTip(0).contains(m_treeFilter, Qt::CaseInsensitive);
			for (int i = 0; i < page->childCount(); ++i)
				visible = visit(page->child(i)) || visible;
			page->setHidden(!visible && page->parent());
			if (!m_treeFilter.isEmpty() && visible)
				page->setExpanded(true);
			return visible;
		};
		visit(m_layers->topLevelItem(0));
	}

	void RefreshProperties()
	{
		const QSignalBlocker block(m_properties);
		m_properties->setRowCount(0);
		const XmlNodeRef node = NodeAt(m_document, m_selection);
		m_selectedNode->clear();
		if (!node)
			return;
		const QString tag = QString::fromUtf8(node->getTag());
		const QString id = QString::fromUtf8(node->getAttr("id"));
		m_selectedNode->setText(id.isEmpty() ? tag : QString("%1  ·  %2").arg(id, tag));
		const int section = m_propertyPages->currentIndex();
		auto add = [this, &node](std::initializer_list<const char*> properties)
		{
			for (const char* property : properties)
			{
				const int row = m_properties->rowCount();
				m_properties->insertRow(row);
				const QString attr = QString::fromLatin1(property);
				QString label;
				for (const QChar c : attr)
				{
					if (c.isUpper() && !label.isEmpty())
						label += ' ';
					label += label.isEmpty() ? c.toUpper() : c.toLower();
				}
				auto* name = new QTableWidgetItem(label);
				name->setData(Qt::UserRole, attr);
				name->setToolTip(attr);
				name->setFlags(name->flags() & ~Qt::ItemIsEditable);
				m_properties->setItem(row, 0, name);
				const QString current = QString::fromUtf8(node->getAttr(property));
				auto* value = new QTableWidgetItem(current);
				value->setToolTip(current);
				if (current.startsWith('#') && (current.size() == 7 || current.size() == 9))
				{
					QPixmap swatch(12, 12);
					swatch.fill(QColor(current.left(7)));
					value->setIcon(swatch);
				}
				m_properties->setItem(row, 1, value);
			}
		};
		if (node->isTag("Canvas"))
		{
			if (section == 0) add({ "size", "scale", "safeArea", "layout", "padding", "gap", "columns", "clip" });
			if (section == 1) add({ "backdrop", "styles", "font" });
		}
		else if (node->isTag("Styles"))
			return;
		else if (node->isTag("Choice"))
		{
			if (section == 0) add({ "id" });
			if (section == 1) add({ "text" });
		}
		else if (node->isTag("Track"))
		{
			if (section == 0) add({ "property", "easing" });
		}
		else if (node->isTag("Key"))
		{
			if (section == 0) add({ "time", "value" });
		}
		else if (node->isTag("Translation"))
		{
			if (section == 0) add({ "locale", "text" });
		}
		else if (node->isTag("Instance"))
		{
			if (section == 0) add({ "id", "position", "size", "anchorMin", "anchorMax", "pivot", "minSize", "maxSize", "flex" });
			if (section == 2) add({ "source", "group", "hidden" });
		}
		else
		{
			if (section == 0)
			{
				if (node->isTag("Override")) add({ "target" });
				else if (node->isTag("Style")) add({ "id", "extends" });
				else add({ "id", "position", "size", "anchorMin", "anchorMax", "pivot", "minSize", "maxSize", "flex" });
				if (node->isTag("Panel"))
					add({ "layout", "padding", "gap", "columns", "clip" });
			}
			if (section == 1)
			{
				if (!node->isTag("Style") && !node->isTag("Panel"))
					add({ "text", "checkedText", "style" });
				if (node->isTag("Image"))
					add({ "source", "slice" });
				add({ "color", "textColor", "hoverColor", "pressedColor", "checkedColor", "focusedColor", "disabledColor",
				      "fontSize", "rowHeight", "fadeIn" });
			}
			if (section == 2)
			{
				add({ "group", "hidden", "disabled", "bind", "bindType", "action", "checked", "value", "animateOnShow" });
				if (node->isTag("List")) add({ "rowTemplate" });
				if (node->isTag("Scrollbar")) add({ "target" });
				if (node->isTag("Slider") || node->isTag("Scrollbar")) add({ "step" });
			}
		}
	}

	Vec2 CanvasSize() const
	{
		Vec2 size(ZERO);
		if (m_document)
			m_document->getAttr("size", size);
		return size;
	}

	void AddElement(const QByteArray& tag, const QByteArray& path, const QPointF& point)
	{
		if (!m_document)
			return;
		const XmlNodeRef document = m_document->clone();
		const bool styles = document->isTag("Styles");
		int version = 1;
		document->getAttr("version", version);
		TNodePath parentPath;
		const XmlNodeRef selected = NodeAt(document, m_selection);
		if (version == 2 && selected && selected->isTag("Panel"))
			parentPath = m_selection;
		const XmlNodeRef parent = NodeAt(document, parentPath);
		if (styles)
		{
			const XmlNodeRef style = parent->newChild("Style");
			style->setAttr("id", UniqueId(document, "style").constData());
			style->setAttr("color", "#365579");
			Commit(document, { parent->getChildCount() - 1 }, "Add Game UI style");
			return;
		}
		const Vec2 canvasSize = CanvasSize();
		if (canvasSize.x < 1 || canvasSize.y < 1)
			return;
		const XmlNodeRef node = parent->newChild(tag.constData());
		Vec2 size(240, 48);
		if (!path.isEmpty())
		{
			const XmlNodeRef widget = gEnv->pSystem->LoadXmlFromFile(path.constData());
			if (!widget || !widget->getAttr("size", size) || size.x < 1 || size.y < 1)
				return;
			node->setAttr("source", path.constData());
		}
		else
		{
			if (tag == "Panel" || tag == "List")
				size.y = 160;
			node->setAttr("color", tag == "Label" ? "#FFFFFF" : "#365579");
			if (tag == "Label" || tag == "Button" || tag == "ToggleButton")
				node->setAttr("text", tag.constData());
			if (tag == "ToggleButton")
				node->setAttr("checkedText", "On");
			if (tag == "Dropdown" || tag == "Tabs")
			{
				auto first = node->newChild("Choice");
				first->setAttr("id", "first");
				first->setAttr("text", "First");
				auto second = node->newChild("Choice");
				second->setAttr("id", "second");
				second->setAttr("text", "Second");
			}
		}
		size.x = std::min(size.x, canvasSize.x);
		size.y = std::min(size.y, canvasSize.y);
		const Vec2 pointOnCanvas = parentPath.isEmpty() ? m_view->DesignPosition(point, canvasSize) : Vec2(ZERO);
		node->setAttr("position", Vec2(std::max(0.0f, std::min(pointOnCanvas.x, canvasSize.x - size.x)),
			std::max(0.0f, std::min(pointOnCanvas.y, canvasSize.y - size.y))));
		node->setAttr("size", size);
		node->setAttr("id", UniqueId(document, tag).constData());
		parentPath.push_back(parent->getChildCount() - 1);
		Commit(document, parentPath, "Add Game UI element");
	}

	static QByteArray UniqueId(const XmlNodeRef& document, const QByteArray& prefix)
	{
		for (int suffix = 1;; ++suffix)
		{
			const QByteArray id = prefix.left(49) + QByteArray::number(suffix);
			TNodePath path;
			if (!FindPath(document, [&id](const XmlNodeRef& node) { return id == node->getAttr("id"); }, path))
				return id;
		}
	}

	void AddOverride()
	{
		if (!m_document)
			return;
		const XmlNodeRef edited = m_document->clone();
		TNodePath path = m_selection;
		XmlNodeRef node = NodeAt(edited, path);
		if (node->isTag("Key"))
		{
			path.pop_back();
			node = NodeAt(edited, path);
		}
		if (node->isTag("Track"))
		{
			if (!node->getChildCount())
				return;
			const XmlNodeRef previous = node->getChild(node->getChildCount() - 1);
			if (!previous)
				return;
			float time = 0.0f;
			previous->getAttr("time", time);
			const XmlNodeRef key = node->newChild("Key");
			key->setAttr("time", time + 0.15f);
			key->setAttr("value", previous->getAttr("value"));
			path.push_back(node->getChildCount() - 1);
			Commit(edited, path, "Add Game UI animation key");
			return;
		}
		if (node->isTag("Override") || node->isTag("Choice"))
		{
			path.pop_back();
			node = NodeAt(edited, path);
		}
		if (node->isTag("Dropdown") || node->isTag("Tabs"))
		{
			XmlNodeRef choice = node->newChild("Choice");
			choice->setAttr("id", UniqueId(node, "choice").constData());
			choice->setAttr("text", "New choice");
			path.push_back(node->getChildCount() - 1);
			Commit(edited, path, "Add Game UI choice");
			return;
		}
		if (!node->isTag("Instance"))
		{
			int version = 0;
			edited->getAttr("version", version);
			if (version != 2 || path.isEmpty() || !edited->isTag("Canvas") || node->isTag("Translation"))
				return;
			for (const auto& track : { std::array<const char*, 3>{ "opacity", "0", "1" },
			                          std::array<const char*, 3>{ "offset", "0,12", "0,0" },
			                          std::array<const char*, 3>{ "scale", "0.9", "1" },
			                          std::array<const char*, 3>{ "color", "#637B88", "#FFFFFF" } })
			{
				bool exists = false;
				for (int i = 0; i < node->getChildCount(); ++i)
					exists |= node->getChild(i)->isTag("Track") && std::strcmp(node->getChild(i)->getAttr("property"), track[0]) == 0;
				if (exists)
					continue;
				const XmlNodeRef property = node->newChild("Track");
				property->setAttr("property", track[0]);
				property->setAttr("easing", "smooth");
				const XmlNodeRef first = property->newChild("Key");
				first->setAttr("time", 0.0f);
				first->setAttr("value", track[1]);
				const XmlNodeRef last = property->newChild("Key");
				last->setAttr("time", 0.25f);
				last->setAttr("value", track[2]);
				path.push_back(node->getChildCount() - 1);
				Commit(edited, path, "Add Game UI animation");
				return;
			}
			return;
		}
		const XmlNodeRef source = gEnv->pSystem->LoadXmlFromFile(node->getAttr("source"));
		if (!source)
			return;
		TNodePath sourcePath;
		const bool found = FindPath(source, [&node](const XmlNodeRef& candidate)
		{
			const char* id = candidate->getAttr("id");
			if (!*id || candidate->isTag("Instance") || candidate->isTag("Override") || candidate->isTag("Choice"))
				return false;
			int j = 0;
			while (j < node->getChildCount() && std::strcmp(node->getChild(j)->getAttr("target"), id) != 0)
				++j;
			return j == node->getChildCount();
		}, sourcePath);
		if (found)
		{
			const XmlNodeRef property = node->newChild("Override");
			property->setAttr("target", NodeAt(source, sourcePath)->getAttr("id"));
			path.push_back(node->getChildCount() - 1);
			Commit(edited, path, "Add Game UI override");
		}
	}

	void AddTranslation()
	{
		if (!m_document || m_selection.isEmpty() || !m_document->isTag("Canvas"))
			return;
		const XmlNodeRef edited = m_document->clone();
		int version = 0;
		edited->getAttr("version", version);
		const XmlNodeRef node = NodeAt(edited, m_selection);
		if (version != 2 || !node || (!node->isTag("Label") && !node->isTag("Button") && !node->isTag("ToggleButton")))
			return;
		const XmlNodeRef translation = node->newChild("Translation");
		QByteArray locale = "zh-CN";
		for (int suffix = 2;; ++suffix)
		{
			TNodePath path;
			if (!FindPath(node, [&locale](const XmlNodeRef& child) { return locale == child->getAttr("locale"); }, path))
				break;
			locale = "locale-" + QByteArray::number(suffix);
		}
		translation->setAttr("locale", locale.constData());
		translation->setAttr("text", node->getAttr("text"));
		TNodePath path = m_selection;
		path.push_back(node->getChildCount() - 1);
		Commit(edited, path, "Add Game UI translation");
	}

	void PreviewAnimation(bool reverse)
	{
		ICryGameUI* ui = GetGameUI();
		TNodePath path = m_selection;
		XmlNodeRef node = NodeAt(m_document, path);
		while (node && (node->isTag("Track") || node->isTag("Key")) && !path.isEmpty())
		{
			path.pop_back();
			node = NodeAt(m_document, path);
		}
		if (ui && node)
			ui->PlayAnimation(m_view->GetCanvas(), node->getAttr("id"), reverse);
	}

	void MockSelection()
	{
		ICryGameUI* ui = GetGameUI();
		const XmlNodeRef node = NodeAt(m_document, m_selection);
		if (!ui || !node)
			return;
		const CanvasId canvas = m_view->GetCanvas();
		if (node->isTag("List"))
		{
			const char* rows[] = { "Profile 1", "Profile 2", "Profile 3", "Profile 4", "Profile 5", "Profile 6", "Profile 7", "Profile 8" };
			ui->SetItems(canvas, node->getAttr("id"), rows, CRY_ARRAY_COUNT(rows));
		}
		else
		{
			const char* binding = node->getAttr("bind");
			Cry::GameUI::SBindingValue value;
			if (!ui->GetBinding(canvas, binding, value))
				return;
			switch (value.type)
			{
			case Cry::GameUI::EBindingType::Text: value.text = "Example text"; break;
			case Cry::GameUI::EBindingType::Number: value.number = 0.65f; break;
			case Cry::GameUI::EBindingType::Toggle: value.toggle = !value.toggle; break;
			}
			ui->SetBinding(canvas, binding, value);
		}
	}

	static std::vector<TNodePath> SelectedPaths(const QList<QTreeWidgetItem*>& items)
	{
		std::vector<TNodePath> paths;
		for (const QTreeWidgetItem* item : items)
		{
			const TNodePath path = ItemPath(item);
			if (!path.isEmpty())
				paths.push_back(path);
		}
		std::sort(paths.begin(), paths.end(), [](const TNodePath& a, const TNodePath& b)
		{
			return std::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end());
		});
		std::vector<TNodePath> roots;
		for (const auto& path : paths)
			if (roots.empty() || !ContainsPath(roots.back(), path))
				roots.push_back(path);
		return roots;
	}

	void DeleteSelection()
	{
		const auto paths = SelectedPaths(m_layers->selectedItems());
		if (!m_document || paths.empty())
			return;
		const XmlNodeRef edited = m_document->clone();
		for (auto it = paths.rbegin(); it != paths.rend(); ++it)
		{
			TNodePath parentPath = *it;
			parentPath.pop_back();
			if (const XmlNodeRef parent = NodeAt(edited, parentPath))
				parent->removeChild(NodeAt(edited, *it));
		}
		Commit(edited, {}, "Remove Game UI selection");
	}

	void DuplicateSelection()
	{
		const auto paths = SelectedPaths(m_layers->selectedItems());
		if (!m_document || paths.empty())
			return;
		const XmlNodeRef edited = m_document->clone();
		TNodePath selection;
		for (const TNodePath& path : paths)
		{
			const XmlNodeRef original = NodeAt(edited, path);
			if (original->isTag("Override"))
				continue;
			const XmlNodeRef duplicate = original->clone();
			TNodePath parentPath = path;
			parentPath.pop_back();
			const XmlNodeRef parent = NodeAt(edited, parentPath);
			parent->addChild(duplicate);
			selection = parentPath;
			selection.push_back(parent->getChildCount() - 1);
			std::map<QByteArray, QByteArray> ids;
			std::function<void(const XmlNodeRef&)> rename = [&](const XmlNodeRef& node)
			{
				const QByteArray id = node->getAttr("id");
				if (!id.isEmpty() && (!node->isTag("Choice") || node == duplicate))
				{
					const QByteArray newId = UniqueId(edited, id + "Copy");
					node->setAttr("id", newId.constData());
					ids.emplace(id, newId);
				}
				if (*node->getAttr("bind"))
				{
					node->delAttr("bind");
					node->delAttr("bindType");
				}
				for (int i = 0; i < node->getChildCount(); ++i)
					rename(node->getChild(i));
			};
			rename(duplicate);
			std::function<void(const XmlNodeRef&)> retarget = [&](const XmlNodeRef& node)
			{
				if (node->isTag("Scrollbar"))
				{
					const auto found = ids.find(node->getAttr("target"));
					if (found != ids.end())
						node->setAttr("target", found->second.constData());
				}
				for (int i = 0; i < node->getChildCount(); ++i)
					retarget(node->getChild(i));
			};
			retarget(duplicate);
		}
		if (!selection.isEmpty())
			Commit(edited, selection, "Duplicate Game UI selection");
	}

	void MoveSelection(const QList<QTreeWidgetItem*>& items, QTreeWidgetItem* target, int side)
	{
		const auto paths = SelectedPaths(items);
		const TNodePath targetPath = ItemPath(target);
		if (!m_document || paths.empty())
			return;
		TNodePath parentPath = targetPath;
		if (side && !parentPath.isEmpty())
			parentPath.pop_back();
		const XmlNodeRef edited = m_document->clone();
		const XmlNodeRef destination = NodeAt(edited, parentPath);
		const XmlNodeRef reference = side && !targetPath.isEmpty() ? NodeAt(edited, targetPath) : XmlNodeRef();
		std::vector<std::pair<XmlNodeRef, XmlNodeRef>> nodes;
		int version = 1;
		edited->getAttr("version", version);
		for (const TNodePath& path : paths)
		{
			if (ContainsPath(path, targetPath))
				return;
			const XmlNodeRef node = NodeAt(edited, path);
			const bool accepts = node->isTag("Style") ? destination->isTag("Styles") :
				node->isTag("Override") ? destination->isTag("Instance") :
				node->isTag("Choice") ? (destination->isTag("Tabs") || destination->isTag("Dropdown")) :
				node->isTag("Key") ? destination->isTag("Track") :
				node->isTag("Track") || node->isTag("Translation") ? (!parentPath.isEmpty() && !destination->isTag("Instance")) :
				destination->isTag("Canvas") || (version == 2 && destination->isTag("Panel"));
			if (!accepts)
				return;
			TNodePath oldParent = path;
			oldParent.pop_back();
			nodes.emplace_back(NodeAt(edited, oldParent), node);
		}
		for (const auto& entry : nodes)
			entry.first->removeChild(entry.second);
		int index = destination->getChildCount();
		for (int i = 0; reference && i < destination->getChildCount(); ++i)
			if (destination->getChild(i) == reference)
			{
				index = i + (side > 0 ? 1 : 0);
				break;
			}
		for (const auto& entry : nodes)
			destination->insertChild(index++, entry.second);
		TNodePath selection;
		FindPath(edited, [&nodes](const XmlNodeRef& node) { return node == nodes.front().second; }, selection);
		Commit(edited, selection, "Move Game UI selection");
	}

	void SelectAt(const QPointF& point)
	{
		ICryGameUI* ui = GetGameUI();
		if (!ui || !m_document)
			return;
		const string id = ui->InspectElement(m_view->GetCanvas(), Vec2(point.x() / m_view->width(), point.y() / m_view->height()));
		TNodePath path;
		if (!id.empty())
			FindPath(m_document, [&id](const XmlNodeRef& node) { return id == node->getAttr("id"); }, path);
		QTreeWidgetItem* item = m_layers->topLevelItem(0);
		for (const int index : path)
			item = item->child(index);
		m_layers->setCurrentItem(item);
	}

	void UpdateOverlay()
	{
		ICryGameUI* ui = GetGameUI();
		if (ui && m_document)
		{
			const XmlNodeRef node = NodeAt(m_document, m_selection);
			ui->SetLayoutOverlay(m_view->GetCanvas(), m_overlay, node ? node->getAttr("id") : "");
		}
	}

	void PickProperty(int row)
	{
		const QString name = m_properties->item(row, 0)->data(Qt::UserRole).toString();
		QString value;
		if (name.endsWith("Color") || name == "color" || name == "backdrop")
		{
			const QString current = m_properties->item(row, 1)->text();
			QColor initial(current.left(7));
			if (current.size() == 9 && initial.isValid())
				initial.setAlpha(current.right(2).toInt(nullptr, 16));
			const QColor color = QColorDialog::getColor(initial, this, tr("Game UI color"), QColorDialog::ShowAlphaChannel);
			if (!color.isValid())
				return;
			value = color.name() + QString("%1").arg(color.alpha(), 2, 16, QChar('0'));
		}
		else
		{
			const XmlNodeRef node = NodeAt(m_document, m_selection);
			if (!node || (name != "styles" && name != "source" && name != "rowTemplate"))
				return;
			const char* type = name == "styles" ? StyleType : node->isTag("Image") ? "Texture" : WidgetType;
			const CAsset* asset = CAssetBrowserDialog::OpenSingleAssetForTypes({ type });
			if (!asset || !asset->GetFilesCount())
				return;
			value = QString::fromUtf8(asset->GetFile(0));
		}
		m_properties->item(row, 1)->setText(value);
	}

	XmlNodeRef m_document;
	string m_saved;
	TNodePath m_selection;
	QString m_sourceFile;
	QString m_treeFilter;
	QByteArray m_locale;
	QByteArray m_shownGroup;
	Vec2 m_previewSize = Vec2(ZERO);
	QFileSystemWatcher m_watch;
	uint64 m_session = 0;
	bool m_valid = false;
	bool m_overlay = false;
	CAuthoringView* m_view = nullptr;
	CLayoutTree* m_layers = nullptr;
	QComboBox* m_groups = nullptr;
	QTabBar* m_propertyPages = nullptr;
	QTableWidget* m_properties = nullptr;
	QLabel* m_selectedNode = nullptr;
	QLabel* m_previewReadout = nullptr;
	QLabel* m_status = nullptr;
};
}

REGISTER_ASSET_TYPE(CCanvasAssetType)
REGISTER_ASSET_TYPE(CWidgetAssetType)
REGISTER_ASSET_TYPE(CStyleAssetType)
REGISTER_VIEWPANE_FACTORY(CCanvasAssetEditor, EditorName, "Tools", false)
