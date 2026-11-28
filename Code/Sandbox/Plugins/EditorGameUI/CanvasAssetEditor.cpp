#include "StdAfx.h"
#include "CanvasCurveEditor.h"
#include "CanvasDebugPane.h"
#include "CanvasRuler.h"
#include "GameUIView.h"
#include <CanvasSelection.h>
#include <GameUIControlSchema.h>

#include <AssetSystem/AssetEditor.h>
#include <AssetSystem/AssetManager.h>
#include <AssetSystem/AssetType.h>
#include <AssetSystem/Browser/AssetBrowserDialog.h>
#include <AssetSystem/EditableAsset.h>
#include <Controls/EditorDialog.h>
#include <Controls/QNumericBox.h>
#include <Controls/TreeBranchRenderer.h>
#include <CryIcon.h>
#include <DragDrop.h>
#include <EditorFramework/PersonalizationManager.h>
#include <IUndoObject.h>
#include <PathUtils.h>
#include <QSearchBox.h>
#include <QtViewPane.h>

#include <QAbstractItemView>
#include <QDataStream>
#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QColorDialog>
#include <QComboBox>
#include <QUuid>
#include <QDoubleValidator>
#include <QDialogButtonBox>
#include <QDir>
#include <QDragEnterEvent>
#include <QFileInfo>
#include <QFileDialog>
#include <QFileSystemWatcher>
#include <QFont>
#include <QFormLayout>
#include <QGridLayout>
#include <QFrame>
#include <QHeaderView>
#include <QHash>
#include <QInputDialog>
#include <QLabel>
#include <QKeySequence>
#include <QListWidget>
#include <QLineEdit>
#include <QMimeData>
#include <QMenu>
#include <QPainter>
#include <QPointer>
#include <QPixmap>
#include <QPushButton>
#include <QSaveFile>
#include <QSet>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QShortcut>
#include <QSlider>
#include <QSplitter>
#include <QStyledItemDelegate>
#include <QStylePainter>
#include <QTabBar>
#include <QTableWidget>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <functional>
#include <map>
#include <memory>

namespace
{
using namespace EditorGameUI;
namespace UI = Cry::GameUI;

constexpr char EditorName[] = "Game UI Canvas Editor";
constexpr char CanvasType[] = "GameUICanvas";
constexpr char WidgetType[] = "GameUIWidget";
constexpr char StyleType[] = "GameUIStyle";
constexpr char ElementMime[] = "application/x-crygameui-element";
constexpr char ProjectControlMime[] = "application/x-crygameui-project-control";
constexpr char NodesMime[] = "application/x-crygameui-nodes";
bool IsListTag(const XmlNodeRef& node)
{
	const auto* control = node ? UI::FindControl(*node) : nullptr;
	return control && control->type == UI::EElementType::List;
}

bool IsSelectorTag(const XmlNodeRef& node)
{
	return node->isTag("Dropdown") || node->isTag("SearchDropdown") || node->isTag("Tabs") || node->isTag("ContextMenu");
}

bool HasNodeVisibility(const XmlNodeRef& node)
{
	return node && (node->isTag("Instance") || UI::FindControl(*node));
}

bool IsContainer(const XmlNodeRef& node)
{
	const auto* control = node ? UI::FindControl(*node) : nullptr;
	return control && !node->isTag("Slot") && UI::CanHostVisualChildren(control->type);
}

using TNodePath = QVector<int>;

constexpr int FollowSelectionPreview = 0;
constexpr int RuntimeDefaultsPreview = 1;
constexpr int PreviewVisibilityColumn = 1;
constexpr int EditLockColumn = 2;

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
	std::function<void(const QList<QTreeWidgetItem*>&, QTreeWidgetItem*, int, bool)> moveNodes;

protected:
	void drawBranches(QPainter* painter, const QRect& rect, const QModelIndex& index) const override
	{
		QTreeWidget::drawBranches(painter, rect, index);
		TreeBranchRenderer::DrawGreen(*this, painter, rect, index);
	}

	void dropEvent(QDropEvent* event) override
	{
		if (event->source() != this || !moveNodes)
			return;
		QTreeWidgetItem* target = itemAt(event->pos());
		const int side = dropIndicatorPosition() == AboveItem ? -1 : dropIndicatorPosition() == BelowItem ? 1 : 0;
		moveNodes(selectedItems(), target, side, (event->keyboardModifiers() & Qt::ShiftModifier) != 0);
		event->acceptProposedAction();
	}
};

class CCanvasComboBox final : public QComboBox
{
public:
	explicit CCanvasComboBox(QWidget* parent = nullptr)
		: QComboBox(parent)
	{
		setStyleSheet(QStringLiteral("QComboBox { combobox-popup: 0; padding: 0px 8px; }"));
		auto* list = view();
		setItemDelegate(new QStyledItemDelegate(list));
		list->setStyleSheet(QStringLiteral(
			"QAbstractItemView { background: palette(window); border: 1px solid palette(mid); }"
			"QAbstractItemView::item { background: palette(window); color: palette(window-text);"
			"                         min-height: 20px; padding: 1px 8px; }"
			"QAbstractItemView::item:selected { background: palette(highlight); color: palette(highlighted-text); }"));
	}

	void showPopup() override
	{
		if (count() == 0)
			return;

		auto* list = view();
		list->ensurePolished();
		auto* popup = list->window();
		const QMargins margins = popup->layout()->contentsMargins();
		const int listWidth = list->sizeHintForColumn(modelColumn()) + list->verticalScrollBar()->sizeHint().width()
		                      + 2 * list->frameWidth() + margins.left() + margins.right();
		int popupWidth = qMax(width(), listWidth);
		if (const auto* screen = QGuiApplication::screenAt(mapToGlobal(rect().center())))
			popupWidth = qMin(popupWidth, screen->availableGeometry().width());
		popup->setMinimumWidth(popupWidth);
		QComboBox::showPopup();
		list->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
	}

protected:
	void paintEvent(QPaintEvent* event) override
	{
		QStyleOptionComboBox option;
		initStyleOption(&option);
		if (option.editable || !option.currentIcon.isNull())
		{
			QComboBox::paintEvent(event);
			return;
		}

		QStylePainter painter(this);
		painter.drawComplexControl(QStyle::CC_ComboBox, option);
		const QRect label = style()->subControlRect(QStyle::CC_ComboBox, &option, QStyle::SC_ComboBoxEditField, this);
		const QString text = option.fontMetrics.elidedText(option.currentText, Qt::ElideRight, label.width());
		painter.drawItemText(label, Qt::AlignCenter | Qt::TextSingleLine, option.palette, isEnabled(), text, QPalette::ButtonText);
	}
};

constexpr int SoftMaskSupportedRole = Qt::UserRole + 2;

struct SVectorProperty
{
	const char* name;
	int components;
	double minimum;
	double maximum;
	bool integral = false;
	std::array<double, 4> initial{};
};

const SVectorProperty* VectorProperty(const QByteArray& name)
{
	static constexpr SVectorProperty properties[] = {
		{ "position", 2, -8192, 8192 }, { "size", 2, 0, 8192 },
		{ "anchorMin", 2, 0, 1 }, { "anchorMax", 2, 0, 1 }, { "pivot", 2, 0, 1 },
		{ "minSize", 2, 0, 8192 }, { "maxSize", 2, 0, 65536, false, { 65536, 65536 } },
		{ "margin", 4, 0, 8192 }, { "padding", 4, 0, 8192 }, { "safeArea", 4, 0, 8192 },
		{ "referenceSize", 2, 1, 8192, false, { 320, 180 } },
		{ "gridCell", 2, 0, UI::MaxGridRow, true },
		{ "gridSpan", 2, 1, UI::MaxGridColumns, true, { 1, 1 } },
	};
	const auto found = std::find_if(std::begin(properties), std::end(properties),
		[&name](const SVectorProperty& property) { return name == property.name; });
	return found == std::end(properties) ? nullptr : found;
}

std::array<double, 4> ReadComponents(const SVectorProperty& property, const QByteArray& value)
{
	auto components = property.initial;
	const auto parts = value.split(',');
	if (parts.size() == property.components)
		for (int i = 0; i < property.components; ++i)
		{
			bool valid = false;
			const double component = parts[i].toDouble(&valid);
			if (valid && std::isfinite(component))
				components[i] = component;
		}
	return components;
}

// XML numeric attributes are stored as floats and use a decimal point in every locale.
class CPropertyNumberValidator final : public QDoubleValidator
{
public:
	CPropertyNumberValidator(const UI::SNumericProperty& property, QObject* pParent)
		: QDoubleValidator(pParent)
		, m_property(property)
	{
		QLocale locale = QLocale::c();
		locale.setNumberOptions(QLocale::RejectGroupSeparator);
		setLocale(locale);
	}

	State validate(QString& text, int& position) const override
	{
		if (text.isEmpty())
			return Acceptable;
		const QByteArray number = text.toLatin1();
		int integer = 0;
		float value = 0.0f;
		if (m_property.integral ? UI::ParsePropertyNumber(number.constData(), integer, m_property.minimum, m_property.maximum)
		                        : UI::ParsePropertyNumber(number.constData(), value, m_property.minimum, m_property.maximum))
			return Acceptable;
		return QDoubleValidator::validate(text, position) == Invalid ? Invalid : Intermediate;
	}

private:
	const UI::SNumericProperty& m_property;
};

class CPropertyDelegate final : public QStyledItemDelegate
{
public:
	using QStyledItemDelegate::QStyledItemDelegate;

	void initStyleOption(QStyleOptionViewItem* option, const QModelIndex& index) const override
	{
		QStyledItemDelegate::initStyleOption(option, index);
		if (option->text.isEmpty())
		{
			option->text = index.data(Qt::UserRole + 1).toString();
			option->palette.setBrush(QPalette::Text, option->palette.brush(QPalette::Disabled, QPalette::Text));
		}
	}

	QWidget* createEditor(QWidget* parent, const QStyleOptionViewItem& option, const QModelIndex& index) const override
	{
		const QString name = index.sibling(index.row(), 0).data(Qt::UserRole).toString();
		QStringList items;
		auto addOptions = [&items](const auto& options)
		{
			items.push_back(QString());
			for (const auto& option : options)
				items.push_back(QString::fromLatin1(option.name));
		};
		if (name == "layout") addOptions(UI::LayoutOptions);
		if (name == "scale") addOptions(UI::ScaleOptions);
		if (name == "slotAlignX" || name == "slotAlignY") addOptions(UI::SlotAlignmentOptions);
		if (name == "visibility") addOptions(UI::VisibilityOptions);
		if (name == "hitTest") addOptions(UI::HitTestOptions);
		if (name == "bindingMode") addOptions(UI::BindingModeOptions);
		if (name == "bindType") items = QStringList{ "", "text", "number", "toggle" };
		if (name == "easing") items = QStringList{ "", "linear", "easeIn", "easeOut", "smooth" };
		if (name == "playback") items = QStringList{ "", "once", "loop", "pingPong" };
		if (name == "blend") items = QStringList{ "", "normal", "add", "multiply", "screen" };
		if (name == "mask")
		{
			items = QStringList{ "", "none", "rounded" };
			if (index.data(SoftMaskSupportedRole).toBool())
				items.push_back("soft");
		}
		if (name == "textAlign") items = QStringList{ "", "auto", "left", "center", "right" };
		if (name == "disabled" || name == "checked" || name == "clip" || name == "animateOnShow" || name == "multiSelect" || name == "fitContent"
		    || name == "focusStroke" || name == "textAlignTop" || name == "choiceStepper" || name == "selectFirst")
			items = QStringList{ "", "0", "1" };
		if (items.isEmpty())
		{
			QWidget* editor = QStyledItemDelegate::createEditor(parent, option, index);
			if (auto* input = qobject_cast<QLineEdit*>(editor))
			{
				if (const auto* pProperty = UI::FindNumericProperty(name.toLatin1().constData()))
					input->setValidator(new CPropertyNumberValidator(*pProperty, input));
			}
			return editor;
		}
		auto* control = new CCanvasComboBox(parent);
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
		else if (const auto* input = qobject_cast<QLineEdit*>(editor); input && !input->hasAcceptableInput())
			return;
		else
			QStyledItemDelegate::setModelData(editor, model, index);
	}
};

QString AssetFilePath(const string& path)
{
	return QString::fromUtf8(PathUtil::Make(PathUtil::GetGameProjectAssetsPath(), path).c_str());
}

bool WriteDocument(QSaveFile& file, const XmlNodeRef& document)
{
	const XmlString xml = document->getXML();
	return file.open(QIODevice::WriteOnly) && file.write(xml.c_str(), xml.size()) == xml.size();
}

bool SaveDocument(const XmlNodeRef& document, const string& path)
{
	QSaveFile file(AssetFilePath(path));
	return WriteDocument(file, document) && file.commit();
}

class CWidgetPropertyUndo final : public IUndoObject
{
public:
	CWidgetPropertyUndo(string path, const XmlNodeRef& before, const XmlNodeRef& after)
		: m_path(std::move(path)), m_before(before), m_after(after)
	{}
	const char* GetDescription() override { return "Apply Game UI widget override"; }
	void Undo(bool) override { Restore(m_after, m_before); }
	void Redo() override { Restore(m_before, m_after); }

private:
	void Restore(const XmlNodeRef& expected, const XmlNodeRef& updated)
	{
		const XmlNodeRef disk = gEnv->pSystem->LoadXmlFromFile(m_path.c_str());
		if (!disk || std::strcmp(disk->getXML().c_str(), expected->getXML().c_str()) != 0 || !SaveDocument(updated, m_path))
			CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_WARNING, "Widget source changed. Could not restore '%s'.", m_path.c_str());
	}
	string m_path;
	XmlNodeRef m_before;
	XmlNodeRef m_after;
};

template<typename Visitor>
void VisitDependencies(const XmlNodeRef& node, const Visitor& visit)
{
	for (const char* name : { "styles", "source", "rowTemplate", "cellTemplate", "font", "previewBackdrop", "contract" })
		if (const char* path = node->getAttr(name); *path)
			visit(node, name, path);
	for (int i = 0; i < node->getChildCount(); ++i)
		VisitDependencies(node->getChild(i), visit);
}

std::vector<SAssetDependencyInfo> CollectDependencies(const XmlNodeRef& document)
{
	std::vector<SAssetDependencyInfo> dependencies;
	VisitDependencies(document, [&dependencies](const XmlNodeRef&, const char*, const char* file)
	{
		auto found = std::find_if(dependencies.begin(), dependencies.end(), [file](const SAssetDependencyInfo& dependency)
		{
			return dependency.path.CompareNoCase(file) == 0;
		});
		if (found != dependencies.end())
			++found->usageCount;
		else
			dependencies.emplace_back(file, 1);
	});
	return dependencies;
}

struct SReferenceUpdate
{
	SReferenceUpdate(const string& path, const XmlNodeRef& original)
		: path(path)
		, original(original)
		, file(std::make_unique<QSaveFile>(AssetFilePath(path)))
	{
	}

	string path;
	XmlNodeRef original;
	std::unique_ptr<QSaveFile> file;
};

bool PrepareReferenceUpdates(CAsset& asset, const string& oldPath, const string& destination,
	std::vector<SReferenceUpdate>& updates)
{
	const auto matches = [&oldPath](const char* path)
	{
		return PathUtil::ToUnixPath(path).CompareNoCase(oldPath) == 0;
	};
	for (const auto& dependency : CAssetManager::GetInstance()->GetReverseDependencies(asset))
	{
		CAsset& reference = *dependency.first;
		const char* type = reference.GetType()->GetTypeName();
		if (&reference == &asset || (std::strcmp(type, CanvasType) && std::strcmp(type, WidgetType) && std::strcmp(type, StyleType)))
			continue;
		const auto report = [&reference](const char* message)
		{
			CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_ERROR,
				"Cannot update the Game UI reference in '%s': %s", reference.GetMetadataFile().c_str(), message);
			return false;
		};
		if (reference.IsModified())
			return report("save its open editor first");
		if (reference.GetFilesCount() != 1 || reference.IsImmutable() || !reference.IsWritable(false))
			return report("the asset must be a writable Game UI document");

		const string& path = reference.GetFile(0);
		const string& metadataPath = reference.GetMetadataFile();
		const XmlNodeRef source = gEnv->pSystem->LoadXmlFromFile(path);
		const XmlNodeRef metadata = gEnv->pSystem->LoadXmlFromFile(metadataPath);
		if (!source || !metadata)
			return report("the source or asset metadata could not be read");
		const XmlNodeRef document = source->clone();
		VisitDependencies(document, [&](const XmlNodeRef& node, const char* key, const char* value)
		{
			if (matches(value))
				node->setAttr(key, destination.c_str());
		});
		const XmlNodeRef updatedMetadata = metadata->clone();
		const XmlNodeRef paths = updatedMetadata->findChild("Dependencies");
		if (!paths)
			return report("the asset metadata is missing Dependencies");
		for (int index = 0; index < paths->getChildCount(); ++index)
		{
			const XmlNodeRef node = paths->getChild(index);
			if (node->isTag("Path") && matches(node->getContent()))
				node->setContent(destination.c_str());
		}
		updates.emplace_back(path, source);
		if (!WriteDocument(*updates.back().file, document))
			return report("the new document could not be staged");
		updates.emplace_back(metadataPath, metadata);
		if (!WriteDocument(*updates.back().file, updatedMetadata))
			return report("the new metadata could not be staged");
	}
	return true;
}

struct SGameUIWidgetCreateParams : CAssetType::SCreateParams
{
	XmlNodeRef document;
};

class CGameUIAssetType : public CAssetType
{
public:
	bool CanBeCreated() const override { return true; }
	bool CanBeEdited() const override { return true; }
	CAssetEditor* Edit(CAsset* asset) const override { return CAssetEditor::OpenAssetForEdit(EditorName, asset); }

	bool RenameAsset(CAsset* asset, const char* name) const override
	{
		const string previous = asset->GetName();
		if (asset->GetFilesCount() != 1 || previous == name)
			return CAssetType::RenameAsset(asset, name);
		const string originalPath = asset->GetFile(0);
		const char* originalName = PathUtil::GetFile(originalPath.c_str());
		if (strnicmp(originalName, previous.c_str(), previous.size()) != 0)
			return CAssetType::RenameAsset(asset, name);
		string destination = originalPath;
		destination.replace(originalName - originalPath.c_str(), previous.size(), name);
		return Relocate(*asset, destination, [&] { return RenameSource(*asset, name); },
			[&] { return RenameSource(*asset, previous.c_str()); });
	}

	bool MoveAsset(CAsset* asset, const char* folder, bool moveSource) const override
	{
		const string previous = asset->GetFolder();
		const string destination = PathUtil::Make(folder, PathUtil::GetFile(asset->GetMetadataFile()));
		return Relocate(*asset, PathUtil::RemoveExtension(destination),
			[&] { return CAssetType::MoveAsset(asset, folder, moveSource); },
			[&] { return CAssetType::MoveAsset(asset, previous.c_str(), moveSource); });
	}

protected:
	CryIcon GetIconInternal() const override { return CryIcon("icons:General/File.ico"); }

	bool OnCreate(INewAsset& asset, const SCreateParams* params) const override
	{
		const bool widget = std::strcmp(GetTypeName(), WidgetType) == 0;
		const bool styles = std::strcmp(GetTypeName(), StyleType) == 0;
		const string path = PathUtil::RemoveExtension(asset.GetMetadataFile());
		XmlNodeRef document;
		if (widget && params)
			document = static_cast<const SGameUIWidgetCreateParams*>(params)->document;
		if (!document)
		{
			document = gEnv->pSystem->CreateXmlNode(styles ? "Styles" : "Canvas");
			document->setAttr("version", 2);
			if (!styles)
			{
				document->setAttr("size", widget ? Vec2(320, 64) : Vec2(1280, 720));
				document->setAttr("backdrop", widget ? "#00000000" : "#192233");
			}
		}
		if (!SaveDocument(document, path))
			return false;
		asset.AddFile(path);
		asset.SetDependencies(CollectDependencies(document));
		return true;
	}

private:
	bool RenameSource(CAsset& asset, const char* name) const
	{
		const string previous = asset.GetName();
		if (previous == name || previous.CompareNoCase(name) != 0)
			return CAssetType::RenameAsset(&asset, name);
		// The shared asset code treats equal ignoring case as the same file.
		const QByteArray temporary = QUuid::createUuid().toString(QUuid::WithoutBraces).toLatin1();
		if (!CAssetType::RenameAsset(&asset, temporary.constData()))
			return false;
		if (CAssetType::RenameAsset(&asset, name))
			return true;
		CAssetType::RenameAsset(&asset, previous.c_str());
		return false;
	}

	template<typename Move, typename Restore>
	bool Relocate(CAsset& asset, const string& destination, const Move& move, const Restore& restore) const
	{
		if (asset.GetFilesCount() != 1 || asset.GetFile(0) == destination)
			return move();
		const string originalPath = asset.GetFile(0);
		std::vector<SReferenceUpdate> updates;
		if (!PrepareReferenceUpdates(asset, originalPath, destination, updates) || !move())
			return false;
		if (asset.GetFile(0) != destination)
			return false;
		size_t committed = 0;
		while (committed < updates.size() && updates[committed].file->commit())
			++committed;
		if (committed == updates.size())
			return true;

		const string failed = updates[committed].path;
		bool restored = restore();
		while (committed != 0)
		{
			SReferenceUpdate& update = updates[--committed];
			restored = SaveDocument(update.original, update.path) && restored;
		}
		CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_ERROR,
			"Cannot save the relocated Game UI reference '%s'. Restore %s.",
			failed.c_str(), restored ? "succeeded" : "failed");
		return false;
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

class CElementPalette final : public QTreeWidget
{
public:
	CElementPalette()
	{
		AddGroup(tr("Layout"), UI::EControlCategory::Layout);
		AddGroup(tr("Content"), UI::EControlCategory::Content);
		AddGroup(tr("Input"), UI::EControlCategory::Input);
		AddGroup(tr("Data views"), UI::EControlCategory::DataViews);
		if (ICryGameUI* ui = GetGameUI())
		{
			auto* project = new QTreeWidgetItem(this, { tr("Project controls") });
			project->setFlags(project->flags() & ~Qt::ItemIsDragEnabled);
			ui->VisitProjectControls([](const UI::SProjectControlDescriptor& control, void* context)
			{
				auto* item = new QTreeWidgetItem(static_cast<QTreeWidgetItem*>(context), { QString::fromUtf8(control.name) });
				item->setData(0, Qt::UserRole, QByteArray(control.widgetAsset));
				item->setToolTip(0, QString::fromUtf8(control.widgetAsset));
			}, project);
			project->setHidden(project->childCount() == 0);
		}
		setHeaderHidden(true);
		setIndentation(14);
		setUniformRowHeights(true);
		setDragEnabled(true);
		expandAll();
	}

	void SetFilter(const QString& search)
	{
		for (int i = 0; i < topLevelItemCount(); ++i)
		{
			auto* group = topLevelItem(i);
			const bool matchesGroup = group->text(0).contains(search, Qt::CaseInsensitive);
			bool visible = false;
			for (int j = 0; j < group->childCount(); ++j)
			{
				auto* control = group->child(j);
				const bool matches = matchesGroup || control->text(0).contains(search, Qt::CaseInsensitive);
				control->setHidden(!matches);
				visible |= matches;
			}
			group->setHidden(!visible);
			if (!search.isEmpty())
				group->setExpanded(visible);
		}
	}

protected:
	void drawBranches(QPainter* painter, const QRect& rect, const QModelIndex& index) const override
	{
		QTreeWidget::drawBranches(painter, rect, index);
		TreeBranchRenderer::DrawGreen(*this, painter, rect, index);
	}

	QMimeData* mimeData(const QList<QTreeWidgetItem*> items) const override
	{
		auto* data = new QMimeData();
		if (!items.isEmpty() && items.front()->parent())
		{
			const QByteArray widget = items.front()->data(0, Qt::UserRole).toByteArray();
			data->setData(widget.isEmpty() ? ElementMime : ProjectControlMime,
			              widget.isEmpty() ? items.front()->text(0).toLatin1() : widget);
		}
		return data;
	}

private:
	void AddGroup(const QString& name, UI::EControlCategory category)
	{
		auto* group = new QTreeWidgetItem(this, { name });
		group->setFlags(group->flags() & ~Qt::ItemIsDragEnabled);
		for (const UI::SControlDescriptor& control : UI::Controls)
			if (control.category == category)
				new QTreeWidgetItem(group, { QString::fromLatin1(control.tag) });
	}
};

class CAnimationTracks final : public QWidget
{
public:
	struct SKey
	{
		TNodePath path;
		int milliseconds;
	};

	struct STrack
	{
		QString label;
		TNodePath path;
		std::vector<SKey> keys;
	};

	std::function<void(int)> seek;
	std::function<void(const TNodePath&)> select;
	std::function<void(const QVector<TNodePath>&, int)> moveKeys;

	void SetTracks(std::vector<STrack> tracks, int duration, bool numericInput)
	{
		m_tracks = std::move(tracks);
		m_duration = std::max(1, duration);
		m_numericInput = numericInput;
		m_dragPath.clear();
		setMinimumHeight(HeaderHeight + RowHeight * static_cast<int>(m_tracks.size()));
		update();
	}

