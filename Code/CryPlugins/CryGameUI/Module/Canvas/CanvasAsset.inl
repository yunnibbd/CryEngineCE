#include "CanvasAsset.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iterator>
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

bool HasExtension(const char* path, const char* extension)
{
	const char* from = path ? std::strrchr(path, '.') : nullptr;
	return from && stricmp(from, extension) == 0;
}

template<typename T>
bool ReadNumber(const XmlNodeRef& node, const char* name, T& value, float minimum, float maximum)
{
	const char* text = nullptr;
	return node->getAttr(name, &text) ? ParsePropertyNumber(text, value, minimum, maximum)
	                                 : value >= minimum && value <= maximum;
}

template<typename T>
bool ReadNumber(const XmlNodeRef& node, const SNumericProperty& property, T& value)
{
	return ReadNumber(node, property.name, value, property.minimum, property.maximum);
}

bool ReadOptionalColor(const XmlNodeRef& node, const char* name, std::optional<uint32>& color)
{
	if (!node->haveAttr(name))
		return true;
	uint32 value = 0;
	if (!ReadColor(node, name, value))
		return false;
	color = value;
	return true;
}

template<size_t N>
bool ReadComponents(std::string_view text, float (&parts)[N], float minimum, float maximum)
{
	for (size_t i = 0; i < N; ++i)
	{
		const size_t comma = text.find(',');
		if ((comma == text.npos) != (i + 1 == N) || !ParsePropertyNumber(text.substr(0, comma), parts[i], minimum, maximum))
			return false;
		if (comma != text.npos)
			text.remove_prefix(comma + 1);
	}
	return true;
}

bool ReadVector(const XmlNodeRef& node, const char* name, Vec2& value, float minimum, float maximum)
{
	const char* text = nullptr;
	if (!node->getAttr(name, &text))
		return value.x >= minimum && value.y >= minimum && value.x <= maximum && value.y <= maximum;
	float parts[2];
	if (!ReadComponents(text, parts, minimum, maximum))
		return false;
	value = Vec2(parts[0], parts[1]);
	return true;
}

bool ReadRectangle(const XmlNodeRef& node, const Vec2& limit, Vec2& position, Vec2& size)
{
	return node->haveAttr("position") && ReadVector(node, "position", position, 0, 8192)
	       && node->haveAttr("size") && ReadVector(node, "size", size, 1, 8192)
	       && position.x + size.x <= limit.x && position.y + size.y <= limit.y;
}

bool ReadVector(const XmlNodeRef& node, const char* name, Vec4& value, float minimum, float maximum)
{
	const char* text = nullptr;
	if (!node->getAttr(name, &text))
		return true;
	float parts[4];
	if (!ReadComponents(text, parts, minimum, maximum))
		return false;
	value = Vec4(parts[0], parts[1], parts[2], parts[3]);
	return true;
}

bool ReadInsets(const XmlNodeRef& node, const char* name, Vec4& value)
{
	return ReadVector(node, name, value, 0, 8192);
}

bool ReadLayout(const XmlNodeRef& node, SLayout& layout)
{
	return ReadOption(*node, "layout", LayoutOptions, layout.mode)
	       && ReadVector(node, "referenceSize", layout.referenceSize, 1.0f, 8192.0f)
	       && (!node->haveAttr("clip") || node->getAttr("clip", layout.clip))
	       && ReadNumber(node, NumericProperty::Columns, layout.columns)
	       && ReadNumber(node, NumericProperty::Gap, layout.gap)
	       && ReadInsets(node, "padding", layout.padding);
}

bool ReadGridPair(const XmlNodeRef& node, const char* name, Vec2i& field, int minimum, int maxX, int maxY)
{
	if (!node->haveAttr(name))
		return true;
	Vec2 value(ZERO);
	if (!ReadVector(node, name, value, float(minimum), float(std::max(maxX, maxY)))
	    || value.x > maxX || value.y > maxY || std::floor(value.x) != value.x || std::floor(value.y) != value.y)
		return false;
	field = Vec2i(int(value.x), int(value.y));
	return true;
}

bool ReadSlot(const XmlNodeRef& node, SElement& element)
{
	if (node->haveAttr(AspectRatioProperty.name) && !ReadNumber(node, AspectRatioProperty, element.aspectRatio))
		return false;
	return ReadVector(node, "position", element.position, -8192.0f, 8192.0f)
	       && ReadVector(node, "size", element.size, 0.0f, 8192.0f)
	       && ReadVector(node, "anchorMin", element.anchorMin, 0.0f, 1.0f)
	       && ReadVector(node, "anchorMax", element.anchorMax, 0.0f, 1.0f)
	       && element.anchorMin.x <= element.anchorMax.x && element.anchorMin.y <= element.anchorMax.y
	       && ReadVector(node, "pivot", element.pivot, 0.0f, 1.0f)
	       && ReadVector(node, "minSize", element.minimum, 0.0f, 8192.0f)
	       && ReadVector(node, "maxSize", element.maximum, 0.0f, 65536.0f)
	       && element.minimum.x <= element.maximum.x && element.minimum.y <= element.maximum.y
	       && (!element.aspectRatio ||
	           std::max(element.minimum.x, element.minimum.y * element.aspectRatio)
	               <= std::min(element.maximum.x, element.maximum.y * element.aspectRatio))
	       && ReadInsets(node, "margin", element.margin)
	       && ReadGridPair(node, "gridCell", element.gridCell, 0, MaxGridColumns - 1, MaxGridRow)
	       && ReadGridPair(node, "gridSpan", element.gridSpan, 1, MaxGridColumns, MaxGridColumns)
	       && ReadOption(*node, "slotAlignX", SlotAlignmentOptions, element.slotAlignX)
	       && ReadOption(*node, "slotAlignY", SlotAlignmentOptions, element.slotAlignY)
	       && ReadNumber(node, NumericProperty::Flex, element.flex);
}

bool ReadNodeVisibility(const XmlNodeRef& node, SElement& element, SCompileContext& context)
{
	if (!ReadOption(*node, "visibility", VisibilityOptions, element.visibility))
		return context.Fail(node, "visibility", "Expected visible, hidden or collapsed");
	if (!ReadOption(*node, "hitTest", HitTestOptions, element.hitTest))
		return context.Fail(node, "hitTest", "Expected selfAndChildren, childrenOnly or none");
	return true;
}

