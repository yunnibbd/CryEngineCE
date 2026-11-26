#include "CanvasAsset.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <utility>

namespace Cry::GameUI
{
namespace
{
constexpr size_t MaxLegacyElements = 256;
constexpr size_t MaxTreeElements = 4096;

struct SCompileContext
{
	const TLoadDocument& load;
	const TAssetExists& exists;
	const TResolveAsset& resolve;
	SAssetDiagnostic& diagnostic;
	std::vector<string> files;

	string Resolve(const char* path) const
	{
		return resolve && *path ? resolve(path) : string(path);
	}

	bool Fail(const XmlNodeRef& node, const char* property, const char* message)
	{
		if (!diagnostic.message.empty())
			return false;
		diagnostic.path = files.back();
		diagnostic.property = property;
		diagnostic.message = message;
		if (node)
		{
			const char* id = node->getAttr("id");
			diagnostic.node = *id ? id : node->getTag();
			diagnostic.line = node->getLine();
		}
		return false;
	}
};

bool ReadColor(const XmlNodeRef& node, const char* name, uint32& color)
{
	const char* value = nullptr;
	if (!node->getAttr(name, &value))
		return true;

	const size_t length = std::strlen(value);
	if ((length != 7 && length != 9) || value[0] != '#')
		return false;

	uint32 rgb = 0;
	for (const char* p = value + 1; *p; ++p)
	{
		uint32 digit;
		if (*p >= '0' && *p <= '9')
			digit = *p - '0';
		else if (*p >= 'a' && *p <= 'f')
			digit = 10 + *p - 'a';
		else if (*p >= 'A' && *p <= 'F')
			digit = 10 + *p - 'A';
		else
			return false;
		rgb = rgb * 16 + digit;
	}
	const uint32 alpha = length == 9 ? rgb & 0xffu : 255u;
	if (length == 9)
		rgb >>= 8;
	const uint32 red = (rgb >> 16) * alpha / 255u;
	const uint32 green = ((rgb >> 8) & 0xffu) * alpha / 255u;
	const uint32 blue = (rgb & 0xffu) * alpha / 255u;
	color = (alpha << 24) | (red << 16) | (green << 8) | blue;
	return true;
}

bool IsPositiveSize(const Vec2& size)
{
	return size.IsValid() && size.x >= 1.0f && size.y >= 1.0f;
}

bool HasExtension(const char* path, const char* extension)
{
	const char* from = path ? std::strrchr(path, '.') : nullptr;
	return from && stricmp(from, extension) == 0;
}

bool ReadNumber(const XmlNodeRef& node, const char* name, float& value, float minimum, float maximum)
{
	return (!node->haveAttr(name) || node->getAttr(name, value))
	       && std::isfinite(value) && value >= minimum && value <= maximum;
}

bool ReadRectangle(const XmlNodeRef& node, const Vec2& limit, Vec2& position, Vec2& size)
{
	return node->getAttr("position", position) && position.IsValid() && position.x >= 0 && position.y >= 0
	       && node->getAttr("size", size) && IsPositiveSize(size)
	       && position.x + size.x <= limit.x && position.y + size.y <= limit.y;
}

bool ReadVector(const XmlNodeRef& node, const char* name, Vec2& value, float minimum, float maximum)
{
	return (!node->haveAttr(name) || node->getAttr(name, value)) && value.IsValid()
	       && value.x >= minimum && value.y >= minimum && value.x <= maximum && value.y <= maximum;
}

bool ReadInsets(const XmlNodeRef& node, const char* name, Vec4& value)
{
	const char* text = nullptr;
	if (!node->getAttr(name, &text))
		return true;
	float parts[4];
	for (int i = 0; i < 4; ++i)
	{
		char* end = nullptr;
		parts[i] = std::strtof(text, &end);
		if (end == text || !std::isfinite(parts[i]) || parts[i] < 0 || parts[i] > 8192)
			return false;
		while (std::isspace(static_cast<unsigned char>(*end)))
			++end;
		if (*end != (i == 3 ? '\0' : ','))
			return false;
		text = end + 1;
	}
	value = Vec4(parts[0], parts[1], parts[2], parts[3]);
	return true;
}

bool ReadLayout(const XmlNodeRef& node, SLayout& layout)
{
	const char* mode = node->getAttr("layout");
	if (*mode && std::strcmp(mode, "absolute") != 0)
	{
		if (std::strcmp(mode, "horizontal") == 0) layout.mode = ELayout::Horizontal;
		else if (std::strcmp(mode, "vertical") == 0) layout.mode = ELayout::Vertical;
		else if (std::strcmp(mode, "grid") == 0) layout.mode = ELayout::Grid;
		else if (std::strcmp(mode, "overlay") == 0) layout.mode = ELayout::Overlay;
		else if (std::strcmp(mode, "scroll") == 0) layout.mode = ELayout::Scroll;
		else return false;
	}
	return (!node->haveAttr("clip") || node->getAttr("clip", layout.clip))
	       && (!node->haveAttr("columns") || node->getAttr("columns", layout.columns))
	       && layout.columns >= 1 && layout.columns <= 64
	       && ReadNumber(node, "gap", layout.gap, 0.0f, 8192.0f)
	       && ReadInsets(node, "padding", layout.padding);
}

bool ReadSlot(const XmlNodeRef& node, SElement& element)
{
	return ReadVector(node, "position", element.position, -8192.0f, 8192.0f)
	       && ReadVector(node, "size", element.size, 0.0f, 8192.0f)
	       && ReadVector(node, "anchorMin", element.anchorMin, 0.0f, 1.0f)
	       && ReadVector(node, "anchorMax", element.anchorMax, 0.0f, 1.0f)
	       && element.anchorMin.x <= element.anchorMax.x && element.anchorMin.y <= element.anchorMax.y
	       && ReadVector(node, "pivot", element.pivot, 0.0f, 1.0f)
	       && ReadVector(node, "minSize", element.minimum, 0.0f, 8192.0f)
	       && ReadVector(node, "maxSize", element.maximum, 0.0f, 65536.0f)
	       && element.minimum.x <= element.maximum.x && element.minimum.y <= element.maximum.y
	       && ReadNumber(node, "flex", element.flex, 0.0f, 1024.0f);
}

bool ReadAppearance(const XmlNodeRef& node, SElement& element)
{
	if (node->haveAttr("color"))
	{
		if (!ReadColor(node, "color", element.color))
			return false;
		element.hoverColor = element.pressedColor = element.checkedColor = element.color;
	}
	return ReadColor(node, "textColor", element.textColor)
	       && ReadColor(node, "hoverColor", element.hoverColor)
	       && ReadColor(node, "pressedColor", element.pressedColor)
	       && ReadColor(node, "checkedColor", element.checkedColor)
	       && ReadColor(node, "focusedColor", element.focusedColor)
	       && ReadColor(node, "disabledColor", element.disabledColor)
	       && ReadNumber(node, "fontSize", element.fontSize, 6.0f, 96.0f)
	       && ReadNumber(node, "rowHeight", element.rowHeight, 6.0f, 8192.0f)
	       && ReadNumber(node, "fadeIn", element.fadeIn, 0.0f, 10.0f);
}

bool ReadValues(const XmlNodeRef& node, SElement& element)
{
	if (node->haveAttr("text"))
		element.text = node->getAttr("text");
	if (node->haveAttr("checkedText"))
		element.checkedText = node->getAttr("checkedText");
	if (node->haveAttr("action"))
		element.action = node->getAttr("action");
	return element.text.size() <= MaxTextBytes && element.checkedText.size() <= MaxTextBytes
	       && element.action.size() <= 96 && ReadNumber(node, "value", element.value, 0.0f, 1.0f)
	       && ReadNumber(node, "step", element.step, 0.0f, 1.0f)
	       && (!node->haveAttr("disabled") || node->getAttr("disabled", element.disabled))
	       && (!node->haveAttr("checked") || node->getAttr("checked", element.startsChecked));
}

bool ReadChoices(const XmlNodeRef& node, SElement& element)
{
	const int count = node->getChildCount();
	if (count < 1 || count > 32)
		return false;
	for (int i = 0; i < count; ++i)
	{
		const XmlNodeRef choice = node->getChild(i);
		if (!choice->isTag("Choice"))
			continue;
		const string id = choice->getAttr("id");
		const string text = choice->getAttr("text");
		if (id.empty() || id.size() > 64 || text.size() > MaxTextBytes || choice->getChildCount()
		    || std::any_of(element.choices.begin(), element.choices.end(), [&id](const auto& value) { return value.first == id; }))
			return false;
		element.choices.emplace_back(id, text);
	}
	return !element.choices.empty();
}

bool ReadTrack(const XmlNodeRef& node, SElement& element)
{
	SAnimationTrack track;
	const char* property = node->getAttr("property");
	const char* easing = node->getAttr("easing");
	if (std::strcmp(property, "color") == 0) track.property = ETrackProperty::Color;
	else if (std::strcmp(property, "offset") == 0) track.property = ETrackProperty::Offset;
	else if (std::strcmp(property, "scale") == 0) track.property = ETrackProperty::Scale;
	else if (std::strcmp(property, "opacity") != 0) return false;

	if (std::strcmp(easing, "easeIn") == 0) track.easing = EEasing::EaseIn;
	else if (std::strcmp(easing, "easeOut") == 0) track.easing = EEasing::EaseOut;
	else if (std::strcmp(easing, "smooth") == 0) track.easing = EEasing::Smooth;
	else if (*easing && std::strcmp(easing, "linear") != 0) return false;
	if (std::any_of(element.tracks.begin(), element.tracks.end(),
		[&track](const SAnimationTrack& other) { return other.property == track.property; }))
		return false;
	if (node->getChildCount() < 2 || node->getChildCount() > 64)
		return false;
	float previous = -1.0f;
	for (int i = 0; i < node->getChildCount(); ++i)
	{
		const XmlNodeRef key = node->getChild(i);
		SAnimationKey frame;
		if (!key->isTag("Key") || key->getChildCount() || !key->haveAttr("time") || !key->haveAttr("value") ||
		    !ReadNumber(key, "time", frame.time, 0.0f, 60.0f) || frame.time <= previous)
			return false;
		if (track.property == ETrackProperty::Color)
		{
			uint32 color = 0;
			if (!ReadColor(key, "value", color))
				return false;
			frame.value = Vec4(static_cast<float>(color & 0xffu), static_cast<float>((color >> 8) & 0xffu),
				static_cast<float>((color >> 16) & 0xffu), static_cast<float>(color >> 24));
		}
		else if (track.property == ETrackProperty::Offset)
		{
			Vec2 offset(ZERO);
			if (!ReadVector(key, "value", offset, -8192.0f, 8192.0f))
				return false;
			frame.value.x = offset.x;
			frame.value.y = offset.y;
		}
		else
		{
			const bool scale = track.property == ETrackProperty::Scale;
			if (!ReadNumber(key, "value", frame.value.x, scale ? 0.01f : 0.0f, scale ? 8.0f : 1.0f))
				return false;
		}
		previous = frame.time;
		track.keys.push_back(frame);
	}
	element.animationDuration = std::max(element.animationDuration, previous);
	element.tracks.push_back(std::move(track));
	return true;
}

bool ReadTranslation(const XmlNodeRef& node, SElement& element)
{
	const string locale = node->getAttr("locale");
	const string text = node->getAttr("text");
	if (locale.empty() || locale.size() > 24 || text.size() > MaxTextBytes || node->getChildCount())
		return false;
	if (std::any_of(element.translations.begin(), element.translations.end(),
		[&locale](const auto& value) { return value.first.CompareNoCase(locale.c_str()) == 0; }))
		return false;
	element.translations.emplace_back(locale, text);
	return true;
}

XmlNodeRef FindStyle(const XmlNodeRef& styles, const char* name)
{
	for (int i = 0; styles && i < styles->getChildCount(); ++i)
	{
		const XmlNodeRef style = styles->getChild(i);
		if (style->isTag("Style") && std::strcmp(style->getAttr("id"), name) == 0)
			return style;
	}
	return {};
}

bool ResolveStyle(const XmlNodeRef& node, const XmlNodeRef& styles, SElement& item,
                  std::vector<const IXmlNode*>& chain, SCompileContext& context)
{
	if (chain.size() >= 64 || std::find(chain.begin(), chain.end(), static_cast<IXmlNode*>(node)) != chain.end())
		return context.Fail(node, "extends", "Style inheritance cycle");
	const char* name = node->getAttr("extends");
	if (*name)
	{
		const XmlNodeRef base = FindStyle(styles, name);
		if (!base)
			return context.Fail(node, "extends", "Base style was not found");
		chain.push_back(node);
		const bool applied = ResolveStyle(base, styles, item, chain, context);
		chain.pop_back();
		if (!applied)
			return false;
	}
	return ReadAppearance(node, item) || context.Fail(node, "appearance", "Invalid style appearance");
}

bool CheckStyles(const XmlNodeRef& document, SCompileContext& context)
{
	if (!document || !document->isTag("Styles"))
		return context.Fail(document, "styles", "Expected a Styles document");
	for (int i = 0; i < document->getChildCount(); ++i)
	{
		const XmlNodeRef style = document->getChild(i);
		const char* name = style->getAttr("id");
		if (!style->isTag("Style") || !*name || style->getChildCount())
			return context.Fail(style, "id", "Expected a named Style");
		if (FindStyle(document, name) != style)
			return context.Fail(style, "id", "Duplicate style ID");
		std::vector<const IXmlNode*> chain;
		SElement item;
		if (!ResolveStyle(style, document, item, chain, context))
			return false;
	}
	return true;
}

bool ReadElement(const XmlNodeRef& node, const XmlNodeRef& styles, const SCanvasDefinition& definition, SElement& element,
                 SCompileContext& context)
{
	if (node->isTag("Panel"))
		element.type = EElementType::Panel;
	else if (node->isTag("Label"))
		element.type = EElementType::Label;
	else if (node->isTag("Button"))
		element.type = EElementType::Button;
	else if (node->isTag("ToggleButton"))
		element.type = EElementType::ToggleButton;
	else if (node->isTag("ProgressBar"))
		element.type = EElementType::ProgressBar;
	else if (node->isTag("TextField"))
		element.type = EElementType::TextField;
	else if (node->isTag("List"))
		element.type = EElementType::List;
	else if (definition.version == 2 && node->isTag("Slider"))
		element.type = EElementType::Slider;
	else if (definition.version == 2 && node->isTag("Dropdown"))
		element.type = EElementType::Dropdown;
	else if (definition.version == 2 && node->isTag("Tabs"))
		element.type = EElementType::Tabs;
	else if (definition.version == 2 && node->isTag("Scrollbar"))
		element.type = EElementType::Scrollbar;
	else if (definition.version == 2 && node->isTag("Image"))
		element.type = EElementType::Image;
	else
		return context.Fail(node, "tag", "Unknown UI node type");

	if (definition.version == 1 && (node->getChildCount() != 0
	    || !ReadRectangle(node, definition.size, element.position, element.size)))
		return context.Fail(node, "position/size", "Legacy rectangle must fit within the canvas");
	if (definition.version == 2)
	{
		const bool choices = element.type == EElementType::Dropdown || element.type == EElementType::Tabs;
		if (!ReadSlot(node, element) || !ReadLayout(node, element.layout))
			return context.Fail(node, "layout", "Invalid layout, slot or anchor");
		if (choices && !ReadChoices(node, element))
			return context.Fail(node, "Choice", "A selector needs unique, named choices");
		for (int i = 0; i < node->getChildCount(); ++i)
		{
			const XmlNodeRef property = node->getChild(i);
			if (property->isTag("Track"))
			{
				if (!ReadTrack(property, element))
					return context.Fail(node, "Track", "Invalid animation property, easing or keyframe");
			}
			else if (property->isTag("Translation"))
			{
				if (!ReadTranslation(property, element))
					return context.Fail(node, "Translation", "Invalid or duplicate locale");
			}
			else if (element.type != EElementType::Panel && !(choices && property->isTag("Choice")))
				return context.Fail(node, "children", "This node cannot contain UI elements");
		}
		if (node->haveAttr("animateOnShow") && (!node->getAttr("animateOnShow", element.animateOnShow) || element.tracks.empty()))
			return context.Fail(node, "animateOnShow", "An animation needs at least one property track");
		element.binding = node->getAttr("bind");
		const char* bindingType = node->getAttr("bindType");
		const EBindingType type = BindingType(element.type);
		const char* expected = type == EBindingType::Number ? "number" : type == EBindingType::Toggle ? "toggle" : "text";
		if (element.binding.size() > 96 || (element.binding.empty() != !*bindingType)
		    || (*bindingType && std::strcmp(bindingType, expected) != 0))
			return context.Fail(node, "bindType", "Binding declaration must match the control's value type");
		if (element.type == EElementType::Image)
		{
			element.source = context.Resolve(node->getAttr("source"));
			if (element.source.empty() || (context.exists && !context.exists(element.source.c_str())))
				return context.Fail(node, "source", "Image asset was not found");
			if (!ReadInsets(node, "slice", element.slice))
				return context.Fail(node, "slice", "Invalid image margins");
		}
		if (element.type == EElementType::Scrollbar)
			element.target = node->getAttr("target");
	}

	element.id = node->getAttr("id");
	element.group = node->getAttr("group");
	node->getAttr("hidden", element.startsHidden);
	if (element.id.size() > 64 || element.group.size() > 64)
		return context.Fail(node, "id/group", "ID or group exceeds 64 bytes");
	if (element.id.empty() && (definition.version == 2
	    || (element.type != EElementType::Panel && element.type != EElementType::Label)))
		return context.Fail(node, "id", "A stable node ID is required");
	if (const char* style = node->getAttr("style"); *style)
	{
		const XmlNodeRef found = FindStyle(styles, style);
		if (!found)
			return context.Fail(node, "style", "Referenced style was not found");
		std::vector<const IXmlNode*> chain;
		if (!ResolveStyle(found, styles, element, chain, context))
			return false;
	}
	if (!ReadAppearance(node, element))
		return context.Fail(node, "appearance", "Invalid color, font size, row height or fade duration");
	return ReadValues(node, element) || context.Fail(node, "value", "Invalid text, value or action");
}

bool AddElement(SCanvasDefinition& definition, SElement&& element)
{
	if (definition.elements.size() >= (definition.version == 1 ? MaxLegacyElements : MaxTreeElements))
		return false;
	if (!element.id.empty() && std::any_of(definition.elements.begin(), definition.elements.end(),
	    [&element](const SElement& other) { return other.id == element.id; }))
		return false;
	if (!element.binding.empty() && std::any_of(definition.elements.begin(), definition.elements.end(),
	    [&element](const SElement& other) { return other.binding == element.binding; }))
		return false;
	if (!element.subtreeEnd)
		element.subtreeEnd = static_cast<int>(definition.elements.size()) + 1;
	definition.elements.push_back(std::move(element));
	return true;
}

bool CompileCanvas(const XmlNodeRef& root, SCanvasDefinition& definition, int depth, SCompileContext& context);

bool LoadWidget(const XmlNodeRef& node, const char* attribute, int depth, SCompileContext& context, SCanvasDefinition& widget)
{
	const char* source = node->getAttr(attribute);
	if (!HasExtension(source, ".uiwidget"))
		return context.Fail(node, attribute, "Expected a .uiwidget source");
	const string resolvedSource = context.Resolve(source);
	for (const string& path : context.files)
		if (path.CompareNoCase(resolvedSource.c_str()) == 0)
			return context.Fail(node, attribute, "Widget reference cycle");
	const XmlNodeRef imported = context.load ? context.load(resolvedSource.c_str()) : XmlNodeRef();
	if (!imported)
		return context.Fail(node, attribute, "Widget asset was not found");
	context.files.push_back(resolvedSource);
	const bool compiled = CompileCanvas(imported, widget, depth + 1, context);
	context.files.pop_back();
	return compiled;
}

bool ReadInstance(const XmlNodeRef& node, SCanvasDefinition& definition, int depth, int parent, SCompileContext& context)
{
	const string id = node->getAttr("id");
	if (id.empty() || id.size() > 64)
		return context.Fail(node, "id", "A widget instance needs a valid ID");

	SCanvasDefinition component;
	if (!LoadWidget(node, "source", depth, context, component))
		return false;
	if (definition.version == 1 && component.version != 1)
		return context.Fail(node, "source", "A v1 canvas needs a v1 widget");
	SElement slot;
	if (definition.version == 1 ? !ReadRectangle(node, definition.size, slot.position, slot.size) : !ReadSlot(node, slot))
		return context.Fail(node, "size", "Invalid widget rectangle");
	for (int i = 0; i < node->getChildCount(); ++i)
	{
		const XmlNodeRef property = node->getChild(i);
		if (!property->isTag("Override"))
			return context.Fail(property, "tag", "Expected an Override");
		const char* target = property->getAttr("target");
		const auto found = std::find_if(component.elements.begin(), component.elements.end(),
			[target](const SElement& element) { return element.id == target; });
		if (!*target || found == component.elements.end() || !ReadAppearance(property, *found) || !ReadValues(property, *found))
			return context.Fail(property, "target", "Invalid widget override or unknown target ID");
	}

	const Vec2 scale(slot.size.x / component.size.x, slot.size.y / component.size.y);
	const char* group = node->getAttr("group");
	bool hidden = false;
	node->getAttr("hidden", hidden);
	const int wrapper = static_cast<int>(definition.elements.size());
	if (definition.version == 2)
	{
		slot.parent = parent;
		slot.id = id;
		slot.group = group;
		slot.startsHidden = hidden;
		slot.layout = component.layout;
		slot.color = 0;
		slot.subtreeEnd = wrapper + 1 + static_cast<int>(component.elements.size());
		if (slot.size.IsZero() && slot.anchorMin == slot.anchorMax && slot.flex == 0.0f)
			slot.size = component.size;
		if (!AddElement(definition, std::move(slot)))
			return context.Fail(node, "id", "Duplicate widget ID or canvas node limit exceeded");
	}
	for (SElement& child : component.elements)
	{
		if (definition.version == 1)
		{
			child.position = slot.position + Vec2(child.position.x * scale.x, child.position.y * scale.y);
			child.size = Vec2(child.size.x * scale.x, child.size.y * scale.y);
			child.fontSize *= std::min(scale.x, scale.y);
			child.rowHeight *= scale.y;
			child.subtreeEnd = 0;
			if (*group)
				child.group = group;
			child.startsHidden |= hidden;
		}
		else
		{
			if (component.version == 1)
			{
				child.anchorMin = Vec2(child.position.x / component.size.x, child.position.y / component.size.y);
				child.anchorMax = child.anchorMin + Vec2(child.size.x / component.size.x, child.size.y / component.size.y);
				child.position = child.size = Vec2(ZERO);
			}
			child.parent = child.parent < 0 ? wrapper : child.parent + wrapper + 1;
			child.subtreeEnd += wrapper + 1;
		}
		if (!child.id.empty())
			child.id = id + "." + child.id;
		if (!child.binding.empty())
			child.binding = id + "." + child.binding;
		if (!child.target.empty())
			child.target = id + "." + child.target;
		if (!AddElement(definition, std::move(child)))
			return context.Fail(node, "id", "Duplicate imported node or binding ID, or canvas node limit exceeded");
	}
	return true;
}

bool ReadChildren(const XmlNodeRef& root, const XmlNodeRef& styles, SCanvasDefinition& definition,
                  int depth, int parent, SCompileContext& context)
{
	if (depth >= 32)
		return context.Fail(root, "children", "Layout tree is deeper than 32 nodes");
	for (int i = 0; i < root->getChildCount(); ++i)
	{
		const XmlNodeRef child = root->getChild(i);
		if (parent >= 0 && (child->isTag("Track") || child->isTag("Translation")))
			continue;
		if (child->isTag("Instance"))
		{
			if (!ReadInstance(child, definition, depth, parent, context))
				return false;
			continue;
		}
		SElement element;
		element.parent = parent;
		const int index = static_cast<int>(definition.elements.size());
		if (!ReadElement(child, styles, definition, element, context))
			return false;
		if (definition.version == 2 && element.type == EElementType::List && *child->getAttr("rowTemplate"))
		{
			auto row = std::make_shared<SCanvasDefinition>();
			if (!LoadWidget(child, "rowTemplate", depth, context, *row))
				return false;
			bool hasLabel = false;
			if (row->elements.size() > 64)
				return context.Fail(child, "rowTemplate", "A virtual row can contain at most 64 visual nodes");
			for (const SElement& node : row->elements)
			{
				if (node.type != EElementType::Panel && node.type != EElementType::Image && node.type != EElementType::Label)
					return context.Fail(child, "rowTemplate", "Row templates contain panels, images and labels");
				hasLabel |= node.type == EElementType::Label && (node.binding == "row.text" || (row->version == 1 && node.id == "text"));
			}
			if (!hasLabel)
				return context.Fail(child, "rowTemplate", "A row template needs a Label bound to row.text");
			element.rowTemplate = std::move(row);
		}
		if (!AddElement(definition, std::move(element)))
			return context.Fail(child, "id/bind", "Duplicate node or binding ID, or canvas node limit exceeded");
		if (child->isTag("Panel") && child->getChildCount() && !ReadChildren(child, styles, definition, depth + 1, index, context))
			return false;
		definition.elements[index].subtreeEnd = static_cast<int>(definition.elements.size());
	}
	return true;
}

bool CompileCanvas(const XmlNodeRef& root, SCanvasDefinition& definition, int depth, SCompileContext& context)
{
	if (depth >= 32 || !root || !root->isTag("Canvas") || !root->getAttr("version", definition.version)
	    || (definition.version != 1 && definition.version != 2)
	    || !root->getAttr("size", definition.size) || !IsPositiveSize(definition.size)
	    || definition.size.x > 8192.0f || definition.size.y > 8192.0f
	    || !ReadColor(root, "backdrop", definition.backdrop))
		return context.Fail(root, "version/size", "Expected a v1 or v2 Canvas with a valid design size and backdrop");

	const int count = root->getChildCount();
	if (count < 0 || count > (definition.version == 1 ? MaxLegacyElements : MaxTreeElements))
		return context.Fail(root, "children", "Canvas node limit exceeded");
	if (definition.version == 2)
	{
		const char* scale = root->getAttr("scale");
		if (std::strcmp(scale, "expand") == 0) definition.scaleMode = EScaleMode::Expand;
		else if (std::strcmp(scale, "pixel") == 0) definition.scaleMode = EScaleMode::Pixel;
		else if (*scale && std::strcmp(scale, "fit") != 0) return context.Fail(root, "scale", "Unknown canvas scaling mode");
		if (!ReadLayout(root, definition.layout) || !ReadInsets(root, "safeArea", definition.safeArea))
			return context.Fail(root, "layout/safeArea", "Invalid root layout or safe area");
		if (definition.layout.mode == ELayout::Scroll)
			return context.Fail(root, "layout", "Scroll layout requires a Panel with a viewport size");
		definition.font = context.Resolve(root->getAttr("font"));
		if (!definition.font.empty() &&
		    ((!HasExtension(definition.font.c_str(), ".ttf") && !HasExtension(definition.font.c_str(), ".otf"))
		     || (context.exists && !context.exists(definition.font.c_str()))))
			return context.Fail(root, "font", "Font asset was not found or has an unsupported extension");
	}
	else if (depth >= 8)
		return context.Fail(root, "source", "Legacy template nesting exceeds eight levels");

	XmlNodeRef styles;
	if (const char* file = root->getAttr("styles"); *file)
	{
		if (!HasExtension(file, ".uistyle"))
			return context.Fail(root, "styles", "Expected a .uistyle file");
		const string resolvedFile = context.Resolve(file);
		styles = context.load ? context.load(resolvedFile.c_str()) : XmlNodeRef();
		if (!styles || !styles->isTag("Styles"))
			return context.Fail(root, "styles", "Style sheet was not found or is invalid");
		if (definition.version == 2)
		{
			context.files.push_back(resolvedFile);
			const bool valid = CheckStyles(styles, context);
			context.files.pop_back();
			if (!valid)
				return false;
		}
	}
	definition.elements.reserve(count);
	if (!ReadChildren(root, styles, definition, depth, -1, context))
		return false;
	for (const SElement& element : definition.elements)
	{
		if (element.type != EElementType::Scrollbar)
			continue;
		const auto target = std::find_if(definition.elements.begin(), definition.elements.end(),
			[&element](const SElement& candidate) { return candidate.id == element.target; });
		if (element.target.empty() || target == definition.elements.end()
		    || (target->type != EElementType::List && target->layout.mode != ELayout::Scroll))
			return context.Fail(root, element.id.c_str(), "Scrollbar target must refer to a list or scroll container");
	}
	return true;
}
}

bool CompileCanvasDefinition(const XmlNodeRef& document, const char* path, const TLoadDocument& load,
                             const TAssetExists& exists, SCanvasDefinition& definition, SAssetDiagnostic& diagnostic,
                             const TResolveAsset& resolve)
{
	diagnostic = {};
	SCompileContext context{ load, exists, resolve, diagnostic, { path ? path : "" } };
	SCanvasDefinition compiled;
	if (!CompileCanvas(document, compiled, 0, context))
		return false;
	definition = std::move(compiled);
	return true;
}

bool ValidateStyleSheet(const XmlNodeRef& document, const char* path, SAssetDiagnostic& diagnostic)
{
	diagnostic = {};
	const TLoadDocument load;
	const TAssetExists exists;
	const TResolveAsset resolve;
	SCompileContext context{ load, exists, resolve, diagnostic, { path ? path : "" } };
	return CheckStyles(document, context);
}

EBindingType BindingType(EElementType type)
{
	switch (type)
	{
	case EElementType::ToggleButton: return EBindingType::Toggle;
	case EElementType::ProgressBar:
	case EElementType::Slider:
	case EElementType::Scrollbar: return EBindingType::Number;
	default: return EBindingType::Text;
	}
}

}