	void SetPlayhead(int value)
	{
		if (value != m_playhead)
		{
			m_playhead = value;
			update();
		}
	}

protected:
	void paintEvent(QPaintEvent*) override
	{
		QPainter painter(this);
		const QPalette colors = palette();
		painter.fillRect(rect(), colors.brush(QPalette::Base));
		painter.fillRect(QRect(0, 0, width(), HeaderHeight), colors.brush(QPalette::Window));
		painter.setPen(colors.color(QPalette::Text));
		painter.drawText(8, HeaderHeight - 5, tr("Tracks"));
		painter.drawText(LabelWidth, HeaderHeight - 5, m_numericInput ? tr("0%") : tr("0 s"));
		painter.drawText(QRect(LabelWidth, 0, width() - LabelWidth - 8, HeaderHeight), Qt::AlignRight | Qt::AlignVCenter,
			m_numericInput ? tr("100%") : tr("%1 s").arg(m_duration / 1000.0, 0, 'f', 2));
		for (size_t i = 0; i < m_tracks.size(); ++i)
		{
			const int top = HeaderHeight + static_cast<int>(i) * RowHeight;
			if (i % 2)
				painter.fillRect(QRect(0, top, width(), RowHeight), colors.brush(QPalette::AlternateBase));
			painter.setPen(colors.color(QPalette::Text));
			painter.drawText(QRect(8, top, LabelWidth - 12, RowHeight), Qt::AlignLeft | Qt::AlignVCenter,
				fontMetrics().elidedText(m_tracks[i].label, Qt::ElideRight, LabelWidth - 12));
			painter.setBrush(colors.brush(QPalette::Highlight));
			painter.setPen(Qt::NoPen);
			const int center = top + RowHeight / 2;
			for (const SKey& key : m_tracks[i].keys)
			{
				const bool selected = m_selection.contains(key.path);
				painter.setBrush(selected ? colors.brush(QPalette::HighlightedText) : colors.brush(QPalette::Highlight));
				const int x = TimeX(selected && !m_dragPath.isEmpty() ? key.milliseconds + m_dragTime - m_dragOrigin : key.milliseconds);
				const QPoint diamond[] = { QPoint(x, center - 5), QPoint(x + 5, center), QPoint(x, center + 5), QPoint(x - 5, center) };
				painter.drawPolygon(diamond, 4);
			}
		}
		painter.setPen(colors.color(QPalette::Mid));
		painter.drawLine(LabelWidth - 3, HeaderHeight, LabelWidth - 3, height());
		painter.setPen(colors.color(QPalette::Highlight));
		painter.drawLine(TimeX(m_playhead), HeaderHeight, TimeX(m_playhead), height());
	}

	void mousePressEvent(QMouseEvent* event) override
	{
		if (event->button() != Qt::LeftButton)
			return;
		const int row = (event->y() - HeaderHeight) / RowHeight;
		if (event->y() >= HeaderHeight && row >= 0 && row < static_cast<int>(m_tracks.size()))
		{
			const STrack& track = m_tracks[row];
			if (event->x() < LabelWidth && select)
			{
				const TNodePath path = track.path;
				select(path);
				return;
			}
			for (const SKey& key : track.keys)
				if (std::abs(event->x() - TimeX(key.milliseconds)) <= 6)
				{
					if (event->modifiers().testFlag(Qt::ControlModifier))
					{
						if (!m_selection.removeOne(key.path))
							m_selection.push_back(key.path);
						update();
						return;
					}
					if (!m_selection.contains(key.path))
						m_selection = { key.path };
					m_dragPath = key.path;
					m_dragOrigin = m_dragTime = key.milliseconds;
					break;
				}
		}
		m_scrubbing = true;
		if (seek)
			seek(m_dragPath.isEmpty() ? XTime(event->x()) : m_dragTime);
	}

	void mouseMoveEvent(QMouseEvent* event) override
	{
		if (!m_scrubbing)
			return;
		const int time = XTime(event->x());
		if (!m_dragPath.isEmpty())
		{
			int earliest = m_dragOrigin, latest = m_dragOrigin;
			for (const STrack& track : m_tracks)
				for (const SKey& key : track.keys)
					if (m_selection.contains(key.path))
					{
						earliest = std::min(earliest, key.milliseconds);
						latest = std::max(latest, key.milliseconds);
					}
			m_dragTime = m_dragOrigin + qBound(-earliest, time - m_dragOrigin, m_duration - latest);
		}
		if (seek)
			seek(m_dragPath.isEmpty() ? time : m_dragTime);
		update();
	}

	void mouseReleaseEvent(QMouseEvent* event) override
	{
		if (event->button() != Qt::LeftButton || !m_scrubbing)
			return;
		m_scrubbing = false;
		const TNodePath path = m_dragPath;
		m_dragPath.clear();
		if (!path.isEmpty())
		{
			if (m_dragOrigin != m_dragTime && moveKeys)
			{
				const QVector<TNodePath> changed = m_selection;
				m_selection.clear();
				moveKeys(changed, m_dragTime - m_dragOrigin);
			}
			else if (select)
				select(path);
		}
		update();
	}

private:
	int TimeX(int time) const { return LabelWidth + qRound(static_cast<double>(qBound(0, time, m_duration)) / m_duration * std::max(1, width() - LabelWidth - 8)); }
	int XTime(int x) const { return qBound(0, qRound(static_cast<double>(x - LabelWidth) / std::max(1, width() - LabelWidth - 8) * m_duration), m_duration); }

	static constexpr int LabelWidth = 144;
	static constexpr int HeaderHeight = 20;
	static constexpr int RowHeight = 22;
	bool m_numericInput = false;
	std::vector<STrack> m_tracks;
	TNodePath m_dragPath;
	QVector<TNodePath> m_selection;
	int m_duration = 1;
	int m_playhead = 0;
	int m_dragOrigin = 0;
	int m_dragTime = 0;
	bool m_scrubbing = false;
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
	std::function<bool(const QPointF&)> onBeginTransform;
	std::function<void(const QPoint&, bool, bool)> onTransform;
	std::function<void(const QPoint&)> onPan;
	std::function<void(int)> onZoom;
	bool interact = false;

protected:
	void dragEnterEvent(QDragEnterEvent* event) override
	{
		if (event->mimeData()->hasFormat(ElementMime) || event->mimeData()->hasFormat(ProjectControlMime)
		    || !WidgetPath(event->mimeData()).isEmpty())
			event->acceptProposedAction();
	}

	void dropEvent(QDropEvent* event) override
	{
		QByteArray widget = event->mimeData()->data(ProjectControlMime);
		if (widget.isEmpty())
			widget = WidgetPath(event->mimeData());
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
		else if (event->button() == Qt::MiddleButton)
		{
			m_panning = true;
			m_lastPointer = event->globalPos();
			setCursor(Qt::ClosedHandCursor);
		}
		else if (event->button() == Qt::LeftButton)
		{
			m_pointerStart = event->globalPos();
			m_transforming = onBeginTransform && onBeginTransform(event->localPos());
			if (!m_transforming && onSelect)
				onSelect(event->localPos());
			setFocus();
		}
	}

	void mouseReleaseEvent(QMouseEvent* event) override
	{
		if (interact)
			CGameUIView::mouseReleaseEvent(event);
		else if (m_panning && event->button() == Qt::MiddleButton)
		{
			m_panning = false;
			unsetCursor();
		}
		else if (m_transforming && event->button() == Qt::LeftButton)
		{
			m_transforming = false;
			onTransform(event->globalPos() - m_pointerStart, event->modifiers().testFlag(Qt::AltModifier), true);
		}
	}

	void mouseMoveEvent(QMouseEvent* event) override
	{
		if (interact)
			CGameUIView::mouseMoveEvent(event);
		else if (m_panning && onPan)
		{
			const QPoint point = event->globalPos();
			onPan(point - m_lastPointer);
			m_lastPointer = point;
		}
		else if (m_transforming)
			onTransform(event->globalPos() - m_pointerStart, event->modifiers().testFlag(Qt::AltModifier), false);
	}

	void wheelEvent(QWheelEvent* event) override
	{
		if (interact)
			CGameUIView::wheelEvent(event);
		else if (onZoom && event->modifiers().testFlag(Qt::ControlModifier))
		{
			onZoom(event->angleDelta().y() > 0 ? 1 : -1);
			event->accept();
		}
	}

private:
	QPoint m_pointerStart;
	QPoint m_lastPointer;
	bool m_transforming = false;
	bool m_panning = false;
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

	struct STransform
	{
		TNodePath path;
		QByteArray id;
		Vec2 position = Vec2(ZERO);
		Vec2 size = Vec2(ZERO);
		Vec2 visualSize = Vec2(ZERO);
		Vec2 pivot = Vec2(ZERO);
		Vec2 anchorSpan = Vec2(ZERO);
		Vec2 minimum = Vec2(1, 1);
		Vec2 maximum = Vec2(8192, 8192);
		float aspectRatio = 0.0f;
		float layoutScale = 1.0f;
		bool freelyPositioned = false;
	};
	enum class EAnchorDrag { None, Point, Minimum, Maximum };
	enum class EArrange { Left, Center, Right, Top, Middle, Bottom, SpaceHorizontally, SpaceVertically };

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
		m_groups = new CCanvasComboBox();
		m_groups->setToolTip(tr("Preview a canvas group"));
		m_groups->setMinimumContentsLength(12);
		m_groups->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
		auto* aspect = new CCanvasComboBox();
		aspect->addItem(tr("Fit canvas"), -1.0f);
		aspect->addItem(tr("Fill pane"), 0.0f);
		aspect->addItem("16:9", 16.0f / 9.0f);
		aspect->addItem("4:3", 4.0f / 3.0f);
		aspect->addItem("21:9", 21.0f / 9.0f);
		aspect->addItem("9:16", 9.0f / 16.0f);
		aspect->setToolTip(tr("Choose a preview aspect ratio"));
		previewOptions->addWidget(aspect);
		auto* dpi = new CCanvasComboBox();
		dpi->addItems({ "100%", "125%", "150%", "200%" });
		dpi->setToolTip(tr("Preview density"));
		previewOptions->addWidget(dpi);
		auto* zoom = new CCanvasComboBox();
		for (int percent : { 50, 75, 100, 125, 150, 200, 250 })
			zoom->addItem(QString("%1%").arg(percent), percent / 100.0f);
		zoom->setCurrentIndex(2);
		zoom->setToolTip(tr("Ctrl+wheel zooms. Middle drag pans. Ctrl+drag an anchor. Ctrl+Alt+drag a control edge edits its margin."));
		previewOptions->addWidget(zoom);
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
		auto* previewData = previewMenu->addMenu(tr("Preview data"));
		previewData->addAction(tr("Sample values"), this, [this] { MockSelection(12); });
		previewData->addAction(tr("Empty list"), this, [this] { MockSelection(0); });
		previewData->addAction(tr("Large list (10,000 items)"), this, [this] { MockSelection(10000); });
		previewData->addAction(tr("Loading state"), this, [this]
		{
			if (const int loading = m_groups->findData("loading"); loading >= 0)
				m_groups->setCurrentIndex(loading);
			MockSelection(0);
			m_status->setText(tr("Previewing the loading state"));
		});
		auto* safeArea = previewMenu->addMenu(tr("Safe area"));
		safeArea->addAction(tr("Use canvas settings"), this, [this] { m_safeArea.reset(); ApplySafeArea(); });
		safeArea->addAction(tr("5% inset"), this, [this] { m_safeArea = Vec4(0.05f); ApplySafeArea(); });
		safeArea->addAction(tr("10% inset"), this, [this] { m_safeArea = Vec4(0.1f); ApplySafeArea(); });
		safeArea->addAction(tr("Edit insets…"), this, [this] { EditSafeArea(); });
		auto* presets = previewMenu->addMenu(tr("Preview presets"));
		connect(presets, &QMenu::aboutToShow, this, [this, presets, aspect, dpi] { PopulatePresets(*presets, *aspect, *dpi); });
		auto* themes = previewMenu->addMenu(tr("Preview theme"));
		connect(themes, &QMenu::aboutToShow, this, [this, themes] { PopulateThemes(*themes); });
		previewMenu->addAction(tr("Inspect selected node"), this, [this] { InspectSelection(); });
		previewMenu->addAction(tr("Live UI inspector…"), this, [this] { OpenLiveInspector(); });
		previewMenu->addAction(tr("Export C++ contract…"), this, [this] { ExportContract(); });
		previewMenu->addAction(tr("Go to validation error"), this, [this]
		{
			TNodePath path;
			if (!m_valid && !m_diagnosticNode.isEmpty() && FindPath(m_document, [this](const XmlNodeRef& node)
			{
				return m_diagnosticNode == node->getAttr("id") || m_diagnosticNode == node->getTag();
			}, path))
				SelectHierarchyPath(path);
		});
		auto* arrange = previewMenu->addMenu(tr("Arrange"));
		arrange->addAction(tr("Align left"), this, [this] { ArrangeSelection(EArrange::Left); });
		arrange->addAction(tr("Align center"), this, [this] { ArrangeSelection(EArrange::Center); });
		arrange->addAction(tr("Align right"), this, [this] { ArrangeSelection(EArrange::Right); });
		arrange->addAction(tr("Align top"), this, [this] { ArrangeSelection(EArrange::Top); });
		arrange->addAction(tr("Align middle"), this, [this] { ArrangeSelection(EArrange::Middle); });
		arrange->addAction(tr("Align bottom"), this, [this] { ArrangeSelection(EArrange::Bottom); });
		arrange->addAction(tr("Space horizontally"), this, [this] { ArrangeSelection(EArrange::SpaceHorizontally); });
		arrange->addAction(tr("Space vertically"), this, [this] { ArrangeSelection(EArrange::SpaceVertically); });
		auto* snap = arrange->addAction(tr("Snap to grid"));
		snap->setCheckable(true);
		snap->setChecked(true);
		connect(snap, &QAction::toggled, this, [this](bool enabled) { m_snapToGrid = enabled; });
		auto* snapElements = arrange->addAction(tr("Snap to sibling edges and spacing"));
		snapElements->setCheckable(true);
		snapElements->setChecked(true);
		connect(snapElements, &QAction::toggled, this, [this](bool enabled) { m_snapToElements = enabled; });
		auto* anchors = arrange->addMenu(tr("Anchor preset"));
		anchors->addAction(tr("Top left"), this, [this] { SetAnchorPreset(Vec2(ZERO), Vec2(ZERO)); });
		anchors->addAction(tr("Center"), this, [this] { SetAnchorPreset(Vec2(0.5f, 0.5f), Vec2(0.5f, 0.5f)); });
		anchors->addAction(tr("Stretch"), this, [this] { SetAnchorPreset(Vec2(ZERO), Vec2(1, 1)); });
		auto* pages = previewMenu->addMenu(tr("Preview page transition"));
		const auto previewPage = [this, test](const CAsset* target)
		{
			if (!target || !target->GetFilesCount())
				return;
			if (!m_view->PreviewPage(target->GetFile(0).c_str()))
			{
				m_status->setText(tr("Could not load the transition destination."));
				return;
			}
			if (ICryGameUI* ui = GetGameUI())
				ui->SetCanvasLocale(m_view->ActiveCanvas(), m_locale.constData());
			test->setChecked(true);
			m_view->setFocus(Qt::OtherFocusReason);
			m_status->setText(tr("Previewing %1. Use More > Preview return to go back.").arg(QString::fromUtf8(target->GetName().c_str())));
		};
		connect(pages, &QMenu::aboutToShow, this, [this, pages, previewPage]
		{
			pages->clear();
			CAssetManager* const manager = CAssetManager::GetInstance();
			CAsset* const source = GetAssetBeingEdited();
			if (manager && source)
			{
				std::vector<CAsset*> neighbours;
				manager->ForeachAssetOfType(source->GetType(), [&](CAsset* asset)
				{
					if (asset != source && asset->GetFilesCount() && asset->GetFolder().CompareNoCase(source->GetFolder()) == 0)
						neighbours.push_back(asset);
				});
				std::sort(neighbours.begin(), neighbours.end(), [](const CAsset* left, const CAsset* right)
				{
					return left->GetName().CompareNoCase(right->GetName()) < 0;
				});
				for (const CAsset* asset : neighbours)
				{
					pages->addAction(QString::fromUtf8(asset->GetName().c_str()), this,
					                 [manager, previewPage, metadata = asset->GetMetadataFile()]
					{
						previewPage(manager->FindAssetForMetadata(metadata.c_str()));
					});
				}
				if (!neighbours.empty())
					pages->addSeparator();
			}
			pages->addAction(tr("Browse…"), this, [previewPage]
			{
				previewPage(CAssetBrowserDialog::OpenSingleAssetForTypes({ CanvasType }));
			});
		});
		previewMenu->addAction(tr("Preview return"), this, [this]
		{
			m_view->ReturnToCanvas();
			m_status->clear();
		});
		auto* selectedTimeline = previewMenu->addAction(tr("Selected node timeline"));
		selectedTimeline->setCheckable(true);
		connect(selectedTimeline, &QAction::toggled, this, [this](bool selected)
		{
			m_selectedTimeline = selected;
			m_timelineInput.clear();
			RebuildAnimationTracks();
			m_view->SetPlayback(Cry::GameUI::ECanvasPlaybackState::Live);
			UpdateOverlay();
		});
		previewMenu->addAction(tr("Play selected animation"), this, [this] { PreviewAnimation(false); });
		previewMenu->addAction(tr("Reverse selected animation"), this, [this] { PreviewAnimation(true); });
		previewMenu->addAction(tr("Frame canvas"), this, [this, zoom] { m_pan = {}; zoom->setCurrentIndex(2); });
		previewMenu->addSeparator();
		previewMenu->addAction(tr("Add translation"), this, [this] { AddTranslation(); });
		previewMenu->addAction(tr("Preview animation…"), this, [this] { ChooseAnimation(); });
		previewMenu->addAction(tr("Add animation event…"), this, [this] { AddAnimationCue(); });
		auto* startingLayouts = previewMenu->addMenu(tr("Load starting layout"));
		connect(previewMenu, &QMenu::aboutToShow, this, [this, startingLayouts]
		{
			startingLayouts->setEnabled(m_document && m_document->isTag("Canvas") && !m_document->getChildCount());
		});
		connect(startingLayouts, &QMenu::aboutToShow, this, [this, startingLayouts]
		{
			startingLayouts->clear();
			CAssetManager* const manager = CAssetManager::GetInstance();
			if (manager)
			{
				std::map<QString, string> templates;
				manager->ForeachAssetOfType(manager->FindAssetType(CanvasType), [&](const CAsset* asset)
				{
					constexpr auto directory = "Templates/";
					const QString folder = QString::fromUtf8(asset->GetFolder().c_str());
					if (asset != GetAssetBeingEdited() && asset->GetFilesCount() == 1 && folder.startsWith(directory, Qt::CaseInsensitive))
						templates.emplace(folder.mid(static_cast<int>(std::strlen(directory))) + QString::fromUtf8(asset->GetName().c_str()),
						                  asset->GetMetadataFile());
				});
				for (const auto& item : templates)
					startingLayouts->addAction(item.first, this, [this, manager, metadata = item.second]
					{
						LoadCanvasTemplate(manager->FindAssetForMetadata(metadata.c_str()));
					});
				if (!templates.empty())
					startingLayouts->addSeparator();
			}
			startingLayouts->addAction(tr("Browse…"), this, [this]
			{
				LoadCanvasTemplate(CAssetBrowserDialog::OpenSingleAssetForTypes({ CanvasType }));
			});
		});
		auto* autoKey = previewMenu->addAction(tr("Auto Key"));
		autoKey->setCheckable(true);
		autoKey->setToolTip(tr("Record position, color and rotation edits at the playhead. A new track at zero holds its first value."));
		connect(autoKey, &QAction::toggled, this, [this](bool enabled) { m_autoKey = enabled; });
		auto* setKey = previewMenu->addAction(tr("Set animation key at playhead…"), this, [this] { SetAnimationKey(); });
		connect(previewMenu, &QMenu::aboutToShow, this, [this, setKey]
		{
			setKey->setEnabled(CanKeySelection());
		});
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
		auto* paletteSearch = new QSearchBox();
		paletteSearch->setPlaceholderText(tr("Find a control…"));
		paletteSearch->EnableContinuousSearch(true);
		paletteSearch->SetSearchFunction([palette](const QString& search) { palette->SetFilter(search.trimmed()); });
		paletteLayout->addWidget(paletteSearch);
		palette->setToolTip(tr("Drag a control onto the canvas or double-click to add it."));
		paletteLayout->addWidget(palette, 1);
		m_layers = new CLayoutTree();
		m_layers->setColumnCount(3);
		m_layers->header()->setStretchLastSection(false);
		m_layers->header()->setSectionResizeMode(0, QHeaderView::Stretch);
		m_layers->header()->setSectionResizeMode(PreviewVisibilityColumn, QHeaderView::Fixed);
		m_layers->header()->resizeSection(PreviewVisibilityColumn,
			m_layers->style()->pixelMetric(QStyle::PM_SmallIconSize, nullptr, m_layers) + 10);
		m_layers->header()->setSectionResizeMode(EditLockColumn, QHeaderView::Fixed);
		m_layers->header()->resizeSection(EditLockColumn, m_layers->header()->sectionSize(PreviewVisibilityColumn));
		m_layers->setMinimumWidth(150);
		m_layers->setHeaderHidden(true);
		m_layers->setRootIsDecorated(true);
		m_layers->setIndentation(13);
		m_layers->setUniformRowHeights(true);
		m_layers->setSelectionMode(QAbstractItemView::ExtendedSelection);
		m_layers->setDragDropMode(QAbstractItemView::InternalMove);
		m_layers->setToolTip(tr("Drag to use the new parent's layout. Hold Shift to keep the position in an absolute layout."));
		m_layers->setContextMenuPolicy(Qt::CustomContextMenu);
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
		auto* focusPreview = new QPushButton(tr("Focus"));
		focusPreview->setCheckable(true);
		focusPreview->setToolTip(tr("Give the preview the full width of the editor pane"));
		previewBar->addWidget(focusPreview);
		m_previewReadout = new QLabel();
		previewBar->addWidget(m_previewReadout);
		previewLayout->addLayout(previewBar);
		previewLayout->addLayout(previewOptions);
		auto* viewportFrame = new QWidget();
		auto* viewportLayout = new QGridLayout(viewportFrame);
		viewportLayout->setContentsMargins(0, 0, 0, 0);
		viewportLayout->setSpacing(0);
		auto* topRuler = new CCanvasRuler(Qt::Horizontal, viewportFrame);
		auto* sideRuler = new CCanvasRuler(Qt::Vertical, viewportFrame);
		topRuler->hide();
		sideRuler->hide();
		viewportLayout->addWidget(topRuler, 0, 1);
		viewportLayout->addWidget(sideRuler, 1, 0);
		viewportLayout->setColumnStretch(1, 1);
		viewportLayout->setRowStretch(1, 1);
		auto* previewHost = new QWidget(viewportFrame);
		previewHost->setBackgroundRole(QPalette::Dark);
		previewHost->setAutoFillBackground(true);
		previewHost->setMinimumSize(250, 140);
		m_view = new CAuthoringView(previewHost);
		m_view->setMinimumSize(1, 1);
		m_view->hide();
		viewportLayout->addWidget(previewHost, 1, 1);
		previewLayout->addWidget(viewportFrame, 1);
		m_timelineBar = new QWidget();
		auto* timelineLayout = new QVBoxLayout(m_timelineBar);
		timelineLayout->setContentsMargins(0, 0, 0, 0);
		auto* playbackLayout = new QHBoxLayout();
		playbackLayout->setContentsMargins(0, 0, 0, 0);
		m_play = new QPushButton(tr("Play"));
		m_play->setCheckable(true);
		m_play->setToolTip(tr("Play or pause the canvas and its backdrop"));
		playbackLayout->addWidget(m_play);
		m_timeline = new QSlider(Qt::Horizontal);
		m_timeline->setToolTip(tr("Scrub the animation playhead"));
		playbackLayout->addWidget(m_timeline, 1);
		timelineLayout->addLayout(playbackLayout);
		m_trackScroll = new QScrollArea();
		m_trackScroll->setMaximumHeight(164);
		m_trackScroll->setWidgetResizable(true);
		m_trackScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
		m_tracks = new CAnimationTracks();
		m_trackScroll->setWidget(m_tracks);
		timelineLayout->addWidget(m_trackScroll);
		m_tracks->seek = [this](int time) { m_timeline->setValue(time); };
		m_tracks->select = [this](const TNodePath& path) { SelectHierarchyPath(path); };
		m_tracks->moveKeys = [this](const QVector<TNodePath>& keys, int delta) { MoveAnimationKeys(keys, delta); };
		m_timelineBar->hide();
		previewLayout->addWidget(m_timelineBar);
		panes->addWidget(previewPanel);