bool ReadAppearance(const XmlNodeRef& node, SElement& element)
{
	if (node->haveAttr("color"))
	{
		if (!ReadColor(node, "color", element.color))
			return false;
		element.hoverColor = element.pressedColor = element.checkedColor = element.color;
	}
	if (const char* blend = node->getAttr("blend"); *blend)
	{
		if (std::strcmp(blend, "normal") == 0) element.blend = EUIBlendMode::NormalPremultiplied;
		else if (std::strcmp(blend, "add") == 0) element.blend = EUIBlendMode::Add;
		else if (std::strcmp(blend, "multiply") == 0) element.blend = EUIBlendMode::Multiply;
		else if (std::strcmp(blend, "screen") == 0) element.blend = EUIBlendMode::Screen;
		else return false;
	}
	if (const char* align = node->getAttr("textAlign"); *align)
	{
		if (std::strcmp(align, "left") == 0) element.textAlignment = ETextAlignment::Left;
		else if (std::strcmp(align, "center") == 0) element.textAlignment = ETextAlignment::Center;
		else if (std::strcmp(align, "right") == 0) element.textAlignment = ETextAlignment::Right;
		else if (std::strcmp(align, "auto") == 0) element.textAlignment = ETextAlignment::Automatic;
		else return false;
	}
	if (const char* mask = node->getAttr("mask"); *mask)
	{
		if (std::strcmp(mask, "rounded") == 0) element.mask = EMaskShape::Rounded;
		else if (std::strcmp(mask, "soft") == 0) element.mask = EMaskShape::Soft;
		else if (std::strcmp(mask, "none") == 0) element.mask = EMaskShape::None;
		else return false;
	}
	if (node->haveAttr("focusStroke"))
	{
		bool enabled;
		if (!node->getAttr("focusStroke", enabled))
			return false;
		element.focusStroke = enabled;
	}
	return ReadColor(node, "textColor", element.textColor)
	       && ReadOptionalColor(node, "hoverTextColor", element.hoverTextColor)
	       && ReadOptionalColor(node, "pressedTextColor", element.pressedTextColor)
	       && ReadOptionalColor(node, "focusedTextColor", element.focusedTextColor)
	       && ReadOptionalColor(node, "checkedTextColor", element.checkedTextColor)
	       && (!node->haveAttr("textAlignTop") || node->getAttr("textAlignTop", element.textAlignTop))
	       && (!node->haveAttr("choiceStepper") || node->getAttr("choiceStepper", element.choiceStepper))
	       && (!node->haveAttr("selectFirst") || node->getAttr("selectFirst", element.selectFirst))
	       && ReadColor(node, "hoverColor", element.hoverColor)
	       && ReadColor(node, "pressedColor", element.pressedColor)
	       && ReadColor(node, "checkedColor", element.checkedColor)
	       && ReadColor(node, "focusedColor", element.focusedColor)
	       && ReadColor(node, "disabledColor", element.disabledColor)
	       && ReadColor(node, "borderColor", element.borderColor)
	       && ReadNumber(node, NumericProperty::FontSize, element.fontSize)
	       && ReadNumber(node, NumericProperty::LetterSpacing, element.letterSpacing)
	       && ReadNumber(node, NumericProperty::StateDuration, element.stateDuration)
	       && ReadNumber(node, NumericProperty::ValueScale, element.valueScale)
	       && ReadNumber(node, NumericProperty::ValueOffset, element.valueOffset)
	       && ReadNumber(node, NumericProperty::BackgroundSlant, element.backgroundSlant)
	       && (!node->haveAttr("rotation") || ((element.type == EElementType::Panel || element.type == EElementType::Image)
	           && ReadNumber(node, NumericProperty::Rotation, element.rotation)))
	       && ReadNumber(node, NumericProperty::MaskRadius, element.maskRadius)
	       && ReadInsets(node, "maskFeather", element.maskFeather)
	       && ReadNumber(node, NumericProperty::RowHeight, element.rowHeight)
	       && ReadNumber(node, NumericProperty::FadeIn, element.fadeIn)
	       && ReadNumber(node, NumericProperty::FadeOut, element.fadeOut);
}

bool ReadValues(const XmlNodeRef& node, SElement& element)
{
	if (node->haveAttr("text"))
		element.text = node->getAttr("text");
	if (node->haveAttr("checkedText"))
		element.checkedText = node->getAttr("checkedText");
	if (node->haveAttr("accessibleName"))
		element.accessibleName = node->getAttr("accessibleName");
	if (node->haveAttr("tooltip"))
		element.tooltip = node->getAttr("tooltip");
	if (node->haveAttr("action"))
		element.action = node->getAttr("action");
	if (node->haveAttr("stateSource"))
		element.stateSource = node->getAttr("stateSource");
	return element.text.size() <= (element.multiline ? MaxMultilineTextBytes : MaxTextBytes)
	       && element.checkedText.size() <= MaxTextBytes && element.accessibleName.size() <= MaxTextBytes
	       && element.tooltip.size() <= MaxTextBytes
	       && element.action.size() <= 96
	       && ReadNumber(node, "value", element.value, element.numberMin, element.numberMax)
	       && ReadNumber(node, "step", element.step, 0.0f, element.numberMax - element.numberMin)
	       && (!node->haveAttr("disabled") || node->getAttr("disabled", element.disabled))
	       && (!node->haveAttr("checked") || node->getAttr("checked", element.startsChecked));
}

bool ReadTranslation(const XmlNodeRef& node, TTranslations& translations, const char* attribute = "text")
{
	const string locale = node->getAttr("locale");
	const string text = node->getAttr(attribute);
	if (locale.empty() || locale.size() > 24 || text.size() > MaxTextBytes || node->getChildCount())
		return false;
	if (std::any_of(translations.begin(), translations.end(),
		[&locale](const auto& value) { return value.first.CompareNoCase(locale.c_str()) == 0; }))
		return false;
	translations.emplace_back(locale, text);
	return true;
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
		SChoice option{ choice->getAttr("id"), choice->getAttr("text") };
		if (option.id.empty() || option.id.size() > 64 || option.text.size() > MaxTextBytes
		    || std::any_of(element.choices.begin(), element.choices.end(), [&option](const auto& value) { return value.id == option.id; }))
			return false;
		for (int child = 0; child < choice->getChildCount(); ++child)
		{
			const XmlNodeRef translation = choice->getChild(child);
			if (!translation->isTag("Translation") || !ReadTranslation(translation, option.translations))
				return false;
		}
		element.choices.push_back(std::move(option));
	}
	return !element.choices.empty();
}

bool ReadComponentType(const XmlNodeRef& node, const char* attribute, string& type)
{
	type = node->getAttr(attribute);
	return type.size() <= 64 && std::all_of(type.begin(), type.end(), [](char c)
	{
		return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')
			|| c == '_' || c == '-' || c == '.';
	});
}