		auto* inspector = WorkPanel();
		auto* inspectorLayout = new QVBoxLayout(inspector);
		inspectorLayout->setContentsMargins(8, 8, 8, 8);
		inspectorLayout->addWidget(SectionTitle(tr("Inspector")));
		m_selectedNode = new QLabel();
		inspectorLayout->addWidget(m_selectedNode);
		m_hiddenAtStart = new QCheckBox(tr("Hidden at start"));
		m_hiddenAtStart->setToolTip(tr("Save the control's initial hidden state in the asset."));
		m_hiddenAtStart->hide();
		inspectorLayout->addWidget(m_hiddenAtStart);
		m_controlState = new CCanvasComboBox();
		m_controlState->setToolTip(tr("Preview the selected control's visual state"));
		for (const auto& state : std::initializer_list<std::pair<QString, UI::EPreviewControlState>>{
			{ tr("Live state"), UI::EPreviewControlState::Live },
			{ tr("Normal"), UI::EPreviewControlState::Normal }, { tr("Hovered"), UI::EPreviewControlState::Hovered },
			{ tr("Focused"), UI::EPreviewControlState::Focused }, { tr("Pressed"), UI::EPreviewControlState::Pressed },
			{ tr("Checked"), UI::EPreviewControlState::Checked }, { tr("Disabled"), UI::EPreviewControlState::Disabled } })
			m_controlState->addItem(state.first, static_cast<int>(state.second));
		m_controlState->hide();
		inspectorLayout->addWidget(m_controlState);
		m_widgetOverrides = new QPushButton(tr("Widget overrides…"));
		m_widgetOverrides->hide();
		inspectorLayout->addWidget(m_widgetOverrides);
		m_propertyPages = new QTabBar();
		m_propertyPages->setExpanding(true);
		m_propertyPages->setElideMode(Qt::ElideNone);
		m_propertyPages->setUsesScrollButtons(false);
		m_propertyPages->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
		m_propertyPages->addTab(tr("Layout"));
		m_propertyPages->addTab(tr("Appearance"));
		m_propertyPages->addTab(tr("Behavior"));
		for (int page = 0; page < m_propertyPages->count(); ++page)
			m_propertyPages->setTabToolTip(page, m_propertyPages->tabText(page));
		inspectorLayout->addWidget(m_propertyPages);
		auto* propertySearch = new QSearchBox();
		propertySearch->setPlaceholderText(tr("Find a property…"));
		propertySearch->EnableContinuousSearch(true);
		inspectorLayout->addWidget(propertySearch);
		m_properties = new QTableWidget();
		m_properties->setStyleSheet(QStringLiteral("QTableWidget { selection-background-color: palette(mid); selection-color: palette(text); }"));
		m_properties->setColumnCount(2);
		m_properties->setHorizontalHeaderLabels({ tr("Property"), tr("Value") });
		m_properties->horizontalHeader()->setStretchLastSection(true);
		m_properties->horizontalHeader()->resizeSection(0, 105);
		m_properties->verticalHeader()->hide();
		m_properties->verticalHeader()->setDefaultSectionSize(26);
		m_properties->setShowGrid(false);
		m_properties->setMinimumWidth(164);
		m_properties->setItemDelegateForColumn(1, new CPropertyDelegate(m_properties));
		m_properties->setContextMenuPolicy(Qt::CustomContextMenu);
		inspectorLayout->addWidget(m_properties, 1);
		propertySearch->SetSearchFunction([this](const QString& text)
		{
			m_propertyFilter = text.trimmed();
			FilterProperties();
		});
		panes->addWidget(inspector);
		panes->setSizes({ 212, 560, 276 });
		panes->setStretchFactor(1, 1);
		connect(focusPreview, &QPushButton::toggled, this, [navigation, inspector](bool focused)
		{
			navigation->setVisible(!focused);
			inspector->setVisible(!focused);
		});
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
		connect(test, &QPushButton::toggled, this, [this](bool on)
		{
			m_view->interact = on;
			m_controlState->setEnabled(!on);
			ApplyControlState();
			if (!on && m_view->IsPreviewingPage())
			{
				m_view->StopPagePreview();
				m_status->clear();
			}
			UpdateOverlay();
		});
		connect(addOverride, &QPushButton::clicked, this, [this] { AddOverride(); });
		connect(duplicate, &QPushButton::clicked, this, [this] { DuplicateSelection(); });
		connect(remove, &QPushButton::clicked, this, [this] { DeleteSelection(); });
		connect(new QShortcut(QKeySequence::Copy, m_layers, nullptr, nullptr, Qt::WidgetWithChildrenShortcut),
			&QShortcut::activated, this, [this] { CopySelection(); });
		connect(new QShortcut(QKeySequence::Paste, m_layers, nullptr, nullptr, Qt::WidgetWithChildrenShortcut),
			&QShortcut::activated, this, [this] { PasteSelection(); });
		connect(m_timeline, &QSlider::valueChanged, this, &CCanvasAssetEditor::SeekTimeline);
		connect(m_play, &QPushButton::toggled, this, [this](bool playing)
		{
			m_view->SetPlayback(playing ? Cry::GameUI::ECanvasPlaybackState::Playing : Cry::GameUI::ECanvasPlaybackState::Paused);
			UpdateCanvasTimeline();
		});
		connect(m_propertyPages, &QTabBar::currentChanged, this, [this](int) { RefreshProperties(); });
		connect(m_controlState, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int)
		{
			m_view->SetPlayback(UI::ECanvasPlaybackState::Live);
			ApplyControlState();
		});
		connect(m_widgetOverrides, &QPushButton::clicked, this, [this] { ShowWidgetOverrides(m_selection); });
		treeSearch->SetSearchFunction([this](const QString& text)
		{
			m_treeFilter = text;
			FilterHierarchy();
		});
		connect(m_groups, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) { RefreshPreview(); });
		connect(aspect, qOverload<int>(&QComboBox::activated), this, [this](int) { m_view->SetPreviewResolution({}); });
		connect(dpi, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int index)
		{
			const float densities[] = { 1.0f, 1.25f, 1.5f, 2.0f };
			m_view->SetPreviewDensity(densities[index]);
		});
		connect(overlay, &QPushButton::toggled, this, [this, topRuler, sideRuler](bool enabled)
		{
			m_overlay = enabled;
			topRuler->setVisible(enabled);
			sideRuler->setVisible(enabled);
			UpdateOverlay();
		});
		m_layers->moveNodes = [this](const QList<QTreeWidgetItem*>& items, QTreeWidgetItem* target, int side, bool keepPosition)
		{
			MoveSelection(items, target, side, keepPosition);
		};
		connect(m_layers, &QTreeWidget::customContextMenuRequested, this, [this](const QPoint& point) { HierarchyMenu(point); });
		connect(m_layers, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem* item, int column)
		{
			const XmlNodeRef node = NodeAt(m_document, ItemPath(item));
			if (column == PreviewVisibilityColumn)
				TogglePreviewVisibility(node);
			else if (column == EditLockColumn && HasNodeVisibility(node))
				ToggleNodeLock(node->getAttr("id"));
		});
		connect(m_layers, &QTreeWidget::itemCollapsed, this, [this](QTreeWidgetItem* item) { RememberExpansion(*item, false); });
		connect(m_layers, &QTreeWidget::itemExpanded, this, [this](QTreeWidgetItem* item) { RememberExpansion(*item, true); });
		connect(m_layers, &QTreeWidget::itemSelectionChanged, this, [this] { RefreshProperties(); });
		connect(m_hiddenAtStart, &QCheckBox::clicked, this, [this](bool hidden)
		{
			EditProperty("hidden", "1", !hidden);
		});
		connect(palette, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem* item, int)
		{
			if (item->parent())
			{
				const QByteArray widget = item->data(0, Qt::UserRole).toByteArray();
				AddElement(widget.isEmpty() ? item->text(0).toLatin1() : QByteArray("Instance"), widget,
				           QPointF(m_view->width() / 2, m_view->height() / 2));
			}
		});
		connect(m_layers, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem* current, QTreeWidgetItem*)
		{
			m_selection = ItemPath(current);
			RefreshProperties();
			if (m_document && (m_document->isTag("Styles") || PreviewGroup() != m_shownGroup))
				RefreshPreview();
			else
			{
				ApplyControlState();
				UpdateOverlay();
			}
		});
		connect(m_properties, &QTableWidget::itemChanged, this, [this](QTableWidgetItem* item)
		{
			if (item->column() != 1 || !m_document)
				return;
			const QByteArray name = m_properties->item(item->row(), 0)->data(Qt::UserRole).toString().toLatin1();
			const QByteArray value = item->text().toUtf8();
			EditProperty(name, value, false);
		});
		connect(m_properties, &QTableWidget::customContextMenuRequested, this, [this](const QPoint& point)
		{
			const auto* item = m_properties->itemAt(point);
			if (!item || !m_document)
				return;
			const QByteArray name = m_properties->item(item->row(), 0)->data(Qt::UserRole).toByteArray();
			QMenu menu(this);
			if (const auto* property = VectorProperty(name))
				menu.addAction(tr("Edit components…"), this, [this, property] { EditComponents(*property); });
			menu.addAction(tr("Restore default"), this, [this, name] { EditProperty(name, {}, true); });
			if (const XmlNodeRef node = NodeAt(m_document, m_selection); node && node->isTag("Override")
			    && node->haveAttr(name.constData()) && IsApplicableOverride(name))
				menu.addAction(tr("Apply value to source widget"), this, [this, name] { ApplyWidgetOverride(name); });
			if (GetAssetBeingEdited() && std::strcmp(GetAssetBeingEdited()->GetType()->GetTypeName(), WidgetType) == 0)
				menu.addAction(tr("Expose as widget parameter"), this, [this, name] { ExposeParameter(name); });
			menu.exec(m_properties->viewport()->mapToGlobal(point));
		});
		connect(m_properties, &QTableWidget::cellDoubleClicked, this, [this](int row, int column)
		{
			if (column == 0)
				PickProperty(row);
		});

		m_view->onDrop = [this](const QByteArray& tag, const QByteArray& path, const QPointF& point) { AddElement(tag, path, point); };
		m_view->onSelect = [this](const QPointF& point) { SelectAt(point); };
		m_view->setContextMenuPolicy(Qt::CustomContextMenu);
		connect(m_view, &QWidget::customContextMenuRequested, this, [this](const QPoint& point)
		{
			if (m_view->interact || !m_document)
				return;
			SelectAt(point);
			if (!HasNodeVisibility(NodeAt(m_document, m_selection)) || IsLocked(m_selection))
				return;
			QMenu menu(this);
			menu.addAction(tr("Bring forward"), this, [this] { ReorderSelection(1); });
			menu.addAction(tr("Send backward"), this, [this] { ReorderSelection(-1); });
			menu.exec(m_view->mapToGlobal(point));
		});
		m_view->onBeginTransform = [this](const QPointF& point) { return BeginTransform(point); };
		m_view->onTransform = [this](const QPoint& delta, bool fine, bool finish) { TransformSelection(delta, fine, finish); };
		m_view->onPan = [this](const QPoint& delta) { m_pan += delta; };
		m_view->onZoom = [zoom](int delta) { zoom->setCurrentIndex(qBound(0, zoom->currentIndex() + delta, zoom->count() - 1)); };
		auto* timer = new QTimer(this);
		connect(timer, &QTimer::timeout, this, [this, aspect, previewHost, zoom, topRuler, sideRuler]
		{
			if (!m_view->GetCanvas())
			{
				topRuler->SetRange(0, 0);
				sideRuler->SetRange(0, 0);
				return;
			}

			float ratio = aspect->currentData().toFloat();
			const QSize resolution = m_view->GetPreviewResolution();
			if (!resolution.isEmpty())
				ratio = static_cast<float>(resolution.width()) / resolution.height();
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
				size *= zoom->currentData().toFloat();
				const QPoint center = previewHost->contentsRect().center() + m_pan;
				const QRect geometry(center - QPoint(size.width() / 2, size.height() / 2), size);
				if (geometry != m_view->geometry())
					m_view->setGeometry(geometry);
				const QSize extent = resolution.isEmpty() ? size : resolution;
				const QString label = QString("%1 × %2").arg(extent.width()).arg(extent.height());
				if (label != m_previewReadout->text())
					m_previewReadout->setText(label);
			}
			m_view->Draw();
			if (m_overlay)
			{
				const Vec2 client = m_view->PreviewClientSize();
				Vec2 origin(ZERO);
				float layoutScale = 0.0f;
				ICryGameUI* ui = GetGameUI();
				if (ui && client.x > 0 && client.y > 0
				    && ui->GetCanvasTransform(m_view->GetCanvas(), origin, layoutScale))
				{
					const QRect target = m_view->geometry();
					const double x = target.width() / client.x;
					const double y = target.height() / client.y;
					topRuler->SetRange(target.left() + origin.x * x, layoutScale * x);
					sideRuler->SetRange(target.top() + origin.y * y, layoutScale * y);
				}
			}
			if (ICryGameUI* ui = GetGameUI(); ui && ui->GetNodeVisibilityRevision(m_view->GetCanvas()) != m_visibilityRevision)
				RefreshPreviewVisibilityIcons();
			if (!m_selectedTimeline)
				UpdateCanvasTimeline();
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
						LoadDocument(asset, m_selection, true);
					else if (asset->GetFilesCount() == 1)
						m_sourceFile = AssetFilePath(asset->GetFile(0));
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
		m_previewTheme.clear();
		return LoadDocument(asset, {});
	}

	void OnCloseAsset() override
	{
		++m_session;
		m_saved.clear();
		m_sourceFile.clear();
		m_lockedNodes.clear();
		m_previewVisibility.clear();
		m_controlState->setCurrentIndex(0);
		m_visibilityBeforeIsolation.reset();
		m_collapsedHierarchy.clear();
		m_timelineClip.clear();
		m_timelineInput.clear();
		m_previewInputs.clear();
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
		asset.SetDependencies(CollectDependencies(m_document));
		m_saved = m_document->getXML().c_str();
		WatchFiles();
		m_status->clear();
		return true;
	}

private:
	bool LoadDocument(CAsset* asset, const TNodePath& selection, bool skipUnchanged = false)
	{
		if (asset->GetFilesCount() != 1)
			return false;
		const XmlNodeRef root = gEnv->pSystem->LoadXmlFromFile(asset->GetFile(0));
		if (!root || (!root->isTag("Canvas") && !root->isTag("Styles")))
			return false;
		m_sourceFile = AssetFilePath(asset->GetFile(0));
		const string saved = root->getXML().c_str();
		if (skipUnchanged && m_saved == saved)
			return true;
		++m_session;
		m_saved = saved;
		SetDocument(root, selection);
		return true;
	}

	void WatchFiles()
	{
		if (!m_watch.files().isEmpty())
			m_watch.removePaths(m_watch.files());
		QStringList files;
		if (!m_sourceFile.isEmpty() && QFileInfo::exists(m_sourceFile))
			files.push_back(m_sourceFile);
		if (m_document)
			VisitDependencies(m_document, [&files](const XmlNodeRef&, const char*, const char* path)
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

	void PopulateThemes(QMenu& menu)
	{
		menu.clear();
		menu.addAction(tr("Use asset theme"), this, [this] { m_previewTheme.clear(); RefreshPreview(); RefreshProperties(); });
		if (!m_document || !m_document->isTag("Canvas"))
			return;
		CAssetManager* const manager = CAssetManager::GetInstance();
		std::map<QString, QByteArray> themes;
		manager->ForeachAssetOfType(manager->FindAssetType(StyleType), [&](const CAsset* asset)
		{
			if (asset->GetFilesCount() == 1 && *asset->GetFile(0).c_str() != '%')
				themes.emplace(QString::fromUtf8(asset->GetName().c_str()), asset->GetFile(0).c_str());
		});
		for (const auto& theme : themes)
			menu.addAction(theme.first, this, [this, path = theme.second]
			{
				ICryGameUI* ui = GetGameUI();
				const XmlNodeRef preview = m_document->clone();
				preview->setAttr("styles", path.constData());
				UI::SAssetDiagnostic diagnostic;
				if (!ui || !ui->ValidateAsset(preview, GetAssetBeingEdited()->GetFile(0), diagnostic))
				{
					m_status->setText(tr("Could not preview this theme. %1").arg(QString::fromUtf8(diagnostic.message.c_str())));
					return;
				}
				m_previewTheme = path;
				RefreshPreview();
				RefreshProperties();
			});
	}

	XmlNodeRef ApplyPreviewOverrides(const XmlNodeRef& document) const
	{
		if (m_previewTheme.isEmpty() || !document->isTag("Canvas"))
			return document;
		const XmlNodeRef preview = document->clone();
		preview->setAttr("styles", m_previewTheme.constData());
		return preview;
	}

	void ApplySafeArea()
	{
		if (ICryGameUI* ui = GetGameUI(); ui && m_view->GetCanvas())
		{
			ui->SetCanvasSafeArea(m_view->GetCanvas(), m_safeArea ? &*m_safeArea : nullptr);
			ui->MeasureCanvas(m_view->GetCanvas(), m_view->PreviewClientSize());
			UpdateOverlay();
		}
	}

	void EditSafeArea()
	{
		CEditorDialog dialog("GameUISafeArea", this, false);
		dialog.setWindowTitle(tr("Device safe area"));
		auto* layout = new QVBoxLayout(&dialog);
		layout->addWidget(new QLabel(tr("Insets as a percentage of the preview area"), &dialog));
		const QString labels[] = { tr("Left"), tr("Top"), tr("Right"), tr("Bottom") };
		QNumericBox* fields[4];
		const Vec4 current = m_safeArea.value_or(Vec4(ZERO));
		for (int i = 0; i < 4; ++i)
		{
			auto* row = new QHBoxLayout();
			row->addWidget(new QLabel(labels[i], &dialog), 1);
			fields[i] = new QNumericBox(&dialog);
			fields[i]->setMinimum(0);
			fields[i]->setMaximum(45);
			fields[i]->setPrecision(1);
			fields[i]->setValue(current[i] * 100.0f);
			row->addWidget(fields[i]);
			layout->addLayout(row);
		}
		auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
		layout->addWidget(buttons);
		connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
		connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
		if (dialog.exec() == QDialog::Accepted)
		{
			Vec4 insets(ZERO);
			for (int i = 0; i < 4; ++i)
				insets[i] = static_cast<float>(fields[i]->value() * 0.01);
			m_safeArea = insets;
			ApplySafeArea();
		}
	}

	void PopulatePresets(QMenu& menu, QComboBox& aspect, QComboBox& dpi)
	{
		menu.clear();
		CPersonalizationManager* const settings = GetIEditor()->GetPersonalizationManager();
		static constexpr auto module = "GameUICanvasEditor";
		static constexpr auto property = "PreviewPresets";
		const QVariantMap saved = settings->GetProjectProperty(module, property).toMap();
		for (const QSize resolution : { QSize(1280, 720), QSize(1920, 1080), QSize(2560, 1440), QSize(1080, 1920) })
			menu.addAction(QString("%1 × %2").arg(resolution.width()).arg(resolution.height()), this,
			               [this, resolution] { m_view->SetPreviewResolution(resolution); });
		menu.addAction(tr("Use pane size"), this, [this] { m_view->SetPreviewResolution({}); });
		auto* devices = menu.addMenu(tr("Device profiles"));
		const auto profile = [this, devices, &dpi](const QString& label, const QSize& size, int density, const Vec4& insets)
		{
			devices->addAction(label, this, [this, size, density, insets, &dpi]
			{
				m_view->SetPreviewResolution(size);
				dpi.setCurrentIndex(density);
				m_safeArea = insets;
				ApplySafeArea();
			});
		};
		profile(tr("Desktop ultrawide · 3440 × 1440"), { 3440, 1440 }, 0, Vec4(ZERO));
		profile(tr("Tablet landscape · 2048 × 1536"), { 2048, 1536 }, 2, Vec4(0.015f, 0.02f, 0.015f, 0.04f));
		profile(tr("Phone portrait · 1080 × 2340"), { 1080, 2340 }, 3, Vec4(0.02f, 0.05f, 0.02f, 0.035f));
		profile(tr("Phone landscape · 2340 × 1080"), { 2340, 1080 }, 3, Vec4(0.035f, 0.02f, 0.05f, 0.02f));
		menu.addAction(tr("Rotate preview clockwise"), this, [this]
		{
			const QSize size = m_view->GetPreviewResolution().isEmpty() ? m_view->size() : m_view->GetPreviewResolution();
			m_view->SetPreviewResolution({ size.height(), size.width() });
			if (m_safeArea)
				m_safeArea = Vec4(m_safeArea->w, m_safeArea->x, m_safeArea->y, m_safeArea->z);
			ApplySafeArea();
		});
		menu.addSeparator();
		const QSize resolution = m_view->GetPreviewResolution().isEmpty() ? m_view->size() : m_view->GetPreviewResolution();
		if (m_document && !resolution.isEmpty())
		{
			const QString insets = m_safeArea ? tr("%1/%2/%3/%4% inset").arg(m_safeArea->x * 100).arg(m_safeArea->y * 100)
				.arg(m_safeArea->z * 100).arg(m_safeArea->w * 100) : tr("asset safe area");
			const QString title = tr("%1 × %2 at %3, %4").arg(resolution.width()).arg(resolution.height()).arg(dpi.currentText(), insets);
			auto* save = menu.addAction(tr("Save current preview"));
			connect(save, &QAction::triggered, this,
			        [this, settings, saved = saved, title, resolution, aspectIndex = aspect.currentIndex(), dpiIndex = dpi.currentIndex()]() mutable
			{
				if (saved.size() >= 24 && !saved.contains(title))
				{
					m_status->setText(tr("Remove a saved preview before adding one."));
					return;
				}
				QVariantList values{ resolution.width(), resolution.height(), aspectIndex, dpiIndex, -1.0f };
				if (m_safeArea)
					values = { resolution.width(), resolution.height(), aspectIndex, dpiIndex, m_safeArea->x, m_safeArea->y, m_safeArea->z, m_safeArea->w };
				saved[title] = values;
				settings->SetProjectProperty(module, property, saved);
			});
		}
		if (!saved.isEmpty())
		{
			auto* remove = menu.addMenu(tr("Remove saved preview"));
			for (auto it = saved.constBegin(); it != saved.constEnd(); ++it)
			{
				const QVariantList values = it.value().toList();
				if (values.size() != 5 && values.size() != 8)
					continue;
				menu.addAction(it.key(), this, [this, &aspect, &dpi, values]
				{
					m_view->SetPreviewResolution({ qBound(1, values[0].toInt(), 7680), qBound(1, values[1].toInt(), 7680) });
					aspect.setCurrentIndex(qBound(0, values[2].toInt(), aspect.count() - 1));
					dpi.setCurrentIndex(qBound(0, values[3].toInt(), dpi.count() - 1));
					m_safeArea.reset();
					if (values.size() == 8)
						m_safeArea = Vec4(qBound(0.0f, values[4].toFloat(), 0.45f), qBound(0.0f, values[5].toFloat(), 0.45f),
							qBound(0.0f, values[6].toFloat(), 0.45f), qBound(0.0f, values[7].toFloat(), 0.45f));
					else if (values[4].toFloat() >= 0)
						m_safeArea = Vec4(qBound(0.0f, values[4].toFloat(), 0.1f));
					ApplySafeArea();
				});
				auto* forget = remove->addAction(it.key());
				connect(forget, &QAction::triggered, this, [settings, saved = saved, title = it.key()]() mutable
				{
					saved.remove(title);
					settings->SetProjectProperty(module, property, saved);
				});
			}
		}
	}

	void LoadCanvasTemplate(const CAsset* source)
	{
		if (!m_document || !m_document->isTag("Canvas") || m_document->getChildCount())
		{
			m_status->setText(tr("Open an empty canvas to load a starting layout."));
			return;
		}
		const CAsset* target = GetAssetBeingEdited();
		if (!source || !target || source == target || source->GetFilesCount() != 1)
			return;
		const XmlNodeRef document = gEnv->pSystem->LoadXmlFromFile(source->GetFile(0));
		ICryGameUI* ui = GetGameUI();
		UI::SAssetDiagnostic diagnostic;
		if (!document || !ui || !ui->ValidateAsset(document, target->GetFile(0), diagnostic))
		{
			m_status->setText(tr("Could not load the template layout. %1").arg(QString::fromUtf8(diagnostic.message.c_str())));
			return;
		}
		Commit(document->clone(), {}, "Load Game UI template layout");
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
		RebuildAnimationTracks();
		if (!m_document)
		{
			m_view->Clear();
			m_view->hide();
			m_timelineBar->hide();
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
			m_diagnosticNode = diagnostic.node.c_str();
			m_status->setText(ui ? QString("%1:%2 [%3.%4] %5")
				.arg(QString::fromUtf8(diagnostic.path.c_str())).arg(diagnostic.line)
				.arg(QString::fromUtf8(diagnostic.node.c_str()), QString::fromUtf8(diagnostic.property.c_str()),
				     QString::fromUtf8(diagnostic.message.c_str())) : tr("CryGameUI is unavailable."));
			return;
		}
		m_diagnosticNode.clear();
		XmlNodeRef preview = m_document;
		if (m_document->isTag("Styles"))
		{
			preview = gEnv->pSystem->CreateXmlNode("Canvas");
			preview->setAttr("version", 2);
			preview->setAttr("size", Vec2(640, 360));
			preview->setAttr("backdrop", "#00000000");
			XmlNodeRef sample = preview->newChild("Button");
			XmlNodeRef style = NodeAt(m_document, m_selection);
			for (int depth = 0; style && style->isTag("Style") && depth < 64; ++depth)
			{
				for (int i = 0; i < style->getNumAttributes(); ++i)
				{
					const char* name = nullptr;
					const char* value = nullptr;
					if (style->getAttributeByIndex(i, &name, &value) && !sample->haveAttr(name))
						sample->setAttr(name, value);
				}
				const QByteArray parent = style->getAttr("extends");
				TNodePath ancestor;
				style = !parent.isEmpty() && FindPath(m_document, [&parent](const XmlNodeRef& node)
					{ return node->isTag("Style") && parent == node->getAttr("id"); }, ancestor)
					? NodeAt(m_document, ancestor) : XmlNodeRef();
			}
			if (m_document->haveAttr("font"))
				preview->setAttr("font", m_document->getAttr("font"));
			sample->setAttr("id", "stylePreview");
			sample->setAttr("size", Vec2(288, 60));
			sample->setAttr("position", Vec2(176, 150));
			sample->setAttr("text", "Style preview");
		}
		if (preview == m_document)
			preview = ApplyPreviewOverrides(preview);
		m_valid = m_view->Load(preview);
		m_status->setText(!m_valid ? tr("The asset is invalid. The preview still shows the last valid version.") : QString());
		if (!m_valid)
			return;
		if (!m_view->SetPreviewBackdrop(preview->getAttr("previewBackdrop")))
			m_status->setText(tr("Could not load the preview backdrop."));
		preview->getAttr("size", m_previewSize);
		ui->SetCanvasLocale(m_view->GetCanvas(), m_locale.constData());
		m_shownGroup = PreviewGroup();
		if (!m_shownGroup.isEmpty())
			ui->SetGroupPreview(m_view->GetCanvas(), m_shownGroup.constData(), true);
		ApplyPreviewVisibility();
		ApplyControlState();
		ApplySafeArea();
		for (auto input = m_previewInputs.cbegin(); input != m_previewInputs.cend(); ++input)
			ui->SetBinding(m_view->GetCanvas(), input.key().constData(), UI::SBindingValue::Number(input.value() / 1000.0f));
		if (!m_timelineClip.isEmpty() && !ui->PreviewNamedAnimation(m_view->GetCanvas(), m_timelineClip.constData()))
			m_timelineClip.clear();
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
					const char* id = element->getAttr(element->isTag("Override") ? "target" : element->isTag("Column") ? "field" : "id");
					auto* item = new QTreeWidgetItem(branch, { QString::fromUtf8(*id ? id : element->getTag()) });
					item->setToolTip(0, QString::fromUtf8(element->getTag()));
					path.push_back(i);
					const bool canLock = HasNodeVisibility(element) && *id;
					if (IsLocked(path))
					{
						item->setFlags(item->flags() & ~Qt::ItemIsDragEnabled);
						item->setForeground(0, palette().brush(QPalette::Disabled, QPalette::Text));
					}
					if (canLock)
					{
						const bool locked = m_lockedNodes.contains(QByteArray(id));
						item->setIcon(EditLockColumn, IsLocked(path) ? m_lockClosed : m_lockOpen);
						item->setToolTip(EditLockColumn, locked ? tr("Unlock this control")
							: IsLocked(path) ? tr("Locked by a parent") : tr("Lock this control"));
					}
					QVariantList indices;
					for (const int index : path)
						indices.push_back(index);
					item->setData(0, Qt::UserRole, indices);
					if (m_selection == path)
						selected = item;
					populate(element, item, path);
					item->setExpanded(!m_collapsedHierarchy.contains(QByteArray(id)));
					path.pop_back();
				}
			};
			populate(m_document, root, {});
			root->setExpanded(true);
			m_layers->setCurrentItem(selected);
		}
		RefreshPreviewVisibilityIcons();
		RefreshProperties();
		FilterHierarchy();
	}

	void RememberExpansion(const QTreeWidgetItem& item, bool expanded)
	{
		if (!m_treeFilter.isEmpty())
			return;
		const XmlNodeRef node = NodeAt(m_document, ItemPath(&item));
		const QByteArray id(node ? node->getAttr("id") : "");
		if (id.isEmpty())
			return;
		if (expanded)
			m_collapsedHierarchy.remove(id);
		else
			m_collapsedHierarchy.insert(id);
	}

	void ToggleNodeLock(const QByteArray& id)
	{
		if (id.isEmpty())
			return;
		const auto selection = SelectedPaths(m_layers->selectedItems());
		if (!m_lockedNodes.remove(id))
			m_lockedNodes.insert(id);
		RebuildHierarchy();
		RestoreSelection(selection);
	}

	void ApplyControlState()
	{
		ICryGameUI* ui = GetGameUI();
		if (!ui || !m_view->GetCanvas())
			return;
		const XmlNodeRef node = NodeAt(m_document, m_selection);
		const char* id = node && node->isTag("Style") ? "stylePreview"
			: HasNodeVisibility(node) ? node->getAttr("id") : "";
		const auto state = m_view->interact || !*id ? UI::EPreviewControlState::Live
			: static_cast<UI::EPreviewControlState>(m_controlState->currentData().toInt());
		ui->SetControlStatePreview(m_view->GetCanvas(), id, state);
	}

	void ApplyPreviewVisibility()
	{
		if (ICryGameUI* ui = GetGameUI())
		{
			std::vector<UI::SNodePreviewVisibility> overrides;
			overrides.reserve(m_previewVisibility.size());
			for (auto it = m_previewVisibility.cbegin(); it != m_previewVisibility.cend(); ++it)
				overrides.push_back({ it.key().constData(), it.value() });
			ui->SetNodePreviewVisibility(m_view->GetCanvas(), overrides.data(), overrides.size());
		}
		RefreshPreviewVisibilityIcons();
	}

	void RefreshPreviewVisibilityIcons()
	{
		ICryGameUI* ui = GetGameUI();
		const CanvasId canvas = m_view->GetCanvas();
		if (!ui || !canvas || !m_document || !m_document->isTag("Canvas"))
			return;
		QHash<QByteArray, UI::SNodeVisibility> visibility;
		ui->VisitNodeVisibility(canvas, [](const char* id, const UI::SNodeVisibility& state, void* context)
		{
			static_cast<QHash<QByteArray, UI::SNodeVisibility>*>(context)->insert(QByteArray(id), state);
		}, &visibility);
		m_visibilityRevision = ui->GetNodeVisibilityRevision(canvas);

		const QSignalBlocker block(m_layers);
		std::function<void(QTreeWidgetItem*, const XmlNodeRef&)> update;
		update = [&](QTreeWidgetItem* item, const XmlNodeRef& node)
		{
			const QByteArray id(node->getAttr("id"));
			const auto found = visibility.constFind(id);
			if (HasNodeVisibility(node) && found != visibility.cend())
			{
				const bool visible = found->effective == UI::ENodeVisibility::Visible;
				item->setIcon(PreviewVisibilityColumn, visible ? m_eyeOpen : m_eyeClosed);
				QString tooltip = m_previewVisibility.contains(id) ? tr("Restore authored preview visibility")
					: visible ? tr("Hide in preview") : tr("Show in preview");
				switch (found->cause)
				{
				case UI::EVisibilityCause::Parent: tooltip = tr("Hidden by a parent in preview"); break;
				case UI::EVisibilityCause::Group: tooltip += tr("\nHidden by its group"); break;
				case UI::EVisibilityCause::Condition: tooltip += tr("\nHidden by its visibility condition"); break;
				case UI::EVisibilityCause::Node: tooltip += tr("\nHidden by its initial visibility"); break;
				case UI::EVisibilityCause::Popup: tooltip = tr("Shown as a popup during input testing"); break;
				default: break;
				}
				item->setToolTip(PreviewVisibilityColumn, tooltip);
				if (m_layers->currentItem() == item)
					m_selectedNode->setToolTip(tooltip);
			}
			for (int i = 0; i < item->childCount(); ++i)
				update(item->child(i), node->getChild(i));
		};
		if (auto* root = m_layers->topLevelItem(0))
			update(root, m_document);
	}

	void TogglePreviewVisibility(const XmlNodeRef& node)
	{
		if (!m_document || !m_document->isTag("Canvas") || !HasNodeVisibility(node))
			return;
		const QByteArray id(node->getAttr("id"));
		ICryGameUI* ui = GetGameUI();
		UI::SNodeVisibility state;
		const CanvasId canvas = m_view->GetCanvas();
		if (!ui || !ui->GetNodeVisibility(canvas, id.constData(), state)
		    || state.cause == UI::EVisibilityCause::Parent || state.cause == UI::EVisibilityCause::Popup)
			return;
		UI::ENodeVisibility next = UI::ENodeVisibility::Inherit;
		if (!m_previewVisibility.remove(id))
		{
			next = state.effective == UI::ENodeVisibility::Visible ? UI::ENodeVisibility::Collapsed : UI::ENodeVisibility::Visible;
			m_previewVisibility.insert(id, next);
		}
		ApplyPreviewVisibility();
		UpdateOverlay();
	}

	void SetSelectedPreviewVisibility(UI::ENodeVisibility visibility)
	{
		for (const TNodePath& path : SelectedPaths(m_layers->selectedItems()))
		{
			const XmlNodeRef node = NodeAt(m_document, path);
			if (HasNodeVisibility(node) && *node->getAttr("id"))
				m_previewVisibility.insert(QByteArray(node->getAttr("id")), visibility);
		}
		ApplyPreviewVisibility();
		UpdateOverlay();
	}

	void ToggleIsolation()
	{
		if (m_visibilityBeforeIsolation)
		{
			m_previewVisibility = std::move(*m_visibilityBeforeIsolation);
			m_visibilityBeforeIsolation.reset();
		}
		else
		{
			const auto paths = SelectedPaths(m_layers->selectedItems());
			if (paths.empty() || !m_document || !m_document->isTag("Canvas"))
				return;
			m_visibilityBeforeIsolation = m_previewVisibility;
			m_previewVisibility.clear();
			TNodePath path;
			std::function<void(const XmlNodeRef&)> isolate = [&](const XmlNodeRef& node)
			{
				if (HasNodeVisibility(node) && *node->getAttr("id"))
				{
					const bool sharedPath = std::any_of(paths.begin(), paths.end(),
						[&path](const TNodePath& selected) { return ContainsPath(path, selected); });
					const bool descendant = std::any_of(paths.begin(), paths.end(),
						[&path](const TNodePath& selected) { return ContainsPath(selected, path); });
					if (sharedPath || !descendant)
						m_previewVisibility.insert(QByteArray(node->getAttr("id")),
							sharedPath ? UI::ENodeVisibility::Visible : UI::ENodeVisibility::Collapsed);
				}
				for (int i = 0; i < node->getChildCount(); ++i)
				{
					path.push_back(i);
					isolate(node->getChild(i));
					path.pop_back();
				}
			};
			isolate(m_document);
		}
		ApplyPreviewVisibility();
		UpdateOverlay();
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

	void FilterProperties()
	{
		for (int row = 0; row < m_properties->rowCount(); ++row)
		{
			const auto* name = m_properties->item(row, 0);
			const bool matches = name->text().contains(m_propertyFilter, Qt::CaseInsensitive)
				|| name->data(Qt::UserRole).toString().contains(m_propertyFilter, Qt::CaseInsensitive);
			m_properties->setRowHidden(row, !matches);
		}
	}

	void RefreshProperties()
	{
		const QSignalBlocker block(m_properties);
		m_properties->setRowCount(0);
		const XmlNodeRef node = NodeAt(m_document, m_selection);
		m_selectedNode->clear();
		m_selectedNode->setToolTip(m_layers->currentItem() ? m_layers->currentItem()->toolTip(PreviewVisibilityColumn) : QString());
		const bool hasVisibility = HasNodeVisibility(node);
		m_hiddenAtStart->setVisible(hasVisibility);
		m_widgetOverrides->setVisible(node && node->isTag("Instance"));
		m_controlState->setVisible(node && (node->isTag("Style") || (hasVisibility && !node->isTag("Instance"))));
		if (!node)
			return;
		if (hasVisibility)
		{
			bool hidden = false;
			node->getAttr("hidden", hidden);
			m_hiddenAtStart->setChecked(hidden);
			m_hiddenAtStart->setEnabled(!IsLocked(m_selection));
		}
		const QString tag = QString::fromUtf8(node->getTag());
		const QString id = QString::fromUtf8(node->getAttr("id"));
		m_selectedNode->setText(id.isEmpty() ? tag : QString("%1  ·  %2").arg(id, tag));
		QHash<QByteArray, XmlNodeRef> assets;
		const auto primary = ResolveInspectorNode(node, m_selection, &assets);
		bool softMaskSupported = primary.SupportsSoftMask();
		QByteArrayList properties = InspectorProperties(node, m_selection, primary.root, primary.styled);
		std::vector<SInspectorNode> selection;
		for (const TNodePath& path : InspectorSelection())
		{
			const XmlNodeRef other = NodeAt(m_document, path);
			if (!other || other == node)
				continue;
			selection.push_back(ResolveInspectorNode(other, path, &assets));
			const auto& resolved = selection.back();
			if (std::strcmp(other->getTag(), node->getTag()) != 0 && !(UI::FindControl(*node) && UI::FindControl(*other)))
			{
				properties.clear();
				break;
			}
			const auto otherProperties = InspectorProperties(other, path, resolved.root, resolved.styled);
			properties.erase(std::remove_if(properties.begin(), properties.end(), [&otherProperties](const QByteArray& name)
				{ return !otherProperties.contains(name); }), properties.end());
			softMaskSupported &= resolved.SupportsSoftMask();
		}
		if (!selection.empty())
		{
			properties.removeAll("id");
			properties.removeAll("bind");
			m_selectedNode->setText(tr("%1 items selected").arg(m_layers->selectedItems().size()));
		}
		for (const QByteArray& attribute : properties)
		{
			const char* property = attribute.constData();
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
			if (attr == "gridCell")
				name->setToolTip(tr("Column and row, starting at zero. Clear it for automatic placement."));
			else if (attr == "gridSpan")
				name->setToolTip(tr("Number of columns and rows occupied by this control."));
			else
				name->setToolTip(attr);
			name->setFlags(name->flags() & ~Qt::ItemIsEditable);
			m_properties->setItem(row, 0, name);
			QString current = QString::fromUtf8(node->getAttr(property));
			bool mixed = false;
			for (const auto& other : selection)
			{
				if (std::strcmp(other.Value(property), primary.Value(property)) != 0)
				{
					current.clear();
					mixed = true;
					break;
				}
			}
			auto* value = new QTableWidgetItem(current);
			if (attr == "mask")
				value->setData(SoftMaskSupportedRole, softMaskSupported);
			value->setToolTip(node->haveAttr(property) ? tr("Asset value: %1").arg(current) : current);
			if (mixed)
				value->setData(Qt::UserRole + 1, tr("Multiple values"));
			else if (!node->haveAttr(property))
				for (const auto& source : primary.sources)
					if (source.first->haveAttr(property))
					{
						const QString inherited = QString::fromUtf8(source.first->getAttr(property));
						value->setData(Qt::UserRole + 1, inherited);
						value->setToolTip(tr("%1: %2").arg(source.second, inherited));
						break;
					}
			if (current.startsWith('#') && (current.size() == 7 || current.size() == 9))
			{
				QPixmap swatch(12, 12);
				swatch.fill(QColor(current.left(7)));
				value->setIcon(swatch);
			}
			m_properties->setItem(row, 1, value);
		}
		FilterProperties();
	}

	struct SInspectorNode
	{
		XmlNodeRef node, root, styled;
		std::vector<std::pair<XmlNodeRef, QString>> sources;

		const char* Value(const char* name) const
		{
			if (node->haveAttr(name))
				return node->getAttr(name);
			for (const auto& source : sources)
				if (source.first->haveAttr(name))
					return source.first->getAttr(name);
			return "";
		}

		bool SupportsSoftMask() const { return styled->isTag("Panel") || styled->isTag("Style"); }
	};

	SInspectorNode ResolveInspectorNode(const XmlNodeRef& node, const TNodePath& selection, QHash<QByteArray, XmlNodeRef>* assets = nullptr) const
	{
		SInspectorNode resolved{ node, m_document, node, {} };
		const auto load = [assets](const QByteArray& path) -> XmlNodeRef
		{
			if (path.isEmpty())
				return {};
			if (!assets)
				return gEnv->pSystem->LoadXmlFromFile(path.constData());
			auto it = assets->find(path);
			if (it == assets->end())
				it = assets->insert(path, gEnv->pSystem->LoadXmlFromFile(path.constData()));
			return it.value();
		};
		if (node->isTag("Override") && !selection.isEmpty())
		{
			const XmlNodeRef instance = NodeAt(m_document, selection.mid(0, selection.size() - 1));
			const QByteArray source(instance ? instance->getAttr("source") : "");
			const XmlNodeRef widget = load(source);
			const QByteArray target(node->getAttr("target"));
			TNodePath path;
			if (widget && !target.isEmpty() &&
			    FindPath(widget, [&target](const XmlNodeRef& candidate) { return target == candidate->getAttr("id"); }, path))
			{
				resolved.root = widget;
				resolved.styled = NodeAt(widget, path);
				resolved.sources.emplace_back(resolved.styled, QString::fromUtf8(source));
			}
		}
		const bool editingStyle = resolved.styled->isTag("Style");
		QByteArray styleName(resolved.styled->getAttr(editingStyle ? "extends" : "style"));
		if (!styleName.isEmpty())
		{
			const char* styleAsset = resolved.root == m_document && !m_previewTheme.isEmpty()
				? m_previewTheme.constData() : resolved.root->getAttr("styles");
			const XmlNodeRef styles = editingStyle ? resolved.root : load(styleAsset);
			for (int depth = 0; styles && !styleName.isEmpty() && depth < 64; ++depth)
			{
				TNodePath path;
				if (!FindPath(styles, [&styleName](const XmlNodeRef& item)
					{ return item->isTag("Style") && styleName == item->getAttr("id"); }, path))
					break;
				const XmlNodeRef style = NodeAt(styles, path);
				resolved.sources.emplace_back(style, tr("Style %1").arg(QString::fromUtf8(styleName)));
				styleName = style->getAttr("extends");
			}
		}
		return resolved;
	}

	std::vector<TNodePath> InspectorSelection() const
	{
		std::vector<TNodePath> paths;
		for (const QTreeWidgetItem* item : m_layers->selectedItems())
			paths.push_back(ItemPath(item));
		if (paths.empty())
			paths.push_back(m_selection);
		return paths;
	}

	QByteArrayList InspectorProperties(const XmlNodeRef& node, const TNodePath& path,
	                                  const XmlNodeRef& assetRoot, const XmlNodeRef& styledNode) const
	{
		const int section = m_propertyPages->currentIndex();
		const bool hasVisibility = HasNodeVisibility(node);
		const bool editingStyle = styledNode->isTag("Style");
		const bool softMaskSupported = editingStyle || styledNode->isTag("Panel");
		QByteArrayList properties;
		const auto add = [&properties](std::initializer_list<const char*> names)
		{
			for (const char* name : names)
				properties.push_back(name);
		};
		if (node->isTag("Canvas"))
		{
			if (section == 0) add({ "size", "scale", "safeArea", "layout", "padding", "gap", "columns", "clip" });
			if (section == 1) add({ "backdrop", "styles", "font", "previewBackdrop", "scrimColor", "scrimWidth" });
			if (section == 2) add({ "tooltipTarget", "initialFocus", "transitionDuration", "transitionOffset", "transitionInAnimation", "transitionOutAnimation" });
		}
		else if (node->isTag("Styles"))
		{
			if (section == 1) add({ "font" });
		}
		else if (node->isTag("Choice"))
		{
			if (section == 0) add({ "id" });
			if (section == 1) add({ "text" });
		}
		else if (node->isTag("Column"))
		{
			if (section == 0) add({ "field", "weight", "cellTemplate" });
			if (section == 1) add({ "text" });
		}
		else if (node->isTag("Span"))
		{
			if (section == 0) add({ "size" });
			if (section == 1) add({ "text", "textColor", "fontSize", "source" });
		}
		else if (node->isTag("Parameter"))
		{
			if (section == 0)
			{
				if (path.size() == 1) add({ "id", "target", "property" });
				else add({ "id", "value" });
			}
		}
		else if (node->isTag("Fill"))
		{
			if (section == 0) add({ "slot", "source" });
		}
		else if (node->isTag("Track"))
		{
			if (section == 0) add({ "animation", "input", "property", "easing" });
		}
		else if (node->isTag("Key"))
		{
			if (section == 0) add({ "time", "value", "curve" });
		}
		else if (node->isTag("Cue"))
		{
			if (section == 0) add({ "animation", "time", "action" });
		}
		else if (node->isTag("Translation"))
		{
			if (section == 0) add({ "locale", "text", "tooltip" });
		}
		else if (node->isTag("Instance"))
		{
			if (section == 0) add({ "id", "position", "size", "anchorMin", "anchorMax", "pivot", "minSize", "maxSize", "margin", "aspectRatio", "flex" });
			if (section == 2) add({ "source", "group", "visibility", "hitTest" });
		}
		else
		{
			if (section == 0)
			{
				if (node->isTag("Override")) add({ "target" });
				else if (node->isTag("Style")) add({ "id", "extends", "margin", "padding", "gap" });
				else add({ "id", "position", "size", "anchorMin", "anchorMax", "pivot", "minSize", "maxSize", "margin", "aspectRatio", "flex" });
				if (IsContainer(node))
					add({ "layout", "padding", "gap", "columns", "clip", "referenceSize" });
				if (const auto* control = UI::FindControl(*node); control &&
				    (control->type == UI::EElementType::Label || control->type == UI::EElementType::Button
				     || control->type == UI::EElementType::ToggleButton))
					add({ "fitContent" });
				if (node->isTag("TileView"))
					add({ "columns" });
			}
			if (section == 1)
			{
				if (node->isTag("Panel"))
					add({ "style" });
				else if (!node->isTag("Style"))
					add({ "text", "checkedText", "style" });
				if (node->isTag("Image"))
					add({ "source", "slice" });
				if (node->isTag("Panel") || node->isTag("Image"))
					add({ "rotation" });
				add({ "color", "textColor", "hoverColor", "pressedColor", "checkedColor", "focusedColor", "disabledColor",
				      "hoverTextColor", "pressedTextColor", "focusedTextColor", "checkedTextColor", "focusStroke",
				      "fontSize", "textAlign", "letterSpacing", "blend", "backgroundSlant", "stateDuration", "rowHeight", "fadeIn" });
				if (node->isTag("Label") || node->isTag("Style"))
					add({ "textAlignTop" });
				if (node->isTag("TextField") || node->isTag("MultiLineTextField") || node->isTag("SpinBox") || node->isTag("Style"))
					add({ "borderColor" });
				if (node->isTag("Image"))
					add({ "fadeOut" });
				if (node->isTag("Dropdown") || node->isTag("List") || node->isTag("ToggleButton"))
					add({ "choiceStepper" });
				int version = 1;
				assetRoot->getAttr("version", version);
				if (editingStyle || (version == 2 && UI::FindControl(*styledNode)))
				{
					add({ "mask", "maskRadius" });
					if (softMaskSupported)
						add({ "maskFeather" });
				}
			}
			if (section == 2)
			{
				if (hasVisibility) add({ "visibility", "hitTest" });
				if (hasVisibility) add({ "tabIndex", "focusUp", "focusDown", "focusLeft", "focusRight" });
				add({ "group", "disabled", "visibilitySource", "visibilityValue", "bind", "bindType",
				      "bindingMode", "bindingScale", "bindingOffset",
				      "action", "tooltip", "contextMenu", "checked", "value", "animateOnShow", "playback" });
				if (IsListTag(node)) add({ "rowHeightField", "multiSelect", "selectFirst", "dropAction" });
				if (IsListTag(node) && !node->isTag("Table")) add({ "rowTemplate" });
				if (node->isTag("Label")) add({ "stateSource" });
				if (node->isTag("Slider")) add({ "valueScale", "valueOffset" });
				if (HasNodeVisibility(node) && !node->isTag("Instance"))
					add({ "hoverAnimation", "pressedAnimation", "focusedAnimation", "disabledAnimation" });
				if (node->isTag("Scrollbar")) add({ "target" });
				if (node->isTag("RangeSlider")) add({ "upperValue" });
				if (node->isTag("Slider") || node->isTag("RangeSlider") || node->isTag("Scrollbar")) add({ "step" });
				if (node->isTag("SpinBox")) add({ "numberMin", "numberMax", "step" });
				if (node->isTag("RadioButton")) add({ "radioGroup" });
			}
		}
		if (section == 0 && hasVisibility && !path.isEmpty())
		{
			const XmlNodeRef parent = NodeAt(m_document, path.mid(0, path.size() - 1));
			if (parent && std::strcmp(parent->getAttr("layout"), "grid") == 0)
				add({ "gridCell", "gridSpan", "slotAlignX", "slotAlignY" });
		}
		if (section == 2 && node->isTag("Canvas"))
		{
			if (GetAssetBeingEdited() && std::strcmp(GetAssetBeingEdited()->GetType()->GetTypeName(), WidgetType) == 0)
				add({ "widgetType" });
			else
				add({ "contract" });
		}
		if (section == 2 && node->isTag("Slot"))
			add({ "slotAccepts" });
		if (section == 1 && node->isTag("BackgroundBlur"))
			add({ "blurRadius" });
		if (section == 2 && node->isTag("Retainer"))
			add({ "refreshFrames" });
		return properties;
	}

	bool IsLocked(TNodePath path) const
	{
		while (!path.isEmpty())
		{
			const XmlNodeRef node = NodeAt(m_document, path);
			if (node && m_lockedNodes.contains(QByteArray(node->getAttr("id"))))
				return true;
			path.pop_back();
		}
		return false;
	}

	void RestoreSelection(const std::vector<TNodePath>& paths)
	{
		if (paths.size() < 2)
			return;
		{
			const QSignalBlocker block(m_layers);
			for (const TNodePath& path : paths)
			{
				QTreeWidgetItem* item = m_layers->topLevelItem(0);
				for (int index : path)
					item = item ? item->child(index) : nullptr;
				if (item)
					item->setSelected(true);
			}
		}
		RefreshProperties();
	}

	void EditComponents(const SVectorProperty& property)
	{
		const XmlNodeRef node = NodeAt(m_document, m_selection);
		if (!node || (IsLocked(m_selection) && m_layers->selectedItems().size() <= 1))
			return;
		const QByteArray name(property.name);
		const auto initial = ReadComponents(property, node->getAttr(property.name));
		CEditorDialog dialog("GameUIPropertyComponents", this, false);
		dialog.setWindowTitle(tr("Edit %1").arg(QString::fromLatin1(property.name)));
		auto* content = new QVBoxLayout(&dialog);
		auto* fields = new QFormLayout();
		content->addLayout(fields);
		std::array<QNumericBox*, 4> entries{};
		double maximumX = property.maximum;
		if (name == "gridCell")
			maximumX = UI::MaxGridColumns - 1;
		QStringList labels = { tr("X"), tr("Y") };
		if (property.components == 4)
			labels = QStringList{ tr("Left"), tr("Top"), tr("Right"), tr("Bottom") };
		else if (name == "gridCell" || name == "gridSpan")
			labels = QStringList{ tr("Column"), tr("Row") };
		for (int i = 0; i < property.components; ++i)
		{
			auto* entry = new QNumericBox(&dialog);
			entry->setMinimum(property.minimum);
			entry->setMaximum(i == 0 ? maximumX : property.maximum);
			entry->setPrecision(property.integral ? 0 : 4);
			entry->setSingleStep(property.maximum == 1 ? 0.01 : 1.0);
			entry->setValue(initial[i]);
			fields->addRow(labels[i], entry);
			entries[i] = entry;
		}
		auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
		connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
		connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
		content->addWidget(buttons);
		if (dialog.exec() != QDialog::Accepted)
			return;
		std::array<double, 4> values = initial;
		uint8 mask = 0;
		for (int i = 0; i < property.components; ++i)
		{
			values[i] = entries[i]->value();
			if (values[i] != initial[i])
				mask |= 1u << i;
		}
		if (!mask && name == "gridCell" && !node->haveAttr(property.name))
			mask = 3;
		if (mask == 0)
			return;
		const auto compose = [&property, &values, mask](const XmlNodeRef& target)
		{
			const auto components = ReadComponents(property, target->getAttr(property.name));
			QByteArrayList fields;
			for (int i = 0; i < property.components; ++i)
				fields.push_back(QByteArray::number((mask & (1u << i)) ? values[i] : components[i], 'g', 9));
			return fields.join(',');
		};
		EditProperty(name, compose(node), false, compose);
	}

	void EditProperty(const QByteArray& name, const QByteArray& value, bool reset,
	                  const std::function<QByteArray(const XmlNodeRef&)>& composeValue = {})
	{
		const XmlNodeRef current = NodeAt(m_document, m_selection);
		if (!current)
			return;
		if (name == "id" && !m_selection.isEmpty() && !reset)
		{
			RenameNode(value);
			return;
		}
		const XmlNodeRef edited = m_document->clone();
		const int playhead = m_timeline->value();
		const bool recording = m_autoKey && !reset && !value.isEmpty() && CanRecordKeys(current)
			&& (name == "color" || name == "position" || name == "rotation");
		std::vector<TNodePath> paths = InspectorSelection();
		if (paths.size() <= 1 || name == "id" || name == "bind")
			paths = { m_selection };
		if (std::all_of(paths.begin(), paths.end(), [this](const TNodePath& path) { return IsLocked(path); }))
			return;
		for (const TNodePath& path : paths)
		{
			const XmlNodeRef node = NodeAt(edited, path);
			if (!node || IsLocked(path))
				continue;
			const QByteArray editedValue = composeValue ? composeValue(node) : value;
			if (recording)
			{
				if (!RecordPropertyKey(node, path, name, editedValue, playhead / 1000.0f))
				{
					RefreshProperties();
					m_status->setText(tr("The property value cannot be recorded at this key."));
					return;
				}
				continue;
			}
			if (reset || (value.isEmpty() && (name != "text" || !node->isTag("Override"))))
				node->delAttr(name.constData());
			else
				node->setAttr(name.constData(), editedValue.constData());
			if (name == "mask" && value == "rounded" && !node->haveAttr("maskRadius"))
				node->setAttr("maskRadius", 18.0f);
			if (name == "mask" && value == "soft" && !node->haveAttr("maskFeather"))
				node->setAttr("maskFeather", Vec4(24.0f));
		}
		// Check numeric edits in context before recording undo. Some bounds depend on other nodes or attributes.
		if (m_valid && (recording || paths.size() > 1 || UI::FindNumericProperty(name.constData()) || VectorProperty(name) || name == "slice"
		    || name == "curve" || name == "maskFeather" || name == "transitionOffset" || name == "step" || name == "value")
		    && !ValidateEdit(edited))
			return;
		Commit(edited, m_selection, recording ? "Record Game UI animation key" : "Edit Game UI properties");
		RestoreSelection(paths);
		if (recording)
			RestorePlayhead(playhead);
	}

	bool CanRecordKeys(const XmlNodeRef& node) const
	{
		int version = 0;
		return node && UI::FindControl(*node) && m_document->isTag("Canvas") && m_document->getAttr("version", version) && version == 2;
	}

	bool CanKeySelection() const
	{
		bool editable = false;
		for (const TNodePath& path : InspectorSelection())
		{
			if (IsLocked(path))
				continue;
			if (!CanRecordKeys(NodeAt(m_document, path)))
				return false;
			editable = true;
		}
		return editable;
	}

	bool ValidateEdit(const XmlNodeRef& edited)
	{
		CAsset* asset = GetAssetBeingEdited();
		ICryGameUI* ui = GetGameUI();
		UI::SAssetDiagnostic diagnostic;
		if (!asset || !ui)
			return false;
		if (ui->ValidateAsset(edited, asset->GetFile(0), diagnostic))
			return true;
		RefreshProperties();
		m_status->setText(QString::fromUtf8(diagnostic.message.c_str()));
		return false;
	}

	void SeekTimeline(int value)
	{
		m_tracks->SetPlayhead(value);
		if (!m_timelineInput.isEmpty())
		{
			if (ICryGameUI* ui = GetGameUI())
				if (ui->SetBinding(m_view->GetCanvas(), m_timelineInput.constData(), UI::SBindingValue::Number(value / 1000.0f)))
					m_previewInputs[m_timelineInput] = value;
		}
		else if (!m_selectedTimeline)
			m_view->SetPlayback(UI::ECanvasPlaybackState::Paused, value / 1000.0f);
		else if (ICryGameUI* ui = GetGameUI(); ui && !m_timelineNode.isEmpty())
			ui->SeekAnimation(m_view->GetCanvas(), m_timelineNode.constData(), value / 1000.0f);
	}

	void RestorePlayhead(int value)
	{
		const QSignalBlocker block(m_timeline);
		m_timeline->setValue(value);
		SeekTimeline(m_timeline->value());
	}

	QByteArray InitialKeyValue(const XmlNodeRef& node, const TNodePath& path, const QByteArray& property) const
	{
		if (property == "offset") return "0,0";
		if (property == "rotation") return "0";
		if (property == "scaleXY") return "1,1";
		if (property == "color")
		{
			const auto resolved = ResolveInspectorNode(node, path);
			const char* color = resolved.Value("color");
			return *color ? color : "#FFFFFF";
		}
		return "1";
	}

	bool RecordPropertyKey(const XmlNodeRef& node, const TNodePath& path, const QByteArray& name, const QByteArray& value, float time)
	{
		const QByteArray property = name == "position" ? QByteArray("offset") : name;
		QByteArray to = value;
		if (name == "position")
		{
			Vec2 base(ZERO), next(ZERO);
			node->getAttr("position", base);
			const XmlNodeRef input = gEnv->pSystem->CreateXmlNode("Value");
			input->setAttr("position", value.constData());
			if (!input->getAttr("position", next) || !next.IsValid())
				return false;
			input->setAttr("position", next - base);
			to = input->getAttr("position");
		}
		else if (name == "rotation")
		{
			bool ok = false;
			const float rotation = value.toFloat(&ok);
			if (!ok || !std::isfinite(rotation))
				return false;
			to = QByteArray::number(rotation - QByteArray(ResolveInspectorNode(node, path).Value("rotation")).toFloat());
		}
		WriteAnimationKey(node, path, property, to, time);
		return true;
	}

	XmlNodeRef FindTrack(const XmlNodeRef& node, const QByteArray& property) const
	{
		for (int i = 0; i < node->getChildCount(); ++i)
		{
			const XmlNodeRef child = node->getChild(i);
			if (child->isTag("Track") && property == child->getAttr("property")
			    && m_timelineClip == child->getAttr("animation") && m_timelineInput == child->getAttr("input"))
				return child;
		}
		return {};
	}

	static XmlNodeRef FindAnimationKey(const XmlNodeRef& track, float time, int* insertAt = nullptr)
	{
		int i = 0;
		for (; track && i < track->getChildCount(); ++i)
		{
			const XmlNodeRef key = track->getChild(i);
			float at = 0.0f;
			key->getAttr("time", at);
			if (std::abs(at - time) < 0.0005f)
				return key;
			if (at > time)
				break;
		}
		if (insertAt)
			*insertAt = i;
		return {};
	}

	void WriteAnimationKey(const XmlNodeRef& node, const TNodePath& path, const QByteArray& property, const QByteArray& to, float time)
	{
		XmlNodeRef track = FindTrack(node, property);
		if (!track)
		{
			track = node->newChild("Track");
			track->setAttr("property", property.constData());
			if (!m_timelineClip.isEmpty())
				track->setAttr("animation", m_timelineClip.constData());
			if (!m_timelineInput.isEmpty())
				track->setAttr("input", m_timelineInput.constData());
			const XmlNodeRef key = track->newChild("Key");
			key->setAttr("time", 0.0f);
			key->setAttr("value", time == 0.0f ? to.constData() : InitialKeyValue(node, path, property).constData());
			if (time == 0.0f)
			{
				// The canvas format requires two keys. Hold the initial pose until it is edited.
				const XmlNodeRef end = track->newChild("Key");
				end->setAttr("time", m_timelineInput.isEmpty()
					? clamp_tpl(m_timeline->maximum() / 1000.0f, 0.25f, UI::NumericProperty::AnimationTime.maximum) : 1.0f);
				end->setAttr("value", to.constData());
				return;
			}
		}
		int insertAt = 0;
		XmlNodeRef key = FindAnimationKey(track, time, &insertAt);
		if (!key)
		{
			key = gEnv->pSystem->CreateXmlNode("Key");
			key->setAttr("time", time);
			track->insertChild(insertAt, key);
		}
		key->setAttr("value", to.constData());
	}

	static QByteArray FormatKeyValue(UI::ETrackProperty property, const Vec4& value)
	{
		if (property == UI::ETrackProperty::Color)
		{
			const uint8 rgba[] = { uint8(qRound(value.x)), uint8(qRound(value.y)), uint8(qRound(value.z)), uint8(qRound(value.w)) };
			return "#" + QByteArray(reinterpret_cast<const char*>(rgba), sizeof(rgba)).toHex().toUpper();
		}
		const QByteArray x = QByteArray::number(value.x, 'g', 8);
		if (property == UI::ETrackProperty::Offset || property == UI::ETrackProperty::ScaleXY)
			return x + ',' + QByteArray::number(value.y, 'g', 8);
		return x;
	}

	void SetAnimationKey()
	{
		const XmlNodeRef current = NodeAt(m_document, m_selection);
		if (!current || !CanKeySelection())
			return;
		const auto paths = InspectorSelection();

		const int playhead = m_timeline->value();
		const float time = playhead / 1000.0f;
		CEditorDialog dialog("GameUIAnimationKey", this, false);
		dialog.setWindowTitle(tr("Set animation key"));
		auto* form = new QFormLayout(&dialog);
		auto* channel = new CCanvasComboBox(&dialog);
		const auto addChannel = [channel](const QString& label, const char* name, UI::ETrackProperty type)
		{
			channel->addItem(label, name);
			channel->setItemData(channel->count() - 1, static_cast<int>(type), Qt::UserRole + 1);
		};
		addChannel(tr("Opacity"), "opacity", UI::ETrackProperty::Opacity);
		addChannel(tr("Offset (X, Y)"), "offset", UI::ETrackProperty::Offset);
		addChannel(tr("Scale"), "scale", UI::ETrackProperty::Scale);
		addChannel(tr("Scale (X, Y)"), "scaleXY", UI::ETrackProperty::ScaleXY);
		addChannel(tr("Rotation (degrees from base)"), "rotation", UI::ETrackProperty::Rotation);
		addChannel(tr("Color"), "color", UI::ETrackProperty::Color);
		form->addRow(tr("Channel"), channel);
		auto* value = new QLineEdit(&dialog);
		form->addRow(m_timelineInput.isEmpty() ? tr("Value at %1 s").arg(time) : tr("Value at %1%").arg(time * 100.0f), value);
		auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
		form->addRow(buttons);
		connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
		connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
		const auto showValue = [&]
		{
			const QByteArray name = channel->currentData().toByteArray();
			const QByteArray initial = InitialKeyValue(current, m_selection, name);
			value->clear();
			value->setPlaceholderText(tr("e.g. %1").arg(QString::fromUtf8(initial)));
			if (paths.size() == 1)
			{
				if (const XmlNodeRef key = FindAnimationKey(FindTrack(current, name), time))
				{
					value->setText(QString::fromUtf8(key->getAttr("value")));
					return;
				}
				const auto type = static_cast<UI::ETrackProperty>(channel->currentData(Qt::UserRole + 1).toInt());
				Vec4 sample(ZERO);
				ICryGameUI* ui = GetGameUI();
				const bool sampled = ui && ui->SampleAnimationTrack(m_view->GetCanvas(), current->getAttr("id"),
					m_timelineClip.constData(), m_timelineInput.constData(), type, time, sample);
				value->setText(QString::fromUtf8(sampled ? FormatKeyValue(type, sample) : initial));
			}
		};
		connect(channel, qOverload<int>(&QComboBox::currentIndexChanged), &dialog, showValue);
		showValue();
		if (dialog.exec() != QDialog::Accepted || value->text().trimmed().isEmpty())
			return;
		const XmlNodeRef edited = m_document->clone();
		for (const auto& path : paths)
			if (!IsLocked(path))
				WriteAnimationKey(NodeAt(edited, path), path, channel->currentData().toByteArray(), value->text().trimmed().toUtf8(), time);
		if (!ValidateEdit(edited))
			return;
		Commit(edited, m_selection, "Set Game UI animation key");
		RestoreSelection(paths);
		RestorePlayhead(playhead);
	}

	void RenameNode(const QByteArray& id)
	{
		const XmlNodeRef current = NodeAt(m_document, m_selection);
		const QByteArray old = current ? QByteArray(current->getAttr("id")) : QByteArray();
		if (!current || id.isEmpty() || id.size() > 64 || id == old || IsLocked(m_selection))
			return;
		TNodePath duplicate;
		if (FindPath(m_document, [&id](const XmlNodeRef& node) { return id == node->getAttr("id"); }, duplicate))
		{
			m_status->setText(tr("A node already uses this ID."));
			RefreshProperties();
			return;
		}
		const XmlNodeRef edited = m_document->clone();
		NodeAt(edited, m_selection)->setAttr("id", id.constData());
		if (!old.isEmpty())
		{
			std::function<void(const XmlNodeRef&)> update = [&](const XmlNodeRef& node)
			{
				for (const char* attribute : { "initialFocus", "tooltipTarget", "stateSource", "visibilitySource", "contextMenu", "target",
				                               "focusUp", "focusDown", "focusLeft", "focusRight" })
					if ((!node->isTag("Override")) && old == node->getAttr(attribute))
						node->setAttr(attribute, id.constData());
				for (int i = 0; i < node->getChildCount(); ++i)
					update(node->getChild(i));
			};
			update(edited);
			if (m_previewVisibility.contains(old))
				m_previewVisibility.insert(id, m_previewVisibility.take(old));
			if (m_visibilityBeforeIsolation && m_visibilityBeforeIsolation->contains(old))
				m_visibilityBeforeIsolation->insert(id, m_visibilityBeforeIsolation->take(old));
			if (m_lockedNodes.remove(old))
				m_lockedNodes.insert(id);
			if (m_collapsedHierarchy.remove(old))
				m_collapsedHierarchy.insert(id);
		}
		Commit(edited, m_selection, "Rename Game UI node");
	}

	void HierarchyMenu(const QPoint& point)
	{
		auto* item = m_layers->itemAt(point);
		if (!item || !m_document)
			return;
		if (!item->isSelected())
			m_layers->setCurrentItem(item);
		const TNodePath path = ItemPath(item);
		const XmlNodeRef node = NodeAt(m_document, path);
		if (node && node->isTag("Column") && node->haveAttr("cellTemplate"))
		{
			QMenu menu(this);
			const QByteArray source(node->getAttr("cellTemplate"));
			menu.addAction(tr("Edit cell template"), this, [source]
			{
				if (CAsset* asset = CAssetManager::GetInstance()->FindAssetForFile(source.constData()))
					asset->Edit();
			});
			menu.exec(m_layers->viewport()->mapToGlobal(point));
			return;
		}
		const QByteArray id = node ? QByteArray(node->getAttr("id")) : QByteArray();
		if (id.isEmpty())
			return;
		const bool locked = m_lockedNodes.contains(id);
		QMenu menu(this);
		menu.addAction(locked ? tr("Unlock node") : tr("Lock node"), this, [this, id] { ToggleNodeLock(id); });
		if (m_document->isTag("Canvas") && HasNodeVisibility(node))
		{
			menu.addAction(m_previewVisibility.contains(id) ? tr("Restore preview visibility") : tr("Toggle preview visibility"), this,
				[this, path] { TogglePreviewVisibility(NodeAt(m_document, path)); });
			menu.addAction(tr("Hide selected in preview"), this, [this] { SetSelectedPreviewVisibility(UI::ENodeVisibility::Collapsed); });
			menu.addAction(tr("Show selected in preview"), this, [this] { SetSelectedPreviewVisibility(UI::ENodeVisibility::Visible); });
			menu.addAction(m_visibilityBeforeIsolation ? tr("Exit isolation") : tr("Isolate selection"), this, [this] { ToggleIsolation(); });
			menu.addAction(tr("Reset preview visibility"), this, [this]
			{
				m_previewVisibility.clear();
				m_visibilityBeforeIsolation.reset();
				ApplyPreviewVisibility();
				UpdateOverlay();
			});
		}
		if (!IsLocked(path))
		{
			menu.addAction(tr("Rename…"), this, [this, path, id]
			{
				bool accepted = false;
				const QString name = QInputDialog::getText(this, tr("Rename control"), tr("ID"), QLineEdit::Normal,
					QString::fromUtf8(id), &accepted);
				if (accepted)
				{
					m_selection = path;
					RenameNode(name.trimmed().toUtf8());
				}
			});
			if (node->isTag("Instance"))
			{
				menu.addAction(tr("Set widget parameter…"), this, [this, path] { EditInstanceEntry(path, false); });
				menu.addAction(tr("Fill widget slot…"), this, [this, path] { EditInstanceEntry(path, true); });
			}
			if (HasNodeVisibility(node) && !node->isTag("Instance"))
				menu.addAction(tr("Save selection as widget…"), this, [this, path] { SaveSelectionAsWidget(path); });
			if (HasNodeVisibility(node) && m_document->isTag("Canvas"))
			{
				int version = 1;
				m_document->getAttr("version", version);
				if (version >= 2)
					menu.addAction(tr("Wrap in Container"), this, [this] { WrapSelection(); });
				if (UI::FindControl(*node))
				{
					QMenu* replace = menu.addMenu(tr("Replace Control"));
					for (const auto& type : UI::Controls)
						if (type.minimumVersion <= version && !node->isTag(type.tag))
							replace->addAction(QString::fromLatin1(type.tag), this, [this, tag = type.tag] { ReplaceSelection(tag); });
				}
				AddReparentChoices(menu, path);
			}
		}
		if (node->isTag("Instance"))
		{
			const QByteArray source(node->getAttr("source"));
			menu.addAction(tr("Widget overrides…"), this, [this, path] { ShowWidgetOverrides(path); });
			menu.addAction(tr("Open source widget"), this, [source]
			{
				if (CAsset* asset = CAssetManager::GetInstance()->FindAssetForFile(source.constData()))
					asset->Edit();
			});
			menu.addAction(tr("Expand source structure"), this, [this, source, item] { InspectWidgetStructure(source, *item); });
		}
		if (node->haveAttr("rowTemplate"))
		{
			const QByteArray source(node->getAttr("rowTemplate"));
			menu.addAction(tr("Edit row template"), this, [source]
			{
				if (CAsset* asset = CAssetManager::GetInstance()->FindAssetForFile(source.constData()))
					asset->Edit();
			});
		}
		menu.exec(m_layers->viewport()->mapToGlobal(point));
	}

	void WrapSelection()
	{
		const auto paths = SelectedPaths(m_layers->selectedItems());
		if (paths.empty() || paths.front().isEmpty())
			return;
		const auto parentPath = paths.front().mid(0, paths.front().size() - 1);
		const XmlNodeRef edited = m_document->clone();
		const XmlNodeRef parent = NodeAt(edited, parentPath);
		const int first = paths.front().back();
		const int last = paths.back().back();
		for (const auto& path : paths)
		{
			if (path.mid(0, path.size() - 1) != parentPath || IsLocked(path) || !HasNodeVisibility(NodeAt(edited, path)))
			{
				m_status->setText(tr("Select unlocked siblings to wrap in one container."));
				return;
			}
		}
		std::vector<XmlNodeRef> children;
		for (int i = first; i <= last; ++i)
		{
			const auto child = parent->getChild(i);
			if (!HasNodeVisibility(child))
				continue;
			if (children.size() == paths.size() || paths[children.size()].back() != i)
			{
				m_status->setText(tr("Select consecutive siblings to preserve their layout and drawing order."));
				return;
			}
			children.push_back(child);
		}
		const XmlNodeRef container = gEnv->pSystem->CreateXmlNode("Panel");
		container->setAttr("id", UniqueId(edited, "container").constData());
		container->setAttr("layout", "contents");
		container->setAttr("color", "#00000000");
		for (const auto& child : children)
		{
			parent->removeChild(child);
			container->addChild(child);
		}
		parent->insertChild(first, container);
		if (ValidateEdit(edited))
			Commit(edited, parentPath + TNodePath{ first }, "Wrap Game UI selection");
	}

	void ReplaceSelection(const char* tag)
	{
		const auto paths = SelectedPaths(m_layers->selectedItems());
		if (paths.empty())
			return;
		const XmlNodeRef edited = m_document->clone();
		for (const auto& path : paths)
		{
			const XmlNodeRef node = NodeAt(edited, path);
			if (!node || !UI::FindControl(*node) || IsLocked(path))
				return;
			node->setTag(tag);
			const auto type = UI::FindControl(*node)->type;
			if (node->haveAttr("action") && (type == UI::EElementType::Panel || type == UI::EElementType::Label
			    || type == UI::EElementType::Image || type == UI::EElementType::ProgressBar))
			{
				m_status->setText(tr("The new control cannot handle the existing action."));
				return;
			}
			if (node->isTag("RadioButton") && !node->haveAttr("radioGroup"))
				node->setAttr("radioGroup", "options");
			if (IsSelectorTag(node) && !node->findChild("Choice"))
			{
				const XmlNodeRef choice = node->newChild("Choice");
				choice->setAttr("id", "first");
				choice->setAttr("text", "First");
			}
			if (node->isTag("Table") && !node->findChild("Column"))
			{
				const XmlNodeRef column = node->newChild("Column");
				column->setAttr("field", "row.text");
				column->setAttr("text", "Item");
			}
		}
		if (ValidateEdit(edited))
		{
			Commit(edited, paths.front(), "Replace Game UI control");
			RestoreSelection(paths);
		}
	}

	void AddReparentChoices(QMenu& menu, const TNodePath& selected)
	{
		auto* move = menu.addMenu(tr("Move to container"));
		auto* follow = move->addMenu(tr("Use destination layout"));
		auto* keep = move->addMenu(tr("Keep preview position"));
		std::function<void(const XmlNodeRef&, TNodePath)> visit = [&](const XmlNodeRef& node, TNodePath path)
		{
			if (ContainsPath(selected, path) || IsLocked(path))
				return;
			if (path.isEmpty() || IsContainer(node))
			{
				const QString label = path.isEmpty() ? tr("Canvas") : QString::fromUtf8(node->getAttr("id"));
				const auto reparent = [this, path](bool keepPosition)
				{
					QTreeWidgetItem* target = m_layers->topLevelItem(0);
					for (int i : path)
						target = target ? target->child(i) : nullptr;
					if (target)
						MoveSelection(m_layers->selectedItems(), target, 0, keepPosition);
				};
				follow->addAction(label, this, [reparent] { reparent(false); });
				const QByteArray layout(node->getAttr("layout"));
				if (layout.isEmpty() || layout == "absolute")
					keep->addAction(label, this, [reparent] { reparent(true); });
			}
			for (int i = 0; i < node->getChildCount(); ++i)
			{
				path.push_back(i);
				visit(node->getChild(i), path);
				path.pop_back();
			}
		};
		visit(m_document, {});
		keep->setEnabled(!keep->isEmpty());
		follow->setEnabled(!follow->isEmpty());
	}

	void SaveSelectionAsWidget(const TNodePath& path)
	{
		const XmlNodeRef source = NodeAt(m_document, path);
		ICryGameUI* ui = GetGameUI();
		CAssetType* type = CAssetManager::GetInstance()->FindAssetType(WidgetType);
		if (!source || !HasNodeVisibility(source) || IsLocked(path) || !ui || !type)
			return;
		int version = 1;
		m_document->getAttr("version", version);
		Vec2 size(ZERO);
		source->getAttr("size", size);
		if (size.x <= 0.0f || size.y <= 0.0f)
		{
			m_status->setText(tr("Give the selection an explicit width and height before saving it as a widget."));
			return;
		}
		SGameUIWidgetCreateParams params;
		params.document = gEnv->pSystem->CreateXmlNode("Canvas");
		params.document->setAttr("version", version);
		params.document->setAttr("size", size);
		params.document->setAttr("backdrop", "#00000000");
		for (const char* attr : { "styles", "font" })
			if (const char* value = m_document->getAttr(attr); *value)
				params.document->setAttr(attr, value);
		const XmlNodeRef child = source->clone();
		for (const char* attr : { "anchorMin", "anchorMax", "pivot", "margin", "flex", "gridCell", "gridSpan", "slotAlignX", "slotAlignY" })
			child->delAttr(attr);
		child->setAttr("position", Vec2(ZERO));
		params.document->addChild(child);
		const string destination = CAssetBrowserDialog::SaveSingleAssetForType(WidgetType);
		if (destination.empty())
			return;
		const string metadata = type->MakeMetadataFilename(destination.c_str());
		UI::SAssetDiagnostic diagnostic;
		if (!ui->ValidateAsset(params.document, destination.c_str(), diagnostic))
			m_status->setText(QString::fromUtf8(diagnostic.message.c_str()));
		else if (!type->Create(metadata.c_str(), &params))
			m_status->setText(tr("Could not create the widget asset."));
		else
			m_status->setText(tr("Widget saved. Drag it from the Asset Browser to create an instance."));
	}

	void InspectWidgetStructure(const QByteArray& source, QTreeWidgetItem& instance)
	{
		for (int i = 0; i < instance.childCount(); ++i)
			if (instance.child(i)->data(0, Qt::UserRole + 5).toBool())
			{
				delete instance.takeChild(i);
				return;
			}
		const XmlNodeRef widget = gEnv->pSystem->LoadXmlFromFile(source.constData());
		if (!widget)
			return;
		auto* contents = new QTreeWidgetItem(&instance, { tr("Source widget") });
		contents->setFlags(Qt::ItemIsEnabled);
		contents->setData(0, Qt::UserRole + 5, true);
		contents->setToolTip(0, QString::fromUtf8(source));
		std::function<void(const XmlNodeRef&, QTreeWidgetItem*)> add = [&](const XmlNodeRef& node, QTreeWidgetItem* parent)
		{
			const QString id = QString::fromUtf8(node->getAttr("id"));
			const QString tag = QString::fromUtf8(node->getTag());
			auto* item = new QTreeWidgetItem(parent, { id.isEmpty() ? tag : id });
			item->setFlags(Qt::ItemIsEnabled);
			item->setToolTip(0, tag + QStringLiteral(" · ") + QString::fromUtf8(source));
			for (int i = 0; i < node->getChildCount(); ++i)
				add(node->getChild(i), item);
		};
		for (int i = 0; i < widget->getChildCount(); ++i)
			add(widget->getChild(i), contents);
		instance.setExpanded(true);
		contents->setExpanded(true);
	}

	void ExposeParameter(const QByteArray& property)
	{
		const QByteArrayList permitted{ "text", "checkedText", "tooltip", "accessibleName", "action", "value",
			"checked", "disabled", "color", "textColor", "fontSize" };
		const XmlNodeRef source = NodeAt(m_document, m_selection);
		if (!source || !*source->getAttr("id") || !permitted.contains(property) || IsLocked(m_selection))
			return;
		bool accepted = false;
		const QByteArray id = QInputDialog::getText(this, tr("Expose widget parameter"), tr("Parameter ID"),
			QLineEdit::Normal, QString::fromLatin1(property), &accepted).trimmed().toUtf8();
		if (!accepted || id.isEmpty() || id.size() > 64)
			return;
		const XmlNodeRef edited = m_document->clone();
		for (int i = 0; i < edited->getChildCount(); ++i)
			if (edited->getChild(i)->isTag("Parameter") && id == edited->getChild(i)->getAttr("id"))
			{
				m_status->setText(tr("A parameter already uses this ID."));
				return;
			}
		const XmlNodeRef parameter = edited->newChild("Parameter");
		parameter->setAttr("id", id.constData());
		parameter->setAttr("target", source->getAttr("id"));
		parameter->setAttr("property", property.constData());
		Commit(edited, { edited->getChildCount() - 1 }, "Expose widget parameter");
	}

	void ShowWidgetOverrides(const TNodePath& path)
	{
		const XmlNodeRef instance = NodeAt(m_document, path);
		if (!instance || !instance->isTag("Instance"))
			return;
		const QByteArray source(instance->getAttr("source"));
		const XmlNodeRef widget = gEnv->pSystem->LoadXmlFromFile(source.constData());
		CEditorDialog dialog("GameUIWidgetOverrides", this, false);
		dialog.setWindowTitle(tr("Widget overrides"));
		dialog.resize(610, 360);
		auto* layout = new QVBoxLayout(&dialog);
		layout->addWidget(new QLabel(QString::fromUtf8(source), &dialog));
		auto* table = new QTableWidget(0, 4, &dialog);
		table->setHorizontalHeaderLabels({ tr("Target"), tr("Property"), tr("Source value"), tr("Instance value") });
		table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
		table->setSelectionBehavior(QAbstractItemView::SelectRows);
		table->setEditTriggers(QAbstractItemView::NoEditTriggers);
		layout->addWidget(table);
		const auto add = [&](int entry, const QString& target, const QByteArray& property, const QString& inherited, const QString& value)
		{
			const int row = table->rowCount();
			table->insertRow(row);
			auto* item = new QTableWidgetItem(target);
			item->setData(Qt::UserRole, entry);
			item->setData(Qt::UserRole + 1, property);
			table->setItem(row, 0, item);
			table->setItem(row, 1, new QTableWidgetItem(QString::fromUtf8(property)));
			table->setItem(row, 2, new QTableWidgetItem(inherited));
			table->setItem(row, 3, new QTableWidgetItem(value));
		};
		for (int i = 0; i < instance->getChildCount(); ++i)
		{
			const XmlNodeRef entry = instance->getChild(i);
			if (entry->isTag("Parameter") || entry->isTag("Fill"))
			{
				const bool fill = entry->isTag("Fill");
				add(i, QString::fromUtf8(entry->getAttr(fill ? "slot" : "id")), {}, tr("From widget"),
					QString::fromUtf8(entry->getAttr(fill ? "source" : "value")));
				continue;
			}
			const QByteArray id(entry->getAttr("target"));
			TNodePath target;
			const XmlNodeRef original = widget && FindPath(widget, [&id](const XmlNodeRef& node) { return id == node->getAttr("id"); }, target)
				? NodeAt(widget, target) : XmlNodeRef();
			for (int j = 0; j < entry->getNumAttributes(); ++j)
			{
				const char* name = nullptr;
				const char* value = nullptr;
				if (entry->getAttributeByIndex(j, &name, &value) && std::strcmp(name, "target") != 0)
					add(i, QString::fromUtf8(id), name, original && original->haveAttr(name)
						? QString::fromUtf8(original->getAttr(name)) : tr("Inherited"), QString::fromUtf8(value));
			}
		}
		auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
		auto* clear = buttons->addButton(tr("Revert selected"), QDialogButtonBox::AcceptRole);
		clear->setEnabled(!IsLocked(path) && table->rowCount() > 0);
		clear->setDefault(false);
		connect(clear, &QPushButton::clicked, &dialog, &QDialog::accept);
		connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
		auto* open = buttons->addButton(tr("Open source"), QDialogButtonBox::ActionRole);
		connect(open, &QPushButton::clicked, &dialog, [&] { dialog.done(QDialog::Accepted + 1); });
		layout->addWidget(buttons);
		const int result = dialog.exec();
		if (result == QDialog::Accepted + 1)
		{
			if (CAsset* asset = CAssetManager::GetInstance()->FindAssetForFile(source.constData()))
				asset->Edit();
			return;
		}
		const auto rows = table->selectionModel()->selectedRows();
		if (result != QDialog::Accepted || rows.isEmpty())
			return;
		const XmlNodeRef edited = m_document->clone();
		const XmlNodeRef target = NodeAt(edited, path);
		for (const QModelIndex& row : rows)
		{
			const XmlNodeRef entry = target->getChild(row.data(Qt::UserRole).toInt());
			const QByteArray property = row.data(Qt::UserRole + 1).toByteArray();
			if (!property.isEmpty())
				entry->delAttr(property.constData());
		}
		QList<int> remove;
		for (const QModelIndex& row : rows)
			if (row.data(Qt::UserRole + 1).toByteArray().isEmpty())
				remove.push_back(row.data(Qt::UserRole).toInt());
		std::sort(remove.begin(), remove.end(), std::greater<int>());
		for (const int index : remove)
			target->removeChild(target->getChild(index));
		Commit(edited, path, "Revert Game UI widget overrides");
	}

	void EditInstanceEntry(const TNodePath& path, bool slot)
	{
		const XmlNodeRef instance = NodeAt(m_document, path);
		const XmlNodeRef component = instance ? gEnv->pSystem->LoadXmlFromFile(instance->getAttr("source")) : XmlNodeRef();
		if (!component || IsLocked(path))
			return;
		QStringList names;
		QHash<QByteArray, QByteArray> slotTypes;
		std::function<void(const XmlNodeRef&)> visit = [&](const XmlNodeRef& node)
		{
			if (node->isTag(slot ? "Slot" : "Parameter"))
			{
				names.push_back(QString::fromUtf8(node->getAttr("id")));
				if (slot)
					slotTypes.insert(node->getAttr("id"), node->getAttr("slotAccepts"));
			}
			for (int i = 0; i < node->getChildCount(); ++i)
				visit(node->getChild(i));
		};
		visit(component);
		if (names.isEmpty())
		{
			m_status->setText(slot ? tr("This widget has no content slots.") : tr("This widget has no exposed parameters."));
			return;
		}
		bool accepted = false;
		const QByteArray name = QInputDialog::getItem(this, slot ? tr("Fill widget slot") : tr("Set widget parameter"),
			tr("ID"), names, 0, false, &accepted).toUtf8();
		if (!accepted)
			return;
		const XmlNodeRef edited = m_document->clone();
		const XmlNodeRef target = NodeAt(edited, path);
		const char* tag = slot ? "Fill" : "Parameter";
		const char* key = slot ? "slot" : "id";
		int index = 0;
		for (; index < target->getChildCount(); ++index)
			if (target->getChild(index)->isTag(tag) && name == target->getChild(index)->getAttr(key))
				break;
		QByteArray value;
		if (slot)
		{
			const CAsset* asset = CAssetBrowserDialog::OpenSingleAssetForTypes({ WidgetType });
			if (!asset || !asset->GetFilesCount())
				return;
			value = asset->GetFile(0);
			const QByteArray expected = slotTypes.value(name);
			const XmlNodeRef widget = gEnv->pSystem->LoadXmlFromFile(value.constData());
			if (!expected.isEmpty() && (!widget || expected != widget->getAttr("widgetType")))
			{
				m_status->setText(tr("This slot requires a widget of type %1.").arg(QString::fromUtf8(expected)));
				return;
			}
		}
		else
		{
			const QString previous = index < target->getChildCount()
				? QString::fromUtf8(target->getChild(index)->getAttr("value")) : QString();
			value = QInputDialog::getText(this, tr("Set widget parameter"), tr("Value"), QLineEdit::Normal,
				previous, &accepted).toUtf8();
			if (!accepted)
				return;
		}
		const XmlNodeRef entry = index == target->getChildCount() ? target->newChild(tag) : target->getChild(index);
		entry->setAttr(key, name.constData());
		entry->setAttr(slot ? "source" : "value", value.constData());
		TNodePath selected = path;
		selected.push_back(index);
		Commit(edited, selected, slot ? "Fill widget slot" : "Set widget parameter");
	}

	void SelectHierarchyPath(const TNodePath& path)
	{
		QTreeWidgetItem* item = m_layers->topLevelItem(0);
		for (const int index : path)
			item = item ? item->child(index) : nullptr;
		if (item)
		{
			m_layers->setCurrentItem(item);
			m_layers->scrollToItem(item);
		}
	}

	void RebuildAnimationTracks()
	{
		std::vector<CAnimationTracks::STrack> tracks;
		int duration = 0;
		CAnimationTracks::STrack cues;
		cues.label = tr("Events");
		std::function<void(const XmlNodeRef&, TNodePath)> collect = [&](const XmlNodeRef& node, TNodePath path)
		{
			for (int i = 0; i < node->getChildCount(); ++i)
			{
				const XmlNodeRef child = node->getChild(i);
				path.push_back(i);
				if (child->isTag("Track") && m_timelineClip == child->getAttr("animation")
				    && m_timelineInput == child->getAttr("input"))
				{
					CAnimationTracks::STrack track;
					track.label = QString("%1 · %2").arg(QString::fromUtf8(node->getAttr("id")),
						QString::fromUtf8(child->getAttr("property")));
					track.path = path;
					for (int j = 0; j < child->getChildCount(); ++j)
					{
						float time = 0.0f;
						if (!child->getChild(j)->getAttr("time", time) || !std::isfinite(time) || time < 0 || time > 600)
							continue;
						TNodePath key = path;
						key.push_back(j);
						const int milliseconds = qRound(time * 1000.0f);
						duration = std::max(duration, milliseconds);
						track.keys.push_back({ std::move(key), milliseconds });
					}
					tracks.push_back(std::move(track));
				}
				else if (child->isTag("Cue") && m_timelineInput.isEmpty() && !m_timelineClip.isEmpty()
				    && m_timelineClip == child->getAttr("animation"))
				{
					float time = 0.0f;
					if (child->getAttr("time", time) && std::isfinite(time) && time >= 0.0f && time <= 60.0f)
						cues.keys.push_back({ path, qRound(time * 1000.0f) });
				}
				else
					collect(child, path);
				path.pop_back();
			}
		};
		if (m_document)
			collect(m_document, {});
		if (!cues.keys.empty())
			tracks.push_back(std::move(cues));
		m_trackScroll->setVisible(!tracks.empty());
		const bool numericInput = !m_timelineInput.isEmpty();
		m_tracks->SetTracks(std::move(tracks), numericInput ? 1000 : duration, numericInput);
	}

	void ChooseAnimation()
	{
		ICryGameUI* ui = GetGameUI();
		if (!ui || !m_document || !m_view->GetCanvas())
			return;
		QStringList names{ tr("Default tracks") };
		QByteArrayList clips{ QByteArray() };
		QByteArrayList inputs{ QByteArray() };
		TNodePath path;
		FindPath(m_document, [&names, &clips, &inputs](const XmlNodeRef& node)
		{
			if (node->isTag("Track"))
			{
				const QByteArray clip = node->getAttr("animation");
				const QByteArray input = node->getAttr("input");
				if (!clip.isEmpty() && !clips.contains(clip))
				{
					names.push_back(QString::fromUtf8(clip));
					clips.push_back(clip);
				inputs.push_back(QByteArray());
				}
				else if (!input.isEmpty() && !inputs.contains(input))
				{
					names.push_back(tr("Input · %1").arg(QString::fromUtf8(input)));
				clips.push_back(QByteArray());
					inputs.push_back(input);
				}
			}
			return false;
		}, path);
		bool accepted = false;
		const int current = m_timelineInput.isEmpty() ? clips.indexOf(m_timelineClip) : inputs.indexOf(m_timelineInput);
		const QString name = QInputDialog::getItem(this, tr("Preview animation"), tr("Clip or numeric input"), names,
			qMax(0, current), false, &accepted);
		if (!accepted)
			return;
		const int index = names.indexOf(name);
		if (index < 0)
			return;
		m_timelineClip = clips[index];
		m_timelineInput = inputs[index];
		m_selectedTimeline = false;
		ui->PreviewNamedAnimation(m_view->GetCanvas(), m_timelineClip.constData());
		RebuildAnimationTracks();
		UpdateCanvasTimeline();
	}

	void MoveAnimationKeys(const QVector<TNodePath>& paths, int delta)
	{
		if (!m_document || paths.isEmpty() || delta == 0)
			return;
		const XmlNodeRef edited = m_document->clone();
		const XmlNodeRef selected = NodeAt(edited, paths.front());
		std::vector<XmlNodeRef> tracks;
		for (const auto& path : paths)
		{
			const XmlNodeRef key = NodeAt(edited, path);
			float time = 0.0f;
			if (!key || IsLocked(path) || (!key->isTag("Key") && !key->isTag("Cue")) || !key->getAttr("time", time))
				return;
			time += delta / 1000.0f;
			const XmlNodeRef parent = NodeAt(edited, path.mid(0, path.size() - 1));
			if (!parent || time < -0.00001f || time > (*parent->getAttr("input") ? 1.0f : 60.0f))
				return;
			key->setAttr("time", std::max(0.0f, time));
			if (key->isTag("Key") && std::find(tracks.begin(), tracks.end(), parent) == tracks.end())
				tracks.push_back(parent);
		}
		for (const auto& track : tracks)
		{
			std::vector<std::pair<float, XmlNodeRef>> keys;
			for (int i = 0; i < track->getChildCount(); ++i)
			{
				const XmlNodeRef key = track->getChild(i);
				float time = 0.0f;
				key->getAttr("time", time);
				keys.emplace_back(time, key);
			}
			std::stable_sort(keys.begin(), keys.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
			if (std::adjacent_find(keys.begin(), keys.end(), [](const auto& a, const auto& b)
			    { return b.first - a.first < 0.0005f; }) != keys.end())
				return;
			while (track->getChildCount())
				track->removeChild(track->getChild(0));
			for (const auto& key : keys)
				track->addChild(key.second);
		}
		TNodePath restored;
		FindPath(edited, [&selected](const XmlNodeRef& node) { return node == selected; }, restored);
		Commit(edited, restored, "Move Game UI keyframes");
		float time = 0.0f;
		selected->getAttr("time", time);
		m_timeline->setValue(qRound(time * 1000.0f));
	}

	void AddAnimationCue()
	{
		if (!m_document || !m_document->isTag("Canvas") || m_timelineClip.isEmpty())
		{
			m_status->setText(tr("Select a named animation in Preview animation."));
			return;
		}
		bool accepted = false;
		const QString action = QInputDialog::getText(this, tr("Add animation event"), tr("C++ action at the playhead"),
			QLineEdit::Normal, QString(), &accepted).trimmed();
		if (!accepted || action.isEmpty())
			return;
		const XmlNodeRef edited = m_document->clone();
		const auto cue = edited->newChild("Cue");
		cue->setAttr("animation", m_timelineClip.constData());
		cue->setAttr("action", action.toUtf8().constData());
		cue->setAttr("time", m_timeline->value() / 1000.0f);
		Commit(edited, { edited->getChildCount() - 1 }, "Add Game UI animation event");
	}

	void EditCurve(const XmlNodeRef& node)
	{
		Vec4 value(0.33f, 0.33f, 0.67f, 0.67f);
		node->getAttr("curve", value);
		CEditorDialog dialog("GameUIAnimationCurve", this, false);
		dialog.setWindowTitle(tr("Curve to the next key"));
		auto* layout = new QVBoxLayout(&dialog);
		auto* curve = new CCanvasCurveEditor(value, &dialog);
		layout->addWidget(curve);
		auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
		layout->addWidget(buttons);
		connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
		connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
		if (dialog.exec() == QDialog::Accepted)
		{
			const XmlNodeRef result = gEnv->pSystem->CreateXmlNode("Value");
			result->setAttr("curve", curve->Curve());
			EditProperty("curve", result->getAttr("curve"), false);
		}
	}

	void InspectSelection()
	{
		ICryGameUI* ui = GetGameUI();
		const XmlNodeRef node = NodeAt(m_document, m_selection);
		UI::SNodeInspection geometry;
		const CanvasId canvas = m_view->GetCanvas();
		if (!ui || !node || !ui->InspectNode(canvas, node->getAttr("id"), geometry))
			return;
		const auto stats = ui->GetCanvasStats(canvas);
		QString message = tr("%1 · %2 × %3 · clip %4 × %5 · %6 active items · %7 ms CPU P95")
			.arg(QString::fromUtf8(node->getAttr("id"))).arg(qRound(geometry.size.x)).arg(qRound(geometry.size.y))
			.arg(qRound(geometry.clipSize.x)).arg(qRound(geometry.clipSize.y)).arg(stats.visibleListRows)
			.arg(stats.cpuP95Milliseconds, 0, 'f', 2);
		if (geometry.focused)
			message += tr(" · Focused");
		if (geometry.hovered)
			message += tr(" · Pointer target");
		if (!geometry.style.empty())
			message += tr(" · Style %1").arg(QString::fromUtf8(geometry.style.c_str()));
		if (!geometry.action.empty())
			message += tr(" · Action %1").arg(QString::fromUtf8(geometry.action.c_str()));
		const auto* selected = m_layers->currentItem();
		if (selected && geometry.visibility.effective != UI::ENodeVisibility::Visible)
			message += " · " + selected->toolTip(PreviewVisibilityColumn).replace('\n', " · ");
		ui->VisitBinding(canvas, node->getAttr("bind"), [](const UI::SBindingValue& binding, void* context)
		{
			const QString value = binding.type == UI::EBindingType::Text ? QString::fromUtf8(binding.text.c_str())
				: binding.type == UI::EBindingType::Number ? QString::number(binding.number)
				: (binding.toggle ? tr("On") : tr("Off"));
			*static_cast<QString*>(context) += tr(" · Value %1").arg(value);
		}, &message);
		const Vec2 extent = m_view->PreviewClientSize();
		UI::SInteractionInspection interaction;
		if (extent.x > 0.0f && extent.y > 0.0f && geometry.size.x > 0.0f && geometry.size.y > 0.0f)
		{
			const Vec2 center = geometry.position + geometry.size * 0.5f;
			if (ui->InspectInteraction(canvas, Vec2(center.x / extent.x, center.y / extent.y), interaction))
				message += tr(" · Hit %1 · Focus %2 → %3").arg(QString::fromUtf8(interaction.hitPath.c_str()),
					QString::fromUtf8(interaction.previousFocus.c_str()), QString::fromUtf8(interaction.focus.c_str()));
		}
		const UI::SBatchBreakdown batch = ui->GetBatchBreakdown(canvas);
		message += tr(" · %1 layout passes · %2 texture / %3 clipping / %4 blend / %5 mask / %6 shader changes")
			.arg(stats.layoutPasses).arg(batch.texture).arg(batch.clipping).arg(batch.blending).arg(batch.masking).arg(batch.shader);
		m_status->setText(message);
		m_status->setToolTip(message);
	}

	void OpenLiveInspector()
	{
		if (!m_liveInspector)
		{
			m_liveInspector = new CCanvasDebugPane(this, m_view->GetCanvas(), [this](CanvasId canvas, const QByteArray& id)
			{
				if (!m_document || canvas != m_view->GetCanvas())
					return;
				TNodePath path;
				if (FindPath(m_document, [&id](const XmlNodeRef& node) { return id == node->getAttr("id"); }, path))
				{
					SelectHierarchyPath(path);
					const XmlNodeRef node = NodeAt(m_document, path);
					if (node)
						PickBinding(node, false);
				}
			});
		}
		m_liveInspector->show();
		m_liveInspector->raise();
		m_liveInspector->activateWindow();
	}

	void ExportContract()
	{
		ICryGameUI* ui = GetGameUI();
		if (!ui)
			return;
		const auto project = gEnv->pSystem->CreateXmlNode("GameUIContract");
		ui->VisitBindings([](const UI::SBindingDescriptor& field, void* context)
		{
			const auto binding = static_cast<IXmlNode*>(context)->newChild("Binding");
			binding->setAttr("name", field.name);
			binding->setAttr("type", UI::BindingTypeName(field.type));
		}, static_cast<IXmlNode*>(project));
		ui->VisitActions([](const char* action, const char*, void* context)
		{
			static_cast<IXmlNode*>(context)->newChild("Action")->setAttr("name", action);
		}, static_cast<IXmlNode*>(project));
		const QString path = QFileDialog::getSaveFileName(this, tr("Export C++ contract"), AssetFilePath("GameUIContract.xml"),
			tr("Game UI contract (*.xml)"));
		if (path.isEmpty())
			return;
		QSaveFile output(path);
		const bool saved = WriteDocument(output, project) && output.commit();
		m_status->setText(saved ? tr("Saved C++ contract to %1").arg(path) : tr("Could not save the C++ contract."));
	}

	void SetAnchorPreset(const Vec2& minimum, const Vec2& maximum)
	{
		ICryGameUI* ui = GetGameUI();
		if (!m_document || !ui)
			return;
		const auto paths = SelectedPaths(m_layers->selectedItems());
		const XmlNodeRef edited = m_document->clone();
		bool changed = false;
		for (const TNodePath& path : paths)
		{
			const XmlNodeRef node = NodeAt(edited, path);
			Cry::GameUI::SElementAnchorGeometry geometry;
			if (!node || IsLocked(path) || !ui->GetElementAnchorGeometry(m_view->GetCanvas(), node->getAttr("id"), geometry))
				continue;
			node->setAttr("anchorMin", minimum);
			node->setAttr("anchorMax", maximum);
			node->setAttr("pivot", minimum == maximum ? minimum : Vec2(ZERO));
			node->setAttr("position", Vec2(ZERO));
			if (minimum != maximum)
				node->setAttr("size", Vec2(ZERO));
			changed = true;
		}
		if (changed)
		{
			Commit(edited, m_selection, "Set Game UI anchors");
			RestoreSelection(paths);
		}
	}

	void ArrangeSelection(EArrange operation)
	{
		ICryGameUI* ui = GetGameUI();
		const auto paths = SelectedPaths(m_layers->selectedItems());
		if (!m_document || !ui || paths.size() < 2)
			return;
		const TNodePath parentPath = paths.front().mid(0, paths.front().size() - 1);
		const XmlNodeRef parent = NodeAt(m_document, parentPath);
		const QByteArray layout = parent ? QByteArray(parent->getAttr("layout")) : QByteArray();
		if (!parent || (!layout.isEmpty() && layout != "absolute" && layout != "overlay"))
			return;
		const Vec2 canvasSize = CanvasSize();
		const float scale = canvasSize.x > 0 && canvasSize.y > 0
			? std::min(m_view->width() / canvasSize.x, m_view->height() / canvasSize.y) : 0;
		if (scale <= 0.0f)
			return;
		const bool horizontal = operation <= EArrange::Right || operation == EArrange::SpaceHorizontally;
		const bool spaced = operation == EArrange::SpaceHorizontally || operation == EArrange::SpaceVertically;
		struct SEntry
		{
			TNodePath path;
			float start;
			float length;
		};
		std::vector<SEntry> items;
		for (const TNodePath& path : paths)
		{
			const XmlNodeRef node = NodeAt(m_document, path);
			Cry::GameUI::SElementGeometry geometry;
			if (!node || IsLocked(path) || path.mid(0, path.size() - 1) != parentPath
			    || !ui->GetElementGeometry(m_view->GetCanvas(), node->getAttr("id"), geometry))
				return;
			items.push_back({ path, horizontal ? geometry.position.x : geometry.position.y,
				horizontal ? geometry.size.x : geometry.size.y });
		}
		std::sort(items.begin(), items.end(), [](const SEntry& a, const SEntry& b) { return a.start < b.start; });
		const float first = items.front().start;
		float last = first;
		float occupied = 0;
		for (const auto& entry : items)
		{
			last = std::max(last, entry.start + entry.length);
			occupied += entry.length;
		}
		const float gap = (last - first - occupied) / static_cast<float>(items.size() - 1);
		float next = first;
		const XmlNodeRef edited = m_document->clone();
		for (const auto& entry : items)
		{
			float target = first;
			if (spaced)
			{
				target = next;
				next += entry.length + gap;
			}
			else if (operation == EArrange::Right || operation == EArrange::Bottom)
				target = last - entry.length;
			else if (operation == EArrange::Center || operation == EArrange::Middle)
				target = (first + last - entry.length) * 0.5f;
			const XmlNodeRef node = NodeAt(edited, entry.path);
			Vec2 position(ZERO);
			node->getAttr("position", position);
			(horizontal ? position.x : position.y) += (target - entry.start) / scale;
			node->setAttr("position", position);
		}
		Commit(edited, m_selection, "Arrange Game UI controls");
		RestoreSelection(paths);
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
		const auto control = std::find_if(std::begin(UI::Controls), std::end(UI::Controls),
			[&tag](const UI::SControlDescriptor& entry) { return tag == entry.tag; });
		if (!styles && tag != "Instance" && (control == std::end(UI::Controls) || version < control->minimumVersion))
		{
			m_status->setText(tr("This control requires a version 2 canvas."));
			return;
		}
		TNodePath parentPath;
		const XmlNodeRef selected = NodeAt(document, m_selection);
		if (version == 2 && IsContainer(selected))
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
			if (tag == "ScaleBox")
				size = Vec2(320, 180);
			node->setAttr("color", tag == "Label" ? "#FFFFFF" : "#365579");
			if (tag == "Image")
				node->setAttr("source", "%ENGINE%/EngineAssets/Textures/white.dds");
			if (tag == "Slot")
				node->setAttr("color", "#00000000");
			if (tag == "Label" || tag == "Button" || tag == "ToggleButton" || tag == "RadioButton")
				node->setAttr("text", tag.constData());
			if (tag == "ToggleButton")
				node->setAttr("checkedText", "On");
			if (tag == "KeySelector")
				node->setAttr("text", "Unassigned");
			if (tag == "RangeSlider")
			{
				node->setAttr("value", 0.25f);
				node->setAttr("upperValue", 0.75f);
				node->setAttr("checkedColor", "#68C5B1");
			}
			if (tag == "RadioButton")
				node->setAttr("radioGroup", "options");
			if (tag == "SpinBox")
			{
				node->setAttr("numberMax", 100.0f);
				node->setAttr("value", 1.0f);
			}
			if (tag == "RichText")
				node->newChild("Span")->setAttr("text", "Styled text");
			if (tag == "MultiLineTextField")
				size = Vec2(420, 140);
			if (IsListTag(node))
			{
				size = Vec2(400, 220);
				if (tag == "TileView")
				{
					node->setAttr("columns", 3);
					node->setAttr("rowHeight", 72.0f);
				}
				if (tag == "Table")
				{
					XmlNodeRef name = node->newChild("Column");
					name->setAttr("field", "row.text");
					name->setAttr("text", "Item");
					name->setAttr("weight", 2.0f);
					XmlNodeRef quantity = node->newChild("Column");
					quantity->setAttr("field", "quantity");
					quantity->setAttr("text", "Quantity");
					node->setAttr("color", "#213346");
					node->setAttr("hoverColor", "#375571");
					node->setAttr("checkedColor", "#285D59");
				}
			}
			if (tag == "Foldout")
			{
				size = Vec2(320, 0);
				node->setAttr("layout", "vertical");
				node->setAttr("gap", 4.0f);
				node->setAttr("color", "#00000000");
				const QByteArray heading = UniqueId(document, "foldoutTitle");
				XmlNodeRef toggle = node->newChild("ToggleButton");
				toggle->setAttr("id", heading.constData());
				toggle->setAttr("size", Vec2(320, 42));
				toggle->setAttr("text", "Show details");
				toggle->setAttr("checkedText", "Hide details");
				toggle->setAttr("color", "#365579");
				XmlNodeRef body = node->newChild("Panel");
				body->setAttr("id", UniqueId(document, "foldoutContent").constData());
				body->setAttr("size", Vec2(320, 0));
				body->setAttr("layout", "vertical");
				body->setAttr("color", "#00000000");
				body->setAttr("visibilitySource", heading.constData());
				body->setAttr("visibilityValue", "on");
			}
			if (IsSelectorTag(node))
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
		if (ValidateEdit(document))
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
			int index = node->getChildCount();
			float next = time + 0.15f;
			if (*node->getAttr("input"))
			{
				next = std::min(next, 1.0f);
				if (next <= time && index > 1)
				{
					float before = 0.0f;
					node->getChild(index - 2)->getAttr("time", before);
					next = (time + before) * 0.5f;
					--index;
				}
			}
			const XmlNodeRef key = gEnv->pSystem->CreateXmlNode("Key");
			key->setAttr("time", next);
			key->setAttr("value", previous->getAttr("value"));
			if (index == node->getChildCount())
				node->addChild(key);
			else
				node->insertChild(index, key);
			path.push_back(index);
			Commit(edited, path, "Add Game UI animation key");
			return;
		}
		if (node->isTag("Override") || node->isTag("Choice") || node->isTag("Span") || node->isTag("Column"))
		{
			path.pop_back();
			node = NodeAt(edited, path);
		}
		if (node->isTag("Table"))
		{
			if (node->getChildCount() >= 16)
				return;
			QStringList fields;
			for (int i = 0; i < node->getChildCount(); ++i)
				fields.push_back(QString::fromUtf8(node->getChild(i)->getAttr("field")));
			int suffix = 1;
			while (fields.contains(QString("field%1").arg(suffix)))
				++suffix;
			const XmlNodeRef column = node->newChild("Column");
			column->setAttr("field", ("field" + QByteArray::number(suffix)).constData());
			column->setAttr("text", "New column");
			path.push_back(node->getChildCount() - 1);
			Commit(edited, path, "Add Game UI table column");
			return;
		}
		if (node->isTag("RichText"))
		{
			XmlNodeRef span = node->newChild("Span");
			span->setAttr("text", "New span");
			path.push_back(node->getChildCount() - 1);
			Commit(edited, path, "Add rich text span");
			return;
		}
		if (IsSelectorTag(node))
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
			                          std::array<const char*, 3>{ "scaleXY", "0.9,1.1", "1,1" },
			                          std::array<const char*, 3>{ "rotation", "-10", "0" },
			                          std::array<const char*, 3>{ "color", "#637B88", "#FFFFFF" } })
			{
				bool exists = false;
				for (int i = 0; i < node->getChildCount(); ++i)
				{
					const XmlNodeRef child = node->getChild(i);
					exists |= child->isTag("Track") && std::strcmp(child->getAttr("property"), track[0]) == 0
						&& m_timelineClip == child->getAttr("animation") && m_timelineInput == child->getAttr("input");
				}
				if (exists)
					continue;
				const XmlNodeRef property = node->newChild("Track");
				property->setAttr("property", track[0]);
				property->setAttr("easing", "smooth");
				if (!m_timelineClip.isEmpty())
					property->setAttr("animation", m_timelineClip.constData());
				if (!m_timelineInput.isEmpty())
					property->setAttr("input", m_timelineInput.constData());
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
		if (version != 2 || !node || (!node->isTag("Label") && !node->isTag("Button") && !node->isTag("ToggleButton")
		    && !node->isTag("Choice") && !node->isTag("Override")))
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
		if (node->haveAttr("tooltip"))
			translation->setAttr("tooltip", node->getAttr("tooltip"));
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
		{
			m_view->SetPlayback(Cry::GameUI::ECanvasPlaybackState::Live);
			ui->PlayAnimation(m_view->GetCanvas(), node->getAttr("id"), reverse);
		}
	}

	void MockSelection(size_t count)
	{
		ICryGameUI* ui = GetGameUI();
		const XmlNodeRef node = NodeAt(m_document, m_selection);
		if (!ui || !node)
			return;
		const CanvasId canvas = m_view->GetCanvas();
		if (IsListTag(node))
		{
			using namespace Cry::GameUI;
			QByteArray heightField(node->getAttr("rowHeightField"));
			const bool table = node->isTag("Table");
			const std::array<QByteArray, 4> defaultFields{ "row.map", "row.players", "row.ping", "row.favorite" };
			if (heightField == "row.text" || (!table && std::find(defaultFields.begin(), defaultFields.end(), heightField) != defaultFields.end()))
				heightField.clear();
			std::vector<QByteArray> columnFields;
			for (int i = 0; i < node->getChildCount(); ++i)
			{
				const XmlNodeRef column = node->getChild(i);
				const QByteArray field(column->getAttr("field"));
				if (column->isTag("Column") && !field.isEmpty() && field != "row.text" && field != heightField)
					columnFields.push_back(field);
			}
			const size_t fieldCount = (table ? columnFields.size() : defaultFields.size()) + (heightField.isEmpty() ? 0 : 1);
			float rowHeight = 32.0f;
			node->getAttr("rowHeight", rowHeight);
			std::vector<string> labels(count);
			std::vector<SListField> fields(count * fieldCount);
			std::vector<SListEntry> rows(count);
			for (size_t i = 0; i < count; ++i)
			{
				labels[i].Format("Item %u", static_cast<unsigned int>(i + 1));
				SListField* row = fieldCount ? fields.data() + i * fieldCount : nullptr;
				size_t fieldIndex = 0;
				if (table)
				{
					for (const auto& column : columnFields)
					{
						row[fieldIndex] = { column.constData(), SBindingValue::Number(static_cast<float>((i + fieldIndex) % 89 + 1)) };
						++fieldIndex;
					}
				}
				else
				{
					row[0] = { defaultFields[0].constData(), SBindingValue::Text(i % 2 == 0 ? "Woodland" : "Airfield") };
					row[1] = { defaultFields[1].constData(), SBindingValue::Number(static_cast<float>(i % 16)) };
					row[2] = { defaultFields[2].constData(), SBindingValue::Number(static_cast<float>(12 + i % 89)) };
					row[3] = { defaultFields[3].constData(), SBindingValue::Toggle(i % 3 == 0) };
					fieldIndex = defaultFields.size();
				}
				if (!heightField.isEmpty())
					row[fieldIndex] = { heightField.constData(), SBindingValue::Number(rowHeight + static_cast<float>(i % 3) * 6.0f) };
				const uint64 parent = node->isTag("TreeView") && i % 5 ? i - i % 5 + 1 : 0;
				rows[i] = { i + 1, labels[i].c_str(), parent, row, fieldCount };
			}
			if (ui->SetListEntries(canvas, node->getAttr("id"), rows.data(), rows.size()))
				m_status->setText(tr("%1 preview items").arg(count));
		}
		else
		{
			const char* binding = node->getAttr("bind");
			UI::SBindingValue value;
			if (!ui->VisitBinding(canvas, binding, [](const UI::SBindingValue& result, void* context)
			{
				auto& preview = *static_cast<UI::SBindingValue*>(context);
				preview.type = result.type;
				preview.toggle = result.toggle;
			}, &value))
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
		auto paths = SelectedPaths(m_layers->selectedItems());
		paths.erase(std::remove_if(paths.begin(), paths.end(),
			[this](const TNodePath& path) { return IsLocked(path); }), paths.end());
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

	void CopySelection()
	{
		if (!m_document)
			return;
		const auto paths = SelectedPaths(m_layers->selectedItems());
		if (paths.empty())
			return;
		const XmlNodeRef fragment = gEnv->pSystem->CreateXmlNode("CanvasSelection");
		for (const TNodePath& path : paths)
			if (const XmlNodeRef node = NodeAt(m_document, path))
				fragment->addChild(node->clone());
		auto* data = new QMimeData();
		data->setData(NodesMime, QByteArray(fragment->getXML().c_str()));
		QApplication::clipboard()->setMimeData(data);
	}

	void PasteSelection()
	{
		if (!m_document || !m_document->isTag("Canvas"))
			return;
		const QByteArray bytes = QApplication::clipboard()->mimeData()->data(NodesMime);
		if (bytes.isEmpty() || bytes.size() > 4 * 1024 * 1024)
			return;
		const XmlNodeRef fragment = gEnv->pSystem->LoadXmlFromBuffer(bytes.constData(), static_cast<size_t>(bytes.size()));
		if (!fragment || !fragment->isTag("CanvasSelection") || !fragment->getChildCount())
			return;
		const XmlNodeRef edited = m_document->clone();
		const XmlNodeRef selected = NodeAt(edited, m_selection);
		TNodePath destination;
		int version = 1;
		edited->getAttr("version", version);
		if (version == 2 && IsContainer(selected))
			destination = m_selection;
		const XmlNodeRef parent = NodeAt(edited, destination);
		const int first = parent->getChildCount();
		std::map<QByteArray, QByteArray> ids;
		std::function<void(const XmlNodeRef&)> assignIds = [&](const XmlNodeRef& node)
		{
			const QByteArray id = node->getAttr("id");
			if (!id.isEmpty() && !node->isTag("Choice"))
			{
				TNodePath unused;
				if (FindPath(edited, [&id](const XmlNodeRef& other) { return id == other->getAttr("id"); }, unused))
				{
					const QByteArray replacement = UniqueId(edited, id + "Copy");
					ids.emplace(id, replacement);
					node->setAttr("id", replacement.constData());
				}
			}
			const QByteArray binding = node->getAttr("bind");
			TNodePath unused;
			if (!binding.isEmpty() && FindPath(edited, [&binding](const XmlNodeRef& other)
			{
				return binding == other->getAttr("bind");
			}, unused))
			{
				node->delAttr("bind");
				node->delAttr("bindType");
			}
			for (int i = 0; i < node->getChildCount(); ++i)
				assignIds(node->getChild(i));
		};
		for (int i = 0; i < fragment->getChildCount(); ++i)
		{
			const XmlNodeRef element = fragment->getChild(i)->clone();
			assignIds(element);
			parent->addChild(element);
		}
		std::function<void(const XmlNodeRef&)> retarget = [&](const XmlNodeRef& node)
		{
			const auto target = ids.find(node->getAttr("target"));
			if (node->isTag("Scrollbar") && target != ids.end())
				node->setAttr("target", target->second.constData());
			for (int i = 0; i < node->getChildCount(); ++i)
				retarget(node->getChild(i));
		};
		for (int i = first; i < parent->getChildCount(); ++i)
			retarget(parent->getChild(i));
		Cry::GameUI::SAssetDiagnostic diagnostic;
		ICryGameUI* ui = GetGameUI();
		const CAsset* asset = GetAssetBeingEdited();
		if (!ui || !ui->ValidateAsset(edited, asset ? asset->GetFile(0) : "", diagnostic))
		{
			m_status->setText(tr("Could not paste: %1").arg(QString::fromUtf8(diagnostic.message.c_str())));
			return;
		}
		destination.push_back(first);
		Commit(edited, destination, "Paste Game UI controls");
	}

	bool BeginTransform(const QPointF& point)
	{
		m_transform.clear();
		m_snapTargets.clear();
		m_moveKeyTime = -1;
		m_movingBounds = {};
		m_resizeHandle = nullptr;
		m_anchorDrag = EAnchorDrag::None;
		m_marginDrag = -1;
		const Vec2 size = CanvasSize();
		ICryGameUI* ui = GetGameUI();
		if (!ui || !m_document || !m_view->GetCanvas() || size.x <= 0 || size.y <= 0)
			return false;
		m_transformCanvas = m_view->GetCanvas();
		const Vec2 cursor = m_view->ToPreviewClient(point);
		const Vec2 tolerance = m_view->ToPreviewClient(QPointF(8, 8));
		const XmlNodeRef selected = NodeAt(m_document, m_selection);
		const Qt::KeyboardModifiers modifiers = QApplication::keyboardModifiers();
		UI::SElementGeometry geometry;
		const bool hasGeometry = selected && !m_selection.isEmpty()
			&& ui->GetElementGeometry(m_transformCanvas, selected->getAttr("id"), geometry);
		const bool hasAnchors = hasGeometry && ui->GetElementAnchorGeometry(m_transformCanvas, selected->getAttr("id"), m_anchorGeometry);
		int version = 1;
		m_document->getAttr("version", version);
		const bool freelyPositioned = version == 1 || hasAnchors;
		if (hasGeometry && (modifiers & Qt::ControlModifier) && (modifiers & Qt::AltModifier))
		{
			const Vec2 start = geometry.position;
			const Vec2 end = start + geometry.size;
			if (cursor.y >= start.y && cursor.y <= end.y)
			{
				if (std::abs(cursor.x - start.x) <= tolerance.x) m_marginDrag = 0;
				else if (std::abs(cursor.x - end.x) <= tolerance.x) m_marginDrag = 2;
			}
			if (m_marginDrag < 0 && cursor.x >= start.x && cursor.x <= end.x)
			{
				if (std::abs(cursor.y - start.y) <= tolerance.y) m_marginDrag = 1;
				else if (std::abs(cursor.y - end.y) <= tolerance.y) m_marginDrag = 3;
			}
		}
		if (m_marginDrag < 0 && hasAnchors && (modifiers & Qt::ControlModifier))
		{
			const auto matchesHandle = [&](const Vec2& anchor)
			{
				return std::abs(cursor.x - anchor.x) <= tolerance.x && std::abs(cursor.y - anchor.y) <= tolerance.y;
			};
			if (matchesHandle(m_anchorGeometry.minimum))
				m_anchorDrag = m_anchorGeometry.minimum == m_anchorGeometry.maximum ? EAnchorDrag::Point : EAnchorDrag::Minimum;
			else if (matchesHandle(m_anchorGeometry.maximum))
				m_anchorDrag = EAnchorDrag::Maximum;
		}
		if (m_marginDrag < 0 && m_anchorDrag == EAnchorDrag::None && hasGeometry
		    && geometry.size.x > 0 && geometry.size.y > 0 && !IsLocked(m_selection))
		{
			float nearest = 1.0f;
			for (const UI::SCanvasResizeHandle& handle : UI::CanvasResizeHandles)
			{
				if (!handle.IsAvailable(freelyPositioned))
					continue;
				const Vec2 distance = cursor - handle.Center(geometry.position, geometry.size);
				const float normalized = Vec2(distance.x / tolerance.x, distance.y / tolerance.y).GetLengthSquared();
				if (normalized <= nearest)
				{
					nearest = normalized;
					m_resizeHandle = &handle;
				}
			}
		}
		const bool single = m_resizeHandle || m_anchorDrag != EAnchorDrag::None || m_marginDrag >= 0;
		if (!single)
		{
			bool selectedHit = false;
			for (const TNodePath& path : SelectedPaths(m_layers->selectedItems()))
			{
				const XmlNodeRef node = NodeAt(m_document, path);
				if (node && ui->GetElementGeometry(m_transformCanvas, node->getAttr("id"), geometry)
					&& QRectF(geometry.position.x, geometry.position.y, geometry.size.x, geometry.size.y).contains(cursor.x, cursor.y))
				{
					selectedHit = true;
					break;
				}
			}
			if (!selectedHit)
				SelectAt(point);
		}
		const auto paths = single ? std::vector<TNodePath>{ m_selection } : SelectedPaths(m_layers->selectedItems());
		for (const TNodePath& path : paths)
		{
			const XmlNodeRef node = NodeAt(m_document, path);
			if (!node || IsLocked(path) || !ui->GetElementGeometry(m_transformCanvas, node->getAttr("id"), geometry))
				continue;
			const XmlNodeRef parent = NodeAt(m_document, path.mid(0, path.size() - 1));
			const QByteArray layout = parent->getAttr("layout");
			if (!single && !layout.isEmpty() && layout != "absolute" && layout != "overlay")
				continue;
			STransform transform;
			transform.path = path;
			transform.id = node->getAttr("id");
			transform.layoutScale = ui->GetElementLayoutScale(m_transformCanvas, transform.id.constData());
			if (transform.layoutScale <= 0.0f)
				continue;
			node->getAttr("position", transform.position);
			node->getAttr("size", transform.size);
			transform.visualSize = geometry.size / transform.layoutScale;
			m_movingBounds |= QRectF(geometry.position.x, geometry.position.y, geometry.size.x, geometry.size.y);
			if (m_resizeHandle)
			{
				transform.freelyPositioned = freelyPositioned;
				if (version == 1)
				{
					transform.maximum = Vec2(
						m_resizeHandle->x < 0 ? transform.position.x + transform.size.x : size.x - transform.position.x,
						m_resizeHandle->y < 0 ? transform.position.y + transform.size.y : size.y - transform.position.y);
					transform.minimum = Vec2(std::min(1.0f, transform.size.x), std::min(1.0f, transform.size.y));
				}
				else if (hasAnchors)
				{
					transform.anchorSpan = (m_anchorGeometry.maximum - m_anchorGeometry.minimum) / transform.layoutScale;
					node->getAttr("pivot", transform.pivot);
					Vec2 minimum(ZERO), maximum(65536, 65536);
					node->getAttr("minSize", minimum);
					node->getAttr("maxSize", maximum);
						node->getAttr(UI::AspectRatioProperty.name, transform.aspectRatio);
					transform.minimum = Vec2(
						clamp_tpl(std::max(1.0f, transform.anchorSpan.x), minimum.x, maximum.x),
						clamp_tpl(std::max(1.0f, transform.anchorSpan.y), minimum.y, maximum.y));
					transform.maximum = Vec2(
						clamp_tpl(transform.anchorSpan.x + 8192, minimum.x, maximum.x),
						clamp_tpl(transform.anchorSpan.y + 8192, minimum.y, maximum.y));
					// Fitting the aspect ratio can make a stretched node smaller than its anchor span.
					transform.minimum.x = std::min(transform.minimum.x, transform.visualSize.x);
					transform.minimum.y = std::min(transform.minimum.y, transform.visualSize.y);
				}
			}
			m_transform.push_back(std::move(transform));
		}
		if (m_autoKey && !m_transform.empty() && !m_resizeHandle && m_anchorDrag == EAnchorDrag::None && m_marginDrag < 0
		    && std::all_of(m_transform.begin(), m_transform.end(), [this](const STransform& item)
		    { return CanRecordKeys(NodeAt(m_document, item.path)); }))
		{
			m_moveKeyTime = m_timeline->value();
			SeekTimeline(m_moveKeyTime);
		}
		if (!single && m_snapToElements && !m_transform.empty())
		{
			const TNodePath parentPath = m_transform.front().path.mid(0, m_transform.front().path.size() - 1);
			const XmlNodeRef parent = NodeAt(m_document, parentPath);
			float gap = 8.0f;
			parent->getAttr("gap", gap);
			m_snapGap = gap * m_transform.front().layoutScale;
			for (int i = 0; i < parent->getChildCount(); ++i)
			{
				TNodePath path = parentPath;
				path.push_back(i);
				if (std::any_of(m_transform.begin(), m_transform.end(), [&](const STransform& item) { return item.path == path; }))
					continue;
				const char* id = parent->getChild(i)->getAttr("id");
				if (ui->GetElementGeometry(m_transformCanvas, id, geometry) && geometry.size.x > 0 && geometry.size.y > 0)
					m_snapTargets.emplace_back(geometry.position.x, geometry.position.y, geometry.size.x, geometry.size.y);
			}
		}
		return !m_transform.empty();
	}

	UI::SCanvasGuides SnapMove(Vec2& movement)
	{
		const QRectF box = m_movingBounds.translated(movement.x, movement.y);
		const Vec2 tolerance = m_view->ToPreviewClient(QPointF(6, 6));
		Vec2 correction(ZERO);
		UI::SCanvasGuides guides;
		std::array<bool, 2> spacing{};
		const auto consider = [&](int axis, float source, float target, bool gap)
		{
			const float delta = target - source;
			if (std::abs(delta) >= std::abs(correction[axis]) && (axis == 0 ? guides.vertical : guides.horizontal))
				return;
			if (std::abs(delta) > tolerance[axis])
				return;
			(axis == 0 ? guides.vertical : guides.horizontal) = true;
			correction[axis] = delta;
			guides.position[axis] = target;
			spacing[axis] = gap;
		};
		for (const QRectF& peer : m_snapTargets)
		{
			consider(0, box.left(), peer.left(), false);
			consider(0, box.right(), peer.right(), false);
			consider(0, box.center().x(), peer.center().x(), false);
			consider(1, box.top(), peer.top(), false);
			consider(1, box.bottom(), peer.bottom(), false);
			consider(1, box.center().y(), peer.center().y(), false);
			if (box.top() < peer.bottom() && peer.top() < box.bottom())
			{
				consider(0, box.right(), peer.left() - m_snapGap, true);
				consider(0, box.left(), peer.right() + m_snapGap, true);
			}
			if (box.left() < peer.right() && peer.left() < box.right())
			{
				consider(1, box.bottom(), peer.top() - m_snapGap, true);
				consider(1, box.top(), peer.bottom() + m_snapGap, true);
			}
		}
		movement += correction;
		if (guides.vertical || guides.horizontal)
		{
			const float scale = m_transform.front().layoutScale;
			m_status->setText(spacing[0] || spacing[1]
				? tr("Sibling gap %1").arg(QString::number(m_snapGap / scale, 'f', 1))
				: tr("Aligned with sibling"));
		}
		return guides;
	}

	bool ResizeTransform(const STransform& transform, const Vec2& movement, const XmlNodeRef& node,
	                     UI::SElementPresentation& preview) const
	{
		const auto& handle = *m_resizeHandle;
		const Vec2 adjustment(movement.x * handle.x, movement.y * handle.y);
		if (adjustment.IsZero())
			return false;

		Vec2 extent = transform.visualSize + adjustment;
		if (transform.aspectRatio > 0.0f)
		{
			const float ratio = transform.aspectRatio;
			const float fromHeight = adjustment.y * ratio;
			const float widthChange = std::abs(fromHeight) > std::abs(adjustment.x) ? fromHeight : adjustment.x;
			const float low = std::max(transform.minimum.x, transform.minimum.y * ratio);
			const float high = std::min(transform.maximum.x, transform.maximum.y * ratio);
			const float width = clamp_tpl(transform.visualSize.x + widthChange, std::min(low, high), high);
			extent = Vec2(width, width / ratio);
		}
		else
		{
			extent.x = clamp_tpl(extent.x, transform.minimum.x, transform.maximum.x);
			extent.y = clamp_tpl(extent.y, transform.minimum.y, transform.maximum.y);
		}
		const Vec2 change = extent - transform.visualSize;
		if (change.IsZero() || extent.x <= 0 || extent.y <= 0)
			return false;

		// A leading handle leaves the far edge fixed. A ratio-linked axis grows about its center.
		const Vec2 shift = Vec2(change.x * (handle.x - 1), change.y * (handle.y - 1)) * 0.5f;
		if (node)
		{
			const Vec2 basis = transform.freelyPositioned ? extent - transform.anchorSpan : transform.size + change;
			const float minimumBasis = transform.freelyPositioned ? 0.0f : 1.0f;
			const Vec2 size(change.x == 0 ? transform.size.x : clamp_tpl(basis.x, minimumBasis, 8192.0f),
			                change.y == 0 ? transform.size.y : clamp_tpl(basis.y, minimumBasis, 8192.0f));
			node->setAttr("size", size);
			if (transform.freelyPositioned)
				node->setAttr("position", transform.position + shift
					+ Vec2(transform.pivot.x * change.x, transform.pivot.y * change.y));
		}
		else
		{
			preview.offset = shift;
			preview.size = extent;
		}
		return true;
	}

	void TransformSelection(const QPoint& delta, bool fine, bool finish)
	{
		ICryGameUI* ui = GetGameUI();
		if (!ui || m_transform.empty() || m_view->GetCanvas() != m_transformCanvas)
			return;
		const bool moved = delta.manhattanLength() >= QApplication::startDragDistance();
		Vec2 logicalMovement = m_view->ToPreviewClient(QPointF(delta));
		if (m_marginDrag >= 0)
		{
			if (finish)
			{
				if (moved)
				{
					const STransform& transform = m_transform.front();
					const XmlNodeRef edited = m_document->clone();
					const XmlNodeRef node = NodeAt(edited, transform.path);
					Vec4 margin(ZERO);
					node->getAttr("margin", margin);
					float* sides[] = { &margin.x, &margin.y, &margin.z, &margin.w };
					float& side = *sides[m_marginDrag];
					const Vec2 adjustment = logicalMovement / transform.layoutScale;
					const float change = m_marginDrag % 2 == 0 ? adjustment.x : adjustment.y;
					side = clamp_tpl(side + (m_marginDrag < 2 ? change : -change), 0.0f, 8192.0f);
					node->setAttr("margin", margin);
					Commit(edited, m_selection, "Adjust Game UI margin");
				}
				m_transform.clear();
			}
			return;
		}
		if (m_anchorDrag != EAnchorDrag::None)
		{
			if (finish)
			{
				if (moved)
				{
					const XmlNodeRef edited = m_document->clone();
					const XmlNodeRef node = NodeAt(edited, m_transform.front().path);
					Vec2 minimum(ZERO), maximum(ZERO);
					node->getAttr("anchorMin", minimum);
					maximum = minimum;
					node->getAttr("anchorMax", maximum);
					const Vec2 shift(logicalMovement.x / m_anchorGeometry.parentSize.x, logicalMovement.y / m_anchorGeometry.parentSize.y);
					const auto move = [&](const Vec2& anchor, const Vec2& low, const Vec2& high)
					{
						const Vec2 changed = anchor + shift;
						const auto snap = [fine](float value) { return fine ? value : std::round(value * 20.0f) / 20.0f; };
						return Vec2(clamp_tpl(snap(changed.x), low.x, high.x), clamp_tpl(snap(changed.y), low.y, high.y));
					};
					if (m_anchorDrag == EAnchorDrag::Point)
						minimum = maximum = move(minimum, Vec2(ZERO), Vec2(1, 1));
					else if (m_anchorDrag == EAnchorDrag::Minimum)
						minimum = move(minimum, Vec2(ZERO), maximum);
					else
						maximum = move(maximum, minimum, Vec2(1, 1));
					node->setAttr("anchorMin", minimum);
					node->setAttr("anchorMax", maximum);
					Commit(edited, m_selection, "Move Game UI anchor");
				}
				m_transform.clear();
			}
			return;
		}
		const UI::SCanvasGuides guides = moved && !fine && !m_snapTargets.empty() ? SnapMove(logicalMovement) : UI::SCanvasGuides{};
		ui->SetAuthoringGuides(m_transformCanvas, finish ? UI::SCanvasGuides{} : guides);
		const auto snap = [this, fine](float value, bool aligned)
		{
			return fine || aligned || !m_snapToGrid ? value : std::round(value / 4.0f) * 4.0f;
		};
		const XmlNodeRef edited = finish && moved ? m_document->clone() : XmlNodeRef();
		bool changed = false;
		for (const STransform& transform : m_transform)
		{
			const Vec2 logical = logicalMovement / transform.layoutScale;
			const Vec2 movement = moved ? Vec2(snap(logical.x, guides.vertical), snap(logical.y, guides.horizontal)) : Vec2(ZERO);
			UI::SElementPresentation preview;
			const XmlNodeRef node = edited ? NodeAt(edited, transform.path) : XmlNodeRef();
			if (m_resizeHandle)
				changed |= ResizeTransform(transform, movement, node, preview);
			else if (!movement.IsZero())
			{
				if (node && m_moveKeyTime >= 0)
				{
					Vec4 offset(ZERO);
					const float time = m_moveKeyTime / 1000.0f;
					ui->SampleAnimationTrack(m_transformCanvas, transform.id.constData(), m_timelineClip.constData(),
						m_timelineInput.constData(), UI::ETrackProperty::Offset, time, offset);
					offset.x += movement.x;
					offset.y += movement.y;
					WriteAnimationKey(node, transform.path, "offset", FormatKeyValue(UI::ETrackProperty::Offset, offset), time);
				}
				else if (node)
					node->setAttr("position", transform.position + movement);
				else if (!finish)
					preview.offset = movement;
				changed = true;
			}
			ui->SetElementPresentation(m_transformCanvas, transform.id.constData(), preview);
		}
		if (finish)
		{
			m_transform.clear();
			if (edited && changed && (m_moveKeyTime < 0 || ValidateEdit(edited)))
			{
				const auto paths = InspectorSelection();
				Commit(edited, m_selection, m_moveKeyTime >= 0 ? "Record Game UI offset key" :
					m_resizeHandle ? "Resize Game UI selection" : "Move Game UI selection");
				RestoreSelection(paths);
				if (m_moveKeyTime >= 0)
					RestorePlayhead(m_moveKeyTime);
			}
		}
	}

	void ReorderSelection(int direction)
	{
		auto* item = m_layers->currentItem();
		auto* parent = item ? item->parent() : nullptr;
		if (!parent)
			return;
		for (int i = parent->indexOfChild(item) + direction; i >= 0 && i < parent->childCount(); i += direction)
		{
			auto* sibling = parent->child(i);
			if (HasNodeVisibility(NodeAt(m_document, ItemPath(sibling))))
			{
				MoveSelection({ item }, sibling, direction, false);
				return;
			}
		}
	}

	bool KeepMovedPositions(const XmlNodeRef& edited, const std::vector<XmlNodeRef>& moved)
	{
		ICryGameUI* ui = GetGameUI();
		if (!ui || !m_view->GetCanvas())
			return false;
		const UI::CanvasId measured = ui->CreateCanvas(ApplyPreviewOverrides(edited));
		if (!measured)
			return false;
		if (!m_shownGroup.isEmpty())
			ui->SetGroupPreview(measured, m_shownGroup.constData(), true);
		ui->SetCanvasSafeArea(measured, m_safeArea ? &*m_safeArea : nullptr);
		bool valid = ui->MeasureCanvas(measured, m_view->PreviewClientSize());
		for (const XmlNodeRef& node : moved)
		{
			const char* id = node->getAttr("id");
			UI::SElementGeometry before, after;
			UI::SElementAnchorGeometry anchors;
			const float scale = ui->GetElementLayoutScale(measured, id);
			if (!valid || scale <= 0.0f || !ui->GetElementAnchorGeometry(measured, id, anchors)
			    || !ui->GetElementGeometry(m_view->GetCanvas(), id, before) || !ui->GetElementGeometry(measured, id, after))
			{
				valid = false;
				break;
			}
			Vec2 position(ZERO);
			node->getAttr("position", position);
			node->setAttr("position", position + (before.position - after.position) / scale);
		}
		ui->DestroyCanvas(measured);
		return valid;
	}

	void MoveSelection(const QList<QTreeWidgetItem*>& items, QTreeWidgetItem* target, int side, bool keepPosition)
	{
		const auto paths = SelectedPaths(items);
		const TNodePath targetPath = ItemPath(target);
		if (!m_document || paths.empty())
			return;
		if (IsLocked(targetPath) || std::any_of(paths.begin(), paths.end(), [this](const TNodePath& path) { return IsLocked(path); }))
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
				node->isTag("Column") ? destination->isTag("Table") :
				destination->isTag("Canvas") || (version == 2 && IsContainer(destination));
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
		if (keepPosition)
		{
			std::vector<XmlNodeRef> moved;
			for (const auto& entry : nodes)
				if (entry.first != destination)
					moved.push_back(entry.second);
			if (!moved.empty() && !KeepMovedPositions(edited, moved))
			{
				m_status->setText(tr("Keeping the preview position requires a visible control and an absolute destination layout."));
				return;
			}
		}
		TNodePath selection;
		FindPath(edited, [&nodes](const XmlNodeRef& node) { return node == nodes.front().second; }, selection);
		if (ValidateEdit(edited))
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
			ui->SetLayoutOverlay(m_view->GetCanvas(), m_overlay, node && !m_view->interact ? node->getAttr("id") : "");
		}
		if (!m_selectedTimeline)
		{
			UpdateCanvasTimeline();
			return;
		}
		TNodePath path = m_selection;
		XmlNodeRef target = NodeAt(m_document, path);
		while (target && (target->isTag("Track") || target->isTag("Key")) && !path.isEmpty())
		{
			path.pop_back();
			target = NodeAt(m_document, path);
		}
		float duration = 0.0f;
		if (target)
			for (int track = 0; track < target->getChildCount(); ++track)
				if (const XmlNodeRef node = target->getChild(track); node->isTag("Track") && !*node->getAttr("input"))
					for (int key = 0; key < node->getChildCount(); ++key)
					{
						float time = 0.0f;
						if (node->getChild(key)->getAttr("time", time))
							duration = std::max(duration, time);
					}
		const QSignalBlocker block(m_timeline);
		m_timelineNode = target && duration > 0.0f ? QByteArray(target->getAttr("id")) : QByteArray();
		m_timeline->setRange(0, qRound(duration * 1000.0f));
		m_timeline->setValue(0);
		m_tracks->SetPlayhead(0);
		m_play->hide();
		m_timelineBar->setVisible(!m_timelineNode.isEmpty() && !m_view->interact);
	}

	void UpdateCanvasTimeline()
	{
		const QSignalBlocker timelineSignal(m_timeline);
		if (!m_timelineInput.isEmpty())
		{
			m_play->hide();
			m_timeline->setRange(0, 1000);
			m_timeline->setValue(m_previewInputs.value(m_timelineInput));
			m_tracks->SetPlayhead(m_timeline->value());
			m_timeline->setToolTip(tr("Scrub %1 from 0% to 100%").arg(QString::fromUtf8(m_timelineInput)));
			m_timelineBar->setVisible(!m_trackScroll->isHidden());
			return;
		}
		m_timeline->setToolTip(tr("Scrub the animation playhead"));
		const Cry::GameUI::SCanvasPlaybackInfo info = m_view->Playback();
		const bool playing = info.state == Cry::GameUI::ECanvasPlaybackState::Playing;
		const QSignalBlocker playSignal(m_play);
		m_play->setVisible(true);
		m_play->setChecked(playing);
		m_play->setText(playing ? tr("Pause") : tr("Play"));
		m_timeline->setRange(0, qRound(info.duration * 1000.0f));
		if (!m_timeline->isSliderDown())
		{
			m_timeline->setValue(qRound(info.time * 1000.0f));
			m_tracks->SetPlayhead(m_timeline->value());
		}
		m_timelineBar->setVisible(info.duration > 0.0f);
	}

	void PickProperty(int row)
	{
		const QString name = m_properties->item(row, 0)->data(Qt::UserRole).toString();
		if (name == "curve")
		{
			const XmlNodeRef node = NodeAt(m_document, m_selection);
			if (node && node->isTag("Key") && !IsLocked(m_selection))
				EditCurve(node);
			return;
		}
		if (const auto* property = VectorProperty(name.toLatin1()))
		{
			EditComponents(*property);
			return;
		}
		if (name == "contract")
		{
			const QString path = QFileDialog::getOpenFileName(this, tr("Select a project contract"), AssetFilePath(""), tr("Game UI contract (*.xml)"));
			if (path.isEmpty())
				return;
			const QString relative = QDir(AssetFilePath("")).relativeFilePath(path);
			if (relative.startsWith("../") || QDir::isAbsolutePath(relative))
			{
				m_status->setText(tr("Choose a contract in the project's asset folder."));
				return;
			}
			EditProperty("contract", relative.toUtf8(), false);
			return;
		}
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
			if (!node)
				return;
			if (name == "bind" || name == "input")
			{
				PickBinding(node, name == "input");
				return;
			}
			else if (name == "action")
			{
				QMenu actions(this);
				if (ICryGameUI* ui = GetGameUI())
					ui->VisitActions([](const char* action, const char* description, void* context)
					{
						auto* menu = static_cast<QMenu*>(context);
						auto* entry = menu->addAction(QString::fromUtf8(action));
						entry->setToolTip(QString::fromUtf8(description));
					}, &actions);
				if (actions.isEmpty())
					return;
				actions.setToolTipsVisible(true);
				if (const QAction* action = actions.exec(QCursor::pos()))
					value = action->text();
				else
					return;
			}
			else if (name == "focusUp" || name == "focusDown" || name == "focusLeft" || name == "focusRight")
			{
				QStringList options;
				std::function<void(const XmlNodeRef&)> addTargets = [&](const XmlNodeRef& candidate)
				{
					const auto* control = UI::FindControl(*candidate);
					const char* id = candidate->getAttr("id");
					if (control && *id && candidate != node &&
					    control->type != UI::EElementType::Panel && control->type != UI::EElementType::Label &&
					    control->type != UI::EElementType::Image && control->type != UI::EElementType::ProgressBar &&
					    !candidate->isTag("ContextMenu"))
						options.push_back(QString::fromUtf8(id));
					for (int i = 0; i < candidate->getChildCount(); ++i)
						addTargets(candidate->getChild(i));
				};
				addTargets(m_document);
				if (options.isEmpty())
					return;
				bool accepted = false;
				value = QInputDialog::getItem(this, tr("Choose focus target"), tr("Control"), options, 0, false, &accepted);
				if (!accepted)
					return;
			}
			else if (name == "font")
			{
				const QString project = QString::fromUtf8(PathUtil::GetGameProjectAssetsPath().c_str());
				const QString file = QFileDialog::getOpenFileName(this, tr("Select UI font"), project, tr("Font files (*.ttf *.otf)"));
				if (file.isEmpty())
					return;
				value = QDir(project).relativeFilePath(file);
				if (value.startsWith("../") || QDir::isAbsolutePath(value))
				{
					m_status->setText(tr("Select a font in the project assets folder."));
					return;
				}
			}
			else if (name == "style")
			{
				const XmlNodeRef styles = gEnv->pSystem->LoadXmlFromFile(m_document->getAttr("styles"));
				if (!styles)
					return;
				QStringList options;
				for (int i = 0; i < styles->getChildCount(); ++i)
					options.push_back(QString::fromUtf8(styles->getChild(i)->getAttr("id")));
				bool accepted = false;
				value = QInputDialog::getItem(this, tr("Select style"), tr("Style"), options, 0, false, &accepted);
				if (!accepted)
					return;
			}
			else
			{
				if (name != "styles" && name != "source" && name != "rowTemplate" && name != "cellTemplate" && name != "previewBackdrop")
					return;
				const char* type = name == "previewBackdrop" ? CanvasType : name == "styles" ? StyleType
					: (node->isTag("Image") || node->isTag("Span")) ? "Texture" : WidgetType;
				const CAsset* asset = CAssetBrowserDialog::OpenSingleAssetForTypes({ type });
				if (!asset || !asset->GetFilesCount())
					return;
				value = QString::fromUtf8(asset->GetFile(0));
			}
		}
		m_properties->item(row, 1)->setText(value);
	}

	void PickBinding(const XmlNodeRef& node, bool animationInput)
	{
		const auto* control = UI::FindControl(*node);
		ICryGameUI* ui = GetGameUI();
		if ((!animationInput && !control) || !ui || IsLocked(m_selection))
			return;
		const char* attribute = animationInput ? "input" : "bind";
		struct SChoices
		{
			UI::EBindingType type;
			QStringList labels;
			QByteArrayList names;
		};
		SChoices choices{ animationInput ? UI::EBindingType::Number : UI::ControlBindingType(control->type, node->isTag("SpinBox")) };
		ui->VisitBindings([](const UI::SBindingDescriptor& field, void* context)
		{
			auto& options = *static_cast<SChoices*>(context);
			if (options.type != field.type)
				return;
			options.names.push_back(QByteArray(field.name));
			const QString name = QString::fromUtf8(field.name);
			options.labels.push_back(*field.description ? QString("%1  ·  %2").arg(name, QString::fromUtf8(field.description)) : name);
		}, &choices);
		if (choices.labels.isEmpty())
		{
			m_status->setText(tr("The project has no registered fields of this type."));
			return;
		}
		bool accepted = false;
		const QString field = QInputDialog::getItem(this, tr("Choose C++ binding"), tr("Project field"), choices.labels,
			qMax(0, choices.names.indexOf(QByteArray(node->getAttr(attribute)))), false, &accepted);
		if (!accepted)
			return;
		const int index = choices.labels.indexOf(field);
		if (index < 0)
			return;
		const XmlNodeRef edited = m_document->clone();
		const XmlNodeRef target = NodeAt(edited, m_selection);
		target->setAttr(attribute, choices.names[index].constData());
		if (!animationInput)
			target->setAttr("bindType", choices.type == UI::EBindingType::Number ? "number"
				: choices.type == UI::EBindingType::Toggle ? "toggle" : "text");
		Commit(edited, m_selection, "Assign C++ Game UI binding");
	}

	static bool IsApplicableOverride(const QByteArray& name)
	{
		const QByteArrayList properties{ "text", "checkedText", "color", "textColor", "hoverColor", "pressedColor",
			"focusedColor", "borderColor", "checkedColor", "disabledColor", "fontSize", "letterSpacing", "textAlign",
			"tooltip", "action", "disabled", "value", "checked" };
		return properties.contains(name);
	}

	void ApplyWidgetOverride(const QByteArray& property)
	{
		const XmlNodeRef entry = NodeAt(m_document, m_selection);
		ICryGameUI* ui = GetGameUI();
		if (!ui || !m_valid || !entry || m_selection.isEmpty() || IsLocked(m_selection) || !entry->isTag("Override")
		    || !entry->haveAttr(property.constData()) || !IsApplicableOverride(property))
			return;
		const XmlNodeRef instance = NodeAt(m_document, m_selection.mid(0, m_selection.size() - 1));
		const string path = instance->getAttr("source");
		CAsset* asset = CAssetManager::GetInstance()->FindAssetForFile(path.c_str());
		if (!asset || !asset->IsWritable() || asset->IsModified())
		{
			m_status->setText(tr("The source widget needs to be writable with saved changes."));
			return;
		}
		const XmlNodeRef original = gEnv->pSystem->LoadXmlFromFile(path.c_str());
		const QByteArray id(entry->getAttr("target"));
		TNodePath target;
		if (!original || id.isEmpty() || !FindPath(original, [&id](const XmlNodeRef& node) { return id == node->getAttr("id"); }, target))
			return;
		const XmlNodeRef updated = original->clone();
		const XmlNodeRef node = NodeAt(updated, target);
		node->setAttr(property.constData(), entry->getAttr(property.constData()));
		UI::SAssetDiagnostic diagnostic;
		if (!ui->ValidateAsset(updated, path.c_str(), diagnostic) || !SaveDocument(updated, path))
		{
			m_status->setText(tr("Could not apply the value to the source widget. %1").arg(QString::fromUtf8(diagnostic.message.c_str())));
			return;
		}
		const XmlNodeRef edited = m_document->clone();
		NodeAt(edited, m_selection)->delAttr(property.constData());
		const CUndo undo("Apply Game UI widget override");
		CUndo::Record(new CWidgetPropertyUndo(path, original, updated));
		CUndo::Record(new CDocumentUndo(*this, m_document, edited, m_selection, "Apply Game UI widget override"));
		SetDocument(edited, m_selection);
	}

	XmlNodeRef m_document;
	string m_saved;
	TNodePath m_selection;
	QString m_sourceFile;
	QString m_treeFilter;
	QByteArray m_diagnosticNode;
	QSet<QByteArray> m_lockedNodes;
	QSet<QByteArray> m_collapsedHierarchy;
	QHash<QByteArray, UI::ENodeVisibility> m_previewVisibility;
	std::optional<QHash<QByteArray, UI::ENodeVisibility>> m_visibilityBeforeIsolation;
	uint32 m_visibilityRevision = 0;
	const CryIcon m_eyeOpen{ "icons:General/Visibility_True.ico" };
	const CryIcon m_eyeClosed{ "icons:General/Visibility_False.ico" };
	const CryIcon m_lockOpen{ "icons:General/Lock_False_Tinted.ico" };
	const CryIcon m_lockClosed{ "icons:General/Lock_True_Tinted.ico" };
	std::optional<Vec4> m_safeArea;
	bool m_snapToGrid = true;
	QByteArray m_locale;
	QByteArray m_previewTheme;
	QByteArray m_shownGroup;
	QByteArray m_timelineNode;
	QByteArray m_timelineClip;
	QByteArray m_timelineInput;
	QHash<QByteArray, int> m_previewInputs;
	QPoint m_pan;
	std::vector<STransform> m_transform;
	std::vector<QRectF> m_snapTargets;
	QRectF m_movingBounds;
	float m_snapGap = 0.0f;
	Cry::GameUI::CanvasId m_transformCanvas = 0;
	int m_moveKeyTime = -1;
	const UI::SCanvasResizeHandle* m_resizeHandle = nullptr;
	int m_marginDrag = -1;
	EAnchorDrag m_anchorDrag = EAnchorDrag::None;
	Cry::GameUI::SElementAnchorGeometry m_anchorGeometry;
	Vec2 m_previewSize = Vec2(ZERO);
	QFileSystemWatcher m_watch;
	uint64 m_session = 0;
	bool m_valid = false;
	bool m_overlay = false;
	bool m_snapToElements = true;
	bool m_selectedTimeline = false;
	bool m_autoKey = false;
	CAuthoringView* m_view = nullptr;
	CLayoutTree* m_layers = nullptr;
	QComboBox* m_groups = nullptr;
	QTabBar* m_propertyPages = nullptr;
	QSlider* m_timeline = nullptr;
	QWidget* m_timelineBar = nullptr;
	QScrollArea* m_trackScroll = nullptr;
	CAnimationTracks* m_tracks = nullptr;
	QPushButton* m_play = nullptr;
	QTableWidget* m_properties = nullptr;
	QPointer<CCanvasDebugPane> m_liveInspector;
	QString m_propertyFilter;
	QLabel* m_selectedNode = nullptr;
	QCheckBox* m_hiddenAtStart = nullptr;
	CCanvasComboBox* m_controlState = nullptr;
	QPushButton* m_widgetOverrides = nullptr;
	QLabel* m_previewReadout = nullptr;
	QLabel* m_status = nullptr;
};
}

REGISTER_ASSET_TYPE(CCanvasAssetType)
REGISTER_ASSET_TYPE(CWidgetAssetType)
REGISTER_ASSET_TYPE(CStyleAssetType)
REGISTER_VIEWPANE_FACTORY(CCanvasAssetEditor, EditorName, "Tools", false)