bool ReadTrack(const XmlNodeRef& node, SElement& element)
{
	SAnimationTrack track;
	track.animation = node->getAttr("animation");
	track.input = node->getAttr("input");
	if (track.animation.size() > 64 || track.input.size() > 96 || (!track.animation.empty() && !track.input.empty()))
		return false;
	const char* property = node->getAttr("property");
	const char* easing = node->getAttr("easing");
	if (std::strcmp(property, "color") == 0) track.property = ETrackProperty::Color;
	else if (std::strcmp(property, "offset") == 0) track.property = ETrackProperty::Offset;
	else if (std::strcmp(property, "scale") == 0) track.property = ETrackProperty::Scale;
	else if (std::strcmp(property, "rotation") == 0) track.property = ETrackProperty::Rotation;
	else if (std::strcmp(property, "scaleXY") == 0) track.property = ETrackProperty::ScaleXY;
	else if (std::strcmp(property, "opacity") != 0) return false;

	if (std::strcmp(easing, "easeIn") == 0) track.easing = EEasing::EaseIn;
	else if (std::strcmp(easing, "easeOut") == 0) track.easing = EEasing::EaseOut;
	else if (std::strcmp(easing, "smooth") == 0) track.easing = EEasing::Smooth;
	else if (*easing && std::strcmp(easing, "linear") != 0) return false;
	if (std::any_of(element.tracks.begin(), element.tracks.end(),
		[&track](const SAnimationTrack& other)
		{ return other.property == track.property && other.animation == track.animation && other.input == track.input; }))
		return false;
	if (node->getChildCount() < 2 || node->getChildCount() > 64)
		return false;
	float previous = -1.0f;
	for (int i = 0; i < node->getChildCount(); ++i)
	{
		const XmlNodeRef key = node->getChild(i);
		SAnimationKey frame;
		if (!key->isTag("Key") || key->getChildCount() || !key->haveAttr("time") || !key->haveAttr("value") ||
		    !ReadNumber(key, NumericProperty::AnimationTime, frame.time) || (!track.input.empty() && frame.time > 1.0f) || frame.time <= previous)
			return false;
		if (key->haveAttr("curve"))
		{
			Vec4 curve(ZERO);
			if (!ReadVector(key, "curve", curve, 0, 1) || curve.x > curve.z)
				return false;
			frame.curve = curve;
		}
		if (track.property == ETrackProperty::Color)
		{
			uint32 color = 0;
			if (!ReadColor(key, "value", color))
				return false;
			frame.value = Vec4(static_cast<float>(color & 0xffu), static_cast<float>((color >> 8) & 0xffu),
				static_cast<float>((color >> 16) & 0xffu), static_cast<float>(color >> 24));
		}
		else if (track.property == ETrackProperty::Offset || track.property == ETrackProperty::ScaleXY)
		{
			Vec2 offset(ZERO);
			const bool scale = track.property == ETrackProperty::ScaleXY;
			if (!ReadVector(key, "value", offset, scale ? 0.01f : -8192.0f, scale ? 8.0f : 8192.0f))
				return false;
			frame.value.x = offset.x;
			frame.value.y = offset.y;
		}
		else if (track.property == ETrackProperty::Rotation)
		{
			if (!ReadNumber(key, "value", frame.value.x, -3600.0f, 3600.0f))
				return false;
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
	if (track.animation.empty() && track.input.empty())
		element.animationDuration = std::max(element.animationDuration, previous);
	element.tracks.push_back(std::move(track));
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

bool ReadThemeSpacing(const XmlNodeRef& node, SElement& element)
{
	return ReadInsets(node, "margin", element.margin)
	       && ReadInsets(node, "padding", element.layout.padding)
	       && ReadNumber(node, NumericProperty::Gap, element.layout.gap);
}

bool ReadCanvasFont(const XmlNodeRef& node, string& font, SCompileContext& context)
{
	font = context.Resolve(node->getAttr("font"));
	return font.empty() || ((HasExtension(font.c_str(), ".ttf") || HasExtension(font.c_str(), ".otf"))
	       && (!context.exists || context.exists(font.c_str())))
	       || context.Fail(node, "font", "Font asset was not found or has an unsupported extension");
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
	return (ReadAppearance(node, item) && ReadThemeSpacing(node, item))
	       || context.Fail(node, "appearance", "Invalid style appearance or spacing");
}

bool CheckStyles(const XmlNodeRef& document, SCompileContext& context)
{
	if (!document || !document->isTag("Styles"))
		return context.Fail(document, "styles", "Expected a Styles document");
	string font;
	if (!ReadCanvasFont(document, font, context))
		return false;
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

bool ValidateMask(const XmlNodeRef& node, const SElement& element, int version, SCompileContext& context)
{
	if (element.mask != EMaskShape::None && version != 2)
		return context.Fail(node, "mask", "Masks require a v2 canvas");
	if (element.mask == EMaskShape::Soft && element.type != EElementType::Panel)
		return context.Fail(node, "mask", "Soft masks require a Panel");
	if (element.mask == EMaskShape::Rounded && element.maskRadius <= 0.0f)
		return context.Fail(node, "maskRadius", "A rounded mask needs a positive radius");
	if (element.mask == EMaskShape::Soft && element.maskFeather == Vec4(ZERO))
		return context.Fail(node, "maskFeather", "A soft mask needs a positive edge distance");
	return true;
}

bool LoadWidget(const XmlNodeRef& node, const char* attribute, int depth, SCompileContext& context, SCanvasDefinition& widget);

bool ReadListTemplate(const XmlNodeRef& owner, const char* attribute, int depth, SCompileContext& context,
                      bool requireBoundLabel, std::shared_ptr<const SCanvasDefinition>& result)
{
	auto content = std::make_shared<SCanvasDefinition>();
	if (!LoadWidget(owner, attribute, depth, context, *content))
		return false;
	if (content->elements.empty() || content->elements.size() > 64)
		return context.Fail(owner, attribute, "A virtual item template needs 1 to 64 visual nodes");
	bool hasLabel = false;
	for (const SElement& node : content->elements)
	{
		if (!IsButtonControl(node.type) && node.type != EElementType::Panel && node.type != EElementType::Image && node.type != EElementType::Label)
			return context.Fail(owner, attribute, "Item templates contain panels, images, labels, buttons and toggles");
		if (node.mask != EMaskShape::None || node.playback != EAnimationPlayback::Once)
			return context.Fail(owner, attribute, "Place masks and looping animation on the surrounding canvas");
		hasLabel |= (node.type == EElementType::Label || node.type == EElementType::Button)
		         && (!node.binding.empty() || (content->version == 1 && node.id == "text"));
	}
	if (requireBoundLabel && !hasLabel)
		return context.Fail(owner, attribute, "A row template needs a label or button bound to a row field");
	result = std::move(content);
	return true;
}

bool ReadTableColumn(const XmlNodeRef& node, SElement& element, int depth, SCompileContext& context)
{
	STableColumn column;
	column.field = node->getAttr("field");
	column.text = node->getAttr("text");
	if (column.field.empty() || column.field.size() > 48 || column.text.empty() || column.text.size() > MaxTextBytes
	    || element.tableColumns.size() == 16 || !ReadNumber(node, NumericProperty::Weight, column.weight)
	    || std::any_of(element.tableColumns.begin(), element.tableColumns.end(),
	                   [&column](const STableColumn& other) { return column.field == other.field; }))
		return context.Fail(node, "field/text/weight", "Use a unique field, title and positive column weight");
	if (node->haveAttr("cellTemplate") && !ReadListTemplate(node, "cellTemplate", depth, context, false, column.cellTemplate))
		return false;
	element.tableColumns.push_back(std::move(column));
	return true;
}

bool ReadElement(const XmlNodeRef& node, const XmlNodeRef& styles, const SCanvasDefinition& definition, SElement& element,
                 int depth, SCompileContext& context)
{
	const SControlDescriptor* descriptor = FindControl(*node);
	if (!descriptor || definition.version < descriptor->minimumVersion)
		return context.Fail(node, "tag", "Unknown UI node type");
	element.type = descriptor->type;
	if (node->isTag("TileView"))
		element.listPresentation = EListPresentation::Tiles;
	else if (node->isTag("TreeView"))
		element.listPresentation = EListPresentation::Tree;

	if (definition.version == 1 && (node->getChildCount() != 0
	    || !ReadRectangle(node, definition.size, element.position, element.size)))
		return context.Fail(node, "position/size", "Legacy rectangle must fit within the canvas");
	if (definition.version == 2)
	{
		if (node->isTag("ScaleBox"))
			element.layout.mode = ELayout::ScaleToFit;
		const bool choices = element.type == EElementType::Dropdown || element.type == EElementType::Tabs;
		element.multiline = node->isTag("MultiLineTextField");
		element.contentSlot = node->isTag("Slot");
		if (node->haveAttr("slotAccepts") && (!element.contentSlot || !ReadComponentType(node, "slotAccepts", element.slotAccepts)))
			return context.Fail(node, "slotAccepts", "A slot content type must be an identifier on a Slot");
		element.retainer = node->isTag("Retainer");
		if (node->haveAttr("refreshFrames"))
		{
			int frames = 0;
			if (!element.retainer || !ReadNumber(node, NumericProperty::RefreshFrames, frames))
				return context.Fail(node, "refreshFrames", "Expected a retainer refresh interval between 0 and 120 frames");
			element.refreshFrames = static_cast<uint32>(frames);
		}
		if (node->isTag("BackgroundBlur"))
		{
			element.blurRadius = 12.0f;
			if (!ReadNumber(node, NumericProperty::BlurRadius, element.blurRadius))
				return context.Fail(node, "blurRadius", "Expected a blur radius between 0 and 64 layout units");
		}
		else if (node->haveAttr("blurRadius"))
			return context.Fail(node, "blurRadius", "Blur radius is a BackgroundBlur property");
		element.numeric = node->isTag("SpinBox");
		element.range = node->isTag("RangeSlider");
		element.keySelector = node->isTag("KeySelector");
		element.searchable = node->isTag("SearchDropdown");
		element.contextOnly = node->isTag("ContextMenu");
		element.contextMenu = node->getAttr("contextMenu");
		if (element.numeric)
		{
			if (!ReadNumber(node, NumericProperty::NumberMin, element.numberMin)
			    || !ReadNumber(node, NumericProperty::NumberMax, element.numberMax)
			    || element.numberMin >= element.numberMax)
				return context.Fail(node, "numberMin/numberMax", "Invalid numeric entry range");
			element.value = element.numberMin;
			element.step = std::min(1.0f, element.numberMax - element.numberMin);
		}
		if (node->isTag("RadioButton"))
		{
			element.radioGroup = node->getAttr("radioGroup");
			if (element.radioGroup.empty() || element.radioGroup.size() > 64)
				return context.Fail(node, "radioGroup", "A radio button needs a group ID");
		}
		if (!ReadSlot(node, element) || !ReadLayout(node, element.layout))
			return context.Fail(node, "layout", "Invalid layout, slot or anchor");
		if (element.layout.mode == ELayout::Contents && !node->isTag("Panel"))
			return context.Fail(node, "layout", "Only a Panel can group its children in the parent's layout");
		if (node->haveAttr("fitContent")
		    && (!node->getAttr("fitContent", element.fitContent)
		        || (element.type != EElementType::Label && element.type != EElementType::Button
		            && element.type != EElementType::ToggleButton)))
			return context.Fail(node, "fitContent", "Text fitting is supported by labels and buttons");
		if (element.type == EElementType::List)
		{
			element.dropAction = node->getAttr("dropAction");
			element.rowHeightField = node->getAttr("rowHeightField");
			if (element.rowHeightField.size() > 48 || (node->haveAttr("multiSelect") && !node->getAttr("multiSelect", element.multiSelect)))
				return context.Fail(node, "rowHeightField/multiSelect", "Invalid list height field or selection mode");
		}
		if (choices && !ReadChoices(node, element))
			return context.Fail(node, "Choice", "A selector needs unique, named choices");
		for (int i = 0; i < node->getChildCount(); ++i)
		{
			const XmlNodeRef property = node->getChild(i);
			if (property->isTag("Track"))
			{
				if (!ReadTrack(property, element))
					return context.Fail(node, "Track", "Invalid animation property, easing, keyframe or numeric input");
			}
			else if (property->isTag("Translation"))
			{
				if (!ReadTranslation(property, element.translations)
				    || (property->haveAttr("tooltip") && !ReadTranslation(property, element.tooltipTranslations, "tooltip"))
				    || (property->haveAttr("checkedText") && !ReadTranslation(property, element.checkedTranslations, "checkedText")))
					return context.Fail(node, "Translation", "Invalid or duplicate locale");
			}
			else if (node->isTag("RichText") && property->isTag("Span"))
			{
				STextSpan span;
				span.text = property->getAttr("text");
				if (const char* source = property->getAttr("source"); *source)
				{
					span.source = context.Resolve(source);
					if (span.source.empty() || (context.exists && !context.exists(span.source.c_str())))
						return context.Fail(property, "source", "Inline image asset was not found");
				}
				if (element.spans.size() >= 128 || span.text.size() > MaxTextBytes || (span.source.empty() == span.text.empty())
				    || !ReadVector(property, "size", span.imageSize, 1.0f, 8192.0f)
				    || (property->haveAttr("fontSize") && !ReadNumber(property, NumericProperty::FontSize, span.fontSize))
				    || !ReadOptionalColor(property, "textColor", span.color))
					return context.Fail(property, "Span", "A span needs either styled text or an inline image");
				element.spans.push_back(std::move(span));
			}
			else if (node->isTag("Table") && property->isTag("Column"))
			{
				if (!ReadTableColumn(property, element, depth, context))
					return false;
			}
			else if (!CanHostVisualChildren(element.type) && !(choices && property->isTag("Choice")))
				return context.Fail(node, "children", "This node cannot contain UI elements");
		}
		if (node->isTag("Table") && (element.tableColumns.empty() || node->haveAttr("rowTemplate")))
			return context.Fail(node, "Column", "Tables require columns and use their fields for row content");
		if (node->haveAttr("animateOnShow") && (!node->getAttr("animateOnShow", element.animateOnShow)
		                                     || (element.animateOnShow && element.animationDuration <= 0.0f)))
			return context.Fail(node, "animateOnShow", "An automatic animation needs at least one unnamed track");
		const char* interaction[] = { "hoverAnimation", "pressedAnimation", "focusedAnimation", "disabledAnimation" };
		for (size_t i = 0; i < std::size(interaction); ++i)
		{
			auto& clip = element.interactionAnimations[i];
			clip.name = node->getAttr(interaction[i]);
			if (clip.name.empty())
				continue;
			for (const auto& track : element.tracks)
				if (track.animation == clip.name)
					clip.duration = std::max(clip.duration, track.keys.back().time);
			if (clip.duration <= 0.0f)
				return context.Fail(node, interaction[i], "Choose a named animation with tracks on this control");
		}
		if (const char* playback = node->getAttr("playback"); *playback)
		{
			if (std::strcmp(playback, "loop") == 0) element.playback = EAnimationPlayback::Loop;
			else if (std::strcmp(playback, "pingPong") == 0) element.playback = EAnimationPlayback::PingPong;
			else if (std::strcmp(playback, "once") != 0)
				return context.Fail(node, "playback", "Expected once, loop or pingPong");
			if (element.tracks.empty())
				return context.Fail(node, "playback", "Playback requires an animation track");
		}
		element.binding = node->getAttr("bind");
		const char* bindingType = node->getAttr("bindType");
		const EBindingType type = BindingType(element);
		const char* expected = BindingTypeName(type);
		if (element.binding.size() > 96 || (element.binding.empty() != !*bindingType)
		    || (*bindingType && std::strcmp(bindingType, expected) != 0))
			return context.Fail(node, "bindType", "Binding declaration must match the control's value type");
		if (!ReadOption(*node, "bindingMode", BindingModeOptions, element.bindingMode)
		    || !ReadNumber(node, NumericProperty::BindingScale, element.bindingScale)
		    || !ReadNumber(node, NumericProperty::BindingOffset, element.bindingOffset)
		    || ((node->haveAttr("bindingScale") || node->haveAttr("bindingOffset"))
		        && (element.binding.empty() || type != EBindingType::Number)))
			return context.Fail(node, "bindingMode/bindingScale/bindingOffset", "Invalid binding mode or numeric conversion");
		element.visibilitySource = node->getAttr("visibilitySource");
		element.visibilityValue = node->getAttr("visibilityValue");
		if (element.visibilitySource.empty() != element.visibilityValue.empty())
			return context.Fail(node, "visibilitySource/visibilityValue", "Specify both the choice control and the choice ID");
		if (!ReadNumber(node, NumericProperty::TabIndex, element.tabIndex))
			return context.Fail(node, "tabIndex", "Choose -1 or a non-negative tab order");
		element.focusLinks = { node->getAttr("focusUp"), node->getAttr("focusDown"),
		                       node->getAttr("focusLeft"), node->getAttr("focusRight") };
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
	element.assetPath = context.files.back();
	element.styleId = node->getAttr("style");
	element.group = node->getAttr("group");
	node->getAttr("hidden", element.startsHidden);
	if (!ReadNodeVisibility(node, element, context))
		return false;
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
		return context.Fail(node, "appearance", "Invalid visual style, typography, blend, mask or animation duration");
	if (definition.version == 2 && !ReadThemeSpacing(node, element))
		return context.Fail(node, "margin/padding/gap", "Invalid control spacing");
	if (!ValidateMask(node, element, definition.version, context))
		return false;
	if (element.range && (!ReadNumber(node, NumericProperty::UpperValue, element.upperValue) || element.valueScale != 0.0f
	                      || !ReadValues(node, element) || element.value > element.upperValue))
		return context.Fail(node, "value/upperValue", "Range endpoints must satisfy 0 <= value <= upperValue <= 1");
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

void QualifyWidgetElement(SElement& element, const string& id)
{
	for (string* name : { &element.id, &element.binding, &element.target, &element.stateSource,
	                      &element.visibilitySource, &element.contextMenu, &element.radioGroup })
		if (!name->empty())
			*name = id + "." + *name;
	for (string& target : element.focusLinks)
		if (!target.empty())
			target = id + "." + target;
}

bool FillWidgetSlot(const XmlNodeRef& property, int depth, SCompileContext& context, SCanvasDefinition& component)
{
	const char* slot = property->getAttr("slot");
	const auto target = std::find_if(component.elements.begin(), component.elements.end(),
		[slot](const SElement& element) { return element.contentSlot && element.id == slot; });
	if (!*slot || target == component.elements.end())
		return context.Fail(property, "slot", "The widget does not contain this slot");
	const int parent = static_cast<int>(target - component.elements.begin());
	if (target->subtreeEnd != parent + 1)
		return context.Fail(property, "slot", "A slot can be filled once");
	SCanvasDefinition content;
	if (!LoadWidget(property, "source", depth, context, content))
		return false;
	if (content.version != 2)
		return context.Fail(property, "source", "Slot content requires a v2 widget");
	if (!target->slotAccepts.empty() && target->slotAccepts != content.widgetType)
		return context.Fail(property, "source", string().Format("This slot requires a widget of type %s", target->slotAccepts.c_str()).c_str());
	const int insertion = parent + 1;
	const int count = static_cast<int>(content.elements.size());
	const string prefix = target->id;
	for (int ancestor = parent; ancestor >= 0; ancestor = component.elements[ancestor].parent)
		component.elements[ancestor].subtreeEnd += count;
	for (int i = insertion; i < static_cast<int>(component.elements.size()); ++i)
	{
		SElement& element = component.elements[i];
		if (element.parent >= insertion)
			element.parent += count;
		element.subtreeEnd += count;
	}
	for (SElement& element : content.elements)
	{
		QualifyWidgetElement(element, prefix);
		element.parent = element.parent < 0 ? parent : element.parent + insertion;
		element.subtreeEnd += insertion;
	}
	component.elements.insert(component.elements.begin() + insertion,
		std::make_move_iterator(content.elements.begin()), std::make_move_iterator(content.elements.end()));
	return true;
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
	if (!ReadNodeVisibility(node, slot, context))
		return false;
	for (int i = 0; i < node->getChildCount(); ++i)
	{
		XmlNodeRef property = node->getChild(i);
		if (definition.version == 2 && property->isTag("Fill"))
		{
			if (!FillWidgetSlot(property, depth, context, component))
				return false;
			continue;
		}
		if (definition.version == 2 && property->isTag("Parameter"))
		{
			const char* name = property->getAttr("id");
			const auto parameter = std::find_if(component.parameters.begin(), component.parameters.end(),
				[name](const SCanvasDefinition::SParameter& exposed) { return exposed.id == name; });
			if (parameter == component.parameters.end() || !property->haveAttr("value"))
				return context.Fail(property, "id/value", "Expected an exposed widget parameter and value");
			const string value = property->getAttr("value");
			property = property->clone();
			property->delAttr("value");
			property->setAttr("target", parameter->target.c_str());
			property->setAttr(parameter->property.c_str(), value.c_str());
		}
		else if (!property->isTag("Override"))
			return context.Fail(property, "tag", "Expected an Override, Parameter or Fill");
		const char* target = property->getAttr("target");
		const auto found = std::find_if(component.elements.begin(), component.elements.end(),
			[target](const SElement& element) { return element.id == target; });
		if (!*target || found == component.elements.end() || !ReadAppearance(property, *found) || !ReadValues(property, *found))
			return context.Fail(property, "target", "Invalid widget override or unknown target ID");
		if (!ValidateMask(property, *found, component.version, context))
			return false;
		if (property->haveAttr("text"))
			found->translations.clear();
		if (property->haveAttr("tooltip"))
			found->tooltipTranslations.clear();
		if (property->haveAttr("checkedText"))
			found->checkedTranslations.clear();
		for (int j = 0; j < property->getChildCount(); ++j)
		{
			const XmlNodeRef translation = property->getChild(j);
			if (!translation->isTag("Translation") || !ReadTranslation(translation, found->translations)
			    || (translation->haveAttr("tooltip") && !ReadTranslation(translation, found->tooltipTranslations, "tooltip"))
			    || (translation->haveAttr("checkedText") && !ReadTranslation(translation, found->checkedTranslations, "checkedText")))
				return context.Fail(property, "Translation", "Invalid or duplicate locale in widget override");
		}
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
		slot.assetPath = context.files.back();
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
			if (slot.visibility == ENodeVisibility::Hidden || slot.visibility == ENodeVisibility::Collapsed)
				child.visibility = slot.visibility;
			if (slot.hitTest == ENodeHitTest::None)
				child.hitTest = ENodeHitTest::None;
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
		QualifyWidgetElement(child, id);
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
		if (parent < 0 && definition.version == 2 && (child->isTag("Parameter") || child->isTag("Cue")))
			continue;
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
		if (!ReadElement(child, styles, definition, element, depth, context))
			return false;
		if (definition.version == 2 && element.type == EElementType::List && *child->getAttr("rowTemplate")
		    && !ReadListTemplate(child, "rowTemplate", depth, context, true, element.rowTemplate))
			return false;
		if (!AddElement(definition, std::move(element)))
			return context.Fail(child, "id/bind", "Duplicate node or binding ID, or canvas node limit exceeded");
		if (child->isTag("Slot") && child->getChildCount())
			return context.Fail(child, "children", "Author slot content on a widget instance");
		if (CanHostVisualChildren(definition.elements[index].type) && child->getChildCount()
		    && !ReadChildren(child, styles, definition, depth + 1, index, context))
			return false;
		definition.elements[index].subtreeEnd = static_cast<int>(definition.elements.size());
	}
	return true;
}

bool ValidateContract(const XmlNodeRef& root, const SCanvasDefinition& definition, SCompileContext& context)
{
	const char* path = root->getAttr("contract");
	if (!*path)
		return true;
	const XmlNodeRef contract = HasExtension(path, ".xml") && context.load ? context.load(context.Resolve(path).c_str()) : XmlNodeRef();
	if (!contract || !contract->isTag("GameUIContract"))
		return context.Fail(root, "contract", "Expected an exported Game UI contract XML file");
	std::vector<std::pair<string, string>> bindings;
	std::vector<string> actions;
	for (int i = 0; i < contract->getChildCount(); ++i)
	{
		const XmlNodeRef field = contract->getChild(i);
		const string name = field->getAttr("name");
		if (name.empty() || name.size() > 96)
			return context.Fail(root, "contract", "Each field and action must have a stable name");
		if (field->isTag("Binding"))
		{
			const string type = field->getAttr("type");
			if ((type != "number" && type != "toggle" && type != "text")
			    || std::any_of(bindings.begin(), bindings.end(), [&name](const auto& value) { return value.first == name; }))
				return context.Fail(root, "contract", "Duplicate or invalid binding descriptor");
			bindings.emplace_back(name, type);
		}
		else if (field->isTag("Action") && std::find(actions.begin(), actions.end(), name) == actions.end())
			actions.push_back(name);
		else
			return context.Fail(root, "contract", "Expected a unique Binding or Action");
	}
	const auto hasBinding = [&bindings](const string& name, EBindingType type)
	{
		return name.empty() || std::any_of(bindings.begin(), bindings.end(), [&name, type](const auto& field)
		{ return field.first == name && field.second == BindingTypeName(type); });
	};
	for (const SElement& element : definition.elements)
	{
		if (!hasBinding(element.binding, BindingType(element)))
			return context.Fail(root, element.id.c_str(), "Binding field and type must be declared in the project contract");
		for (const auto* action : { &element.action, &element.dropAction })
			if (!action->empty() && std::find(actions.begin(), actions.end(), *action) == actions.end())
				return context.Fail(root, element.id.c_str(), "Action is missing from the project contract");
		for (const SAnimationTrack& track : element.tracks)
			if (!hasBinding(track.input, EBindingType::Number))
				return context.Fail(root, element.id.c_str(), "Animation input must be a numeric field in the project contract");
	}
	for (const SAnimationCue& cue : definition.cues)
		if (std::find(actions.begin(), actions.end(), cue.action) == actions.end())
			return context.Fail(root, "Cue", "Animation cue action is missing from the project contract");
	return true;
}

bool CompileCanvas(const XmlNodeRef& root, SCanvasDefinition& definition, int depth, SCompileContext& context)
{
	if (depth >= 32 || !root || !root->isTag("Canvas") || !root->getAttr("version", definition.version)
	    || (definition.version != 1 && definition.version != 2)
	    || !root->haveAttr("size") || !ReadVector(root, "size", definition.size, 1, 8192)
	    || !ReadColor(root, "backdrop", definition.backdrop))
		return context.Fail(root, "version/size", "Expected a v1 or v2 Canvas with a valid design size and backdrop");

	const int count = root->getChildCount();
	if (count < 0 || count > (definition.version == 1 ? MaxLegacyElements : MaxTreeElements))
		return context.Fail(root, "children", "Canvas node limit exceeded");
	if (definition.version == 2)
	{
		if (!ReadComponentType(root, "widgetType", definition.widgetType))
			return context.Fail(root, "widgetType", "A widget type must be an identifier");
		if (!ReadOption(*root, "scale", ScaleOptions, definition.scaleMode))
			return context.Fail(root, "scale", "Unknown canvas scaling mode");
		if (!ReadLayout(root, definition.layout) || definition.layout.mode == ELayout::Contents || !ReadInsets(root, "safeArea", definition.safeArea))
			return context.Fail(root, "layout/safeArea", "Invalid root layout or safe area");
		if (definition.layout.mode == ELayout::Scroll)
			return context.Fail(root, "layout", "Scroll layout requires a Panel with a viewport size");
		if (!ReadNumber(root, NumericProperty::TransitionDuration, definition.transitionDuration)
		    || !ReadVector(root, "transitionOffset", definition.transitionOffset, -8192.0f, 8192.0f))
			return context.Fail(root, "transitionDuration/transitionOffset", "Invalid page transition");
		if (!ReadNumber(root, NumericProperty::ScrimWidth, definition.pageScrim.width)
		    || !ReadColor(root, "scrimColor", definition.pageScrim.color))
			return context.Fail(root, "scrimWidth/scrimColor", "Expected a fractional width and a scrim color");
		definition.tooltipTarget = root->getAttr("tooltipTarget");
		definition.initialFocus = root->getAttr("initialFocus");
		definition.previewBackdrop = context.Resolve(root->getAttr("previewBackdrop"));
		if (!definition.previewBackdrop.empty()
		    && (!HasExtension(definition.previewBackdrop.c_str(), ".uicanvas")
		        || (context.exists && !context.exists(definition.previewBackdrop.c_str()))))
			return context.Fail(root, "previewBackdrop", "Preview backdrop must be an existing canvas");
		if (!ReadCanvasFont(root, definition.font, context))
			return false;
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
			const bool valid = CheckStyles(styles, context)
			                   && (!definition.font.empty() || ReadCanvasFont(styles, definition.font, context));
			context.files.pop_back();
			if (!valid)
				return false;
		}
	}
	definition.elements.reserve(count);
	if (!ReadChildren(root, styles, definition, depth, -1, context))
		return false;
	if (definition.version == 2)
	{
		definition.transitionInAnimation = root->getAttr("transitionInAnimation");
		definition.transitionOutAnimation = root->getAttr("transitionOutAnimation");
		for (const char* attribute : { "transitionInAnimation", "transitionOutAnimation" })
		{
			const char* name = root->getAttr(attribute);
			if (*name && std::none_of(definition.elements.begin(), definition.elements.end(), [name](const SElement& element)
			{
				return std::any_of(element.tracks.begin(), element.tracks.end(), [name](const SAnimationTrack& track)
				{ return track.animation == name && track.keys.back().time > 0.0f; });
			}))
				return context.Fail(root, attribute, "Choose a named animation with tracks on this page");
		}
		const char* properties[] = { "text", "checkedText", "tooltip", "accessibleName", "action", "value", "checked", "disabled",
		                             "color", "textColor", "fontSize" };
		for (int i = 0; i < count; ++i)
		{
			const XmlNodeRef node = root->getChild(i);
			if (node->isTag("Cue"))
			{
				SAnimationCue cue;
				cue.animation = node->getAttr("animation");
				cue.action = node->getAttr("action");
				float duration = 0.0f;
				for (const SElement& element : definition.elements)
					for (const SAnimationTrack& track : element.tracks)
						if (track.animation == cue.animation)
							duration = std::max(duration, track.keys.back().time);
				if (definition.cues.size() >= 128 || cue.animation.empty() || cue.action.empty()
				    || cue.action.size() > 128 || duration <= 0 || !node->haveAttr("time")
				    || !ReadNumber(node, "time", cue.time, 0.0f, duration))
					return context.Fail(node, "animation/time/action", "A cue needs a valid named clip, time and C++ action");
				definition.cues.push_back(std::move(cue));
				continue;
			}
			if (!node->isTag("Parameter"))
				continue;
			SCanvasDefinition::SParameter parameter{ node->getAttr("id"), node->getAttr("target"), node->getAttr("property") };
			if (parameter.id.empty() || parameter.id.size() > 64
			    || std::none_of(std::begin(properties), std::end(properties), [&parameter](const char* p) { return parameter.property == p; })
			    || std::none_of(definition.elements.begin(), definition.elements.end(), [&parameter](const SElement& e) { return e.id == parameter.target; })
			    || std::any_of(definition.parameters.begin(), definition.parameters.end(), [&parameter](const auto& p) { return p.id == parameter.id; }))
				return context.Fail(node, "id/target/property", "Invalid or duplicate exposed widget parameter");
			definition.parameters.push_back(std::move(parameter));
		}
		std::stable_sort(definition.cues.begin(), definition.cues.end(),
			[](const SAnimationCue& a, const SAnimationCue& b) { return a.time < b.time; });
		if (!ValidateContract(root, definition, context))
			return false;
	}
	if (!definition.tooltipTarget.empty() && std::none_of(definition.elements.begin(), definition.elements.end(),
		[&definition](const SElement& element) { return element.type == EElementType::Label && element.id == definition.tooltipTarget; }))
		return context.Fail(root, "tooltipTarget", "Tooltip target must be a Label in this canvas");
	if (!definition.initialFocus.empty() && std::none_of(definition.elements.begin(), definition.elements.end(),
		[&definition](const SElement& element) { return IsFocusable(element) && !element.disabled && element.id == definition.initialFocus; }))
		return context.Fail(root, "initialFocus", "Initial focus must refer to an enabled interactive node");
	for (SElement& element : definition.elements)
	{
		element.layoutParent = element.parent;
		if (element.parent >= 0 && definition.elements[element.parent].layout.mode == ELayout::Contents)
			element.layoutParent = definition.elements[element.parent].layoutParent;
		if (element.layout.mode == ELayout::Contents)
			definition.layoutGroups.push_back(static_cast<int>(&element - definition.elements.data()));
		const SLayout& parentLayout = element.layoutParent < 0 ? definition.layout : definition.elements[element.layoutParent].layout;
		if (parentLayout.mode == ELayout::Grid &&
		    (element.gridSpan.x > parentLayout.columns || element.gridCell.x > parentLayout.columns - element.gridSpan.x))
			return context.Fail(root, element.id.c_str(), "Grid cell and column span must fit within the parent's columns");
		for (SAnimationTrack& track : element.tracks)
		{
			if (track.input.empty())
				continue;
			auto& inputs = definition.animationInputs;
			const auto found = std::find(inputs.begin(), inputs.end(), track.input);
			track.inputIndex = static_cast<int>(found - inputs.begin());
			if (found != inputs.end())
				continue;
			if (std::any_of(definition.elements.begin(), definition.elements.end(),
				[&track](const SElement& candidate) { return candidate.binding == track.input; }))
				return context.Fail(root, element.id.c_str(), "An animation input needs its own binding name");
			inputs.push_back(track.input);
		}
		definition.measuresText |= element.fitContent;
		if (element.tabIndex >= 0 && IsFocusable(element))
			definition.tabOrder.push_back(static_cast<int>(&element - definition.elements.data()));
		for (size_t i = 0; i < element.focusLinks.size(); ++i)
		{
			if (element.focusLinks[i].empty())
				continue;
			const auto target = std::find_if(definition.elements.begin(), definition.elements.end(),
				[&](const SElement& other) { return other.id == element.focusLinks[i] && IsFocusable(other); });
			if (target == definition.elements.end())
				return context.Fail(root, element.id.c_str(), "A focus direction must reference an interactive node");
			element.focusTargets[i] = static_cast<int>(target - definition.elements.begin());
		}
		if (!element.contextMenu.empty() && std::none_of(definition.elements.begin(), definition.elements.end(),
		    [&element](const SElement& menu) { return menu.contextOnly && menu.id == element.contextMenu; }))
			return context.Fail(root, element.id.c_str(), "Context menu target must be a ContextMenu in this asset");
		if (element.choiceStepper && element.type != EElementType::Dropdown && element.type != EElementType::List
		    && (element.type != EElementType::ToggleButton || !element.radioGroup.empty()))
			return context.Fail(root, element.id.c_str(), "A choice stepper requires a Dropdown, List or ToggleButton");
		if (element.selectFirst && element.type != EElementType::List)
			return context.Fail(root, element.id.c_str(), "Automatic selection requires a List");
		if (element.valueScale > 0.0f && element.type != EElementType::Slider)
			return context.Fail(root, element.id.c_str(), "A displayed numeric value requires a Slider");
		if (element.valueOffset != 0.0f && element.valueScale <= 0.0f)
			return context.Fail(root, element.id.c_str(), "A displayed numeric offset requires a positive valueScale");
		if (element.fadeOut > 0.0f && element.type != EElementType::Image)
			return context.Fail(root, element.id.c_str(), "A visibility fade-out requires an Image");
		if (!element.stateSource.empty())
		{
			const auto source = std::find_if(definition.elements.begin(), definition.elements.end(),
				[&element](const SElement& candidate) { return IsFocusable(candidate) && candidate.id == element.stateSource; });
			if (element.type != EElementType::Label || source == definition.elements.end())
				return context.Fail(root, element.id.c_str(), "State source requires a Label and an interactive source node");
			element.stateSourceIndex = static_cast<int>(source - definition.elements.begin());
		}
		if (element.parent >= 0)
		{
			const SElement& parent = definition.elements[element.parent];
			const int owner = IsButtonControl(parent.type) ? element.parent : parent.stateSourceIndex;
			if (owner >= 0)
			{
				if ((element.type != EElementType::Panel && element.type != EElementType::Label
				     && element.type != EElementType::Image && element.type != EElementType::ProgressBar)
				    || (!element.stateSource.empty() && element.stateSourceIndex != owner))
					return context.Fail(root, element.id.c_str(), "Button content must be visual and share the button's input target");
				element.stateSourceIndex = owner;
			}
		}
		if (!element.visibilitySource.empty())
		{
			const auto source = std::find_if(definition.elements.begin(), definition.elements.end(),
				[&element](const SElement& candidate)
				{
					return !candidate.contextOnly && candidate.id == element.visibilitySource
					    && (candidate.type == EElementType::Dropdown || candidate.type == EElementType::Tabs
					        || candidate.type == EElementType::ToggleButton);
				});
			if (source == definition.elements.end())
				return context.Fail(root, element.id.c_str(), "Visibility source must be a selector or toggle in this asset");
			element.visibilitySourceIndex = static_cast<int>(source - definition.elements.begin());
			if (source->type == EElementType::ToggleButton)
			{
				if (element.visibilityValue != "on" && element.visibilityValue != "off")
					return context.Fail(root, element.id.c_str(), "Toggle visibility uses on or off");
				element.visibilityChoiceIndex = element.visibilityValue == "on" ? 1 : 0;
			}
			else
			{
				const auto choice = std::find_if(source->choices.begin(), source->choices.end(),
					[&element](const SChoice& option) { return option.id == element.visibilityValue; });
				if (choice == source->choices.end())
					return context.Fail(root, element.id.c_str(), "Visibility value must refer to a choice in its source control");
				element.visibilityChoiceIndex = static_cast<int>(choice - source->choices.begin());
			}
			source->choiceAffectsVisibility = true;
		}
		const float cycle = element.playback == EAnimationPlayback::PingPong ? 2.0f * element.animationDuration : element.animationDuration;
		definition.animationDuration = std::max(definition.animationDuration, std::max(cycle, element.fadeIn));
		definition.hasLoopingAnimation |= element.animationDuration > 0.0f && element.playback != EAnimationPlayback::Once;
		if (element.mask == EMaskShape::Soft)
		{
			for (int parent = element.parent; parent >= 0; parent = definition.elements[parent].parent)
				if (definition.elements[parent].mask == EMaskShape::Soft)
					return context.Fail(root, element.id.c_str(), "Each branch supports one soft mask along with rounded masks and rectangular clips");
		}
		if (element.type != EElementType::Scrollbar)
			continue;
		const auto target = std::find_if(definition.elements.begin(), definition.elements.end(),
			[&element](const SElement& candidate) { return candidate.id == element.target; });
		if (element.target.empty() || target == definition.elements.end()
		    || (target->type != EElementType::List && target->layout.mode != ELayout::Scroll))
			return context.Fail(root, element.id.c_str(), "Scrollbar target must refer to a list or scroll container");
	}
	std::stable_sort(definition.tabOrder.begin(), definition.tabOrder.end(), [&definition](int a, int b)
	{
		return definition.elements[a].tabIndex < definition.elements[b].tabIndex;
	});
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
	compiled.sourcePath = path ? path : "";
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

bool ValidatePublishLocales(const XmlNodeRef& document, const char* path, SAssetDiagnostic& diagnostic)
{
	diagnostic = {};
	const string required = document->getAttr("requiredLocales");
	if (required.empty())
		return true;
	const TLoadDocument load;
	const TAssetExists exists;
	const TResolveAsset resolve;
	SCompileContext context{ load, exists, resolve, diagnostic, { path ? path : "" } };
	std::vector<string> locales;
	for (size_t start = 0; start < required.size();)
	{
		const size_t end = required.find(',', start);
		string locale = required.substr(start, end == string::npos ? string::npos : end - start);
		locale.Trim();
		if (locale.empty() || locale.size() > 24)
			return context.Fail(document, "requiredLocales", "Expected a comma-separated list of locale identifiers");
		locales.emplace_back(std::move(locale));
		if (end == string::npos) break;
		start = end + 1;
	}
	std::vector<XmlNodeRef> pending{ document };
	while (!pending.empty())
	{
		XmlNodeRef node = pending.back();
		pending.pop_back();
		for (const char* attribute : { "text", "tooltip" })
		{
			const char* text = node->getAttr(attribute);
			if (!*text || *text == '@')
				continue;
			for (const string& locale : locales)
			{
				bool found = false;
				for (int i = 0; i < node->getChildCount(); ++i)
				{
					const XmlNodeRef child = node->getChild(i);
					if (child->isTag("Translation") && *child->getAttr(attribute)
					    && locale.CompareNoCase(child->getAttr("locale")) == 0)
					{
						found = true;
						break;
					}
				}
				if (!found)
					return context.Fail(node, attribute, string().Format("Missing required translation '%s'", locale.c_str()).c_str());
			}
		}
		for (int i = node->getChildCount() - 1; i >= 0; --i)
		{
			XmlNodeRef child = node->getChild(i);
			if (!child->isTag("Translation"))
				pending.push_back(std::move(child));
		}
	}
	return true;
}

bool IsFocusable(const SElement& element)
{
	return !element.contextOnly && (element.type == EElementType::Button || element.type == EElementType::ToggleButton
	       || element.type == EElementType::TextField || element.type == EElementType::Slider
	       || element.type == EElementType::Dropdown || element.type == EElementType::Tabs
	       || element.type == EElementType::Scrollbar || (element.type == EElementType::List
	           && (element.choiceStepper || !element.action.empty() || element.rowTemplate || !element.tableColumns.empty() || element.multiSelect
	               || element.listPresentation != EListPresentation::Rows)));
}

EBindingType BindingType(const SElement& element)
{
	return ControlBindingType(element.type, element.numeric);
}

}
