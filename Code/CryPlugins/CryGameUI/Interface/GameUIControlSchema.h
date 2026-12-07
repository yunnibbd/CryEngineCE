#pragma once

#include "ICryGameUI.h"

#include <charconv>
#include <cctype>
#include <cstring>
#include <string_view>
#if CRY_PLATFORM_ANDROID
	#include <locale>
	#include <sstream>
	#include <type_traits>
#endif

namespace Cry::GameUI
{
enum class EElementType : uint8 { Panel, Label, Button, ToggleButton, ProgressBar, TextField, List, Slider, Dropdown, Tabs, Scrollbar, Image };
enum class EControlCategory : uint8 { Layout, Content, Input, DataViews };
enum class ELayout : uint8 { Absolute, Horizontal, Vertical, Grid, Overlay, Scroll, Wrap, ScaleToFit, Contents };
enum class EScaleMode : uint8 { Fit, Expand, Pixel };
enum class ESlotAlignment : uint8 { Anchor, Start, Center, End, Stretch };

inline constexpr int MaxGridColumns = 64;
inline constexpr int MaxGridRow = 4095;

struct SControlDescriptor
{
	const char* tag;
	EElementType type;
	EControlCategory category;
	int minimumVersion;
};

struct SNumericProperty
{
	const char* name;
	float minimum;
	float maximum;
	bool integral = false;
};

template<typename T>
inline bool ParsePropertyNumber(std::string_view text, T& value, float minimum, float maximum)
{
	while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front())))
		text.remove_prefix(1);
	if (text.empty())
		return false;
	while (std::isspace(static_cast<unsigned char>(text.back())))
		text.remove_suffix(1);
	if (text.front() == '+')
	{
		text.remove_prefix(1);
		if (text.empty() || text.front() == '-')
			return false;
	}
	T parsed{};
#if CRY_PLATFORM_ANDROID
	// The NDK's libc++ only provides integer overloads of from_chars.
	if constexpr (std::is_floating_point_v<T>)
	{
		std::istringstream stream{ std::string(text) };
		stream.imbue(std::locale::classic());
		if (!(stream >> std::noskipws >> parsed) || !stream.eof())
			return false;
	}
	else
#endif
	{
		const char* end = text.data() + text.size();
		const auto result = std::from_chars(text.data(), end, parsed);
		if (result.ec != std::errc{} || result.ptr != end)
			return false;
	}
	if (!(parsed >= minimum && parsed <= maximum))
		return false;
	value = parsed;
	return true;
}

inline constexpr SNumericProperty AspectRatioProperty{ "aspectRatio", 0.01f, 100.0f };

namespace NumericProperty
{
inline constexpr SNumericProperty Columns{ "columns", 1, MaxGridColumns, true };
inline constexpr SNumericProperty RefreshFrames{ "refreshFrames", 0, 120, true };
inline constexpr SNumericProperty TabIndex{ "tabIndex", -1, 65535, true };
inline constexpr SNumericProperty Gap{ "gap", 0.0f, 8192.0f };
inline constexpr SNumericProperty Flex{ "flex", 0.0f, 1024.0f };
inline constexpr SNumericProperty FontSize{ "fontSize", 6.0f, 96.0f };
inline constexpr SNumericProperty LetterSpacing{ "letterSpacing", 0.0f, 24.0f };
inline constexpr SNumericProperty StateDuration{ "stateDuration", 0.0f, 5.0f };
inline constexpr SNumericProperty ValueScale{ "valueScale", 0.0f, 1000.0f };
inline constexpr SNumericProperty ValueOffset{ "valueOffset", -1000000.0f, 1000000.0f };
inline constexpr SNumericProperty BackgroundSlant{ "backgroundSlant", -8192.0f, 8192.0f };
inline constexpr SNumericProperty Rotation{ "rotation", -360.0f, 360.0f };
inline constexpr SNumericProperty MaskRadius{ "maskRadius", 0.0f, 4096.0f };
inline constexpr SNumericProperty RowHeight{ "rowHeight", 6.0f, 8192.0f };
inline constexpr SNumericProperty FadeIn{ "fadeIn", 0.0f, 10.0f };
inline constexpr SNumericProperty FadeOut{ "fadeOut", 0.0f, 10.0f };
inline constexpr SNumericProperty Weight{ "weight", 0.1f, 1000.0f };
inline constexpr SNumericProperty BlurRadius{ "blurRadius", 0.0f, 64.0f };
inline constexpr SNumericProperty NumberMin{ "numberMin", -1000000.0f, 1000000.0f };
inline constexpr SNumericProperty NumberMax{ "numberMax", -1000000.0f, 1000000.0f };
inline constexpr SNumericProperty BindingScale{ "bindingScale", 0.000001f, 1000000.0f };
inline constexpr SNumericProperty BindingOffset{ "bindingOffset", -1000000.0f, 1000000.0f };
inline constexpr SNumericProperty UpperValue{ "upperValue", 0.0f, 1.0f };
inline constexpr SNumericProperty TransitionDuration{ "transitionDuration", 0.0f, 5.0f };
inline constexpr SNumericProperty ScrimWidth{ "scrimWidth", 0.0f, 1.0f };
inline constexpr SNumericProperty AnimationTime{ "time", 0.0f, 60.0f };
}

inline const SNumericProperty* FindNumericProperty(const char* name)
{
	using namespace NumericProperty;
	static constexpr const SNumericProperty* properties[] = {
		&Columns, &RefreshFrames, &TabIndex,
		&AspectRatioProperty, &Gap, &Flex, &FontSize, &LetterSpacing, &StateDuration, &ValueScale, &ValueOffset,
		&BackgroundSlant, &Rotation, &MaskRadius, &RowHeight, &FadeIn, &FadeOut, &Weight, &BlurRadius,
		&NumberMin, &NumberMax, &BindingScale, &BindingOffset, &UpperValue, &TransitionDuration, &ScrimWidth, &AnimationTime
	};
	for (const SNumericProperty* pProperty : properties)
	{
		if (std::strcmp(pProperty->name, name) == 0)
			return pProperty;
	}
	return nullptr;
}

inline constexpr SControlDescriptor Controls[] = {
	{ "Panel", EElementType::Panel, EControlCategory::Layout, 1 },
	{ "Slot", EElementType::Panel, EControlCategory::Layout, 2 },
	{ "Tabs", EElementType::Tabs, EControlCategory::Layout, 2 },
	{ "Scrollbar", EElementType::Scrollbar, EControlCategory::Layout, 2 },
	{ "Label", EElementType::Label, EControlCategory::Content, 1 },
	{ "RichText", EElementType::Label, EControlCategory::Content, 2 },
	{ "Image", EElementType::Image, EControlCategory::Content, 2 },
	{ "ProgressBar", EElementType::ProgressBar, EControlCategory::Content, 1 },
	{ "Button", EElementType::Button, EControlCategory::Input, 1 },
	{ "ToggleButton", EElementType::ToggleButton, EControlCategory::Input, 1 },
	{ "RadioButton", EElementType::ToggleButton, EControlCategory::Input, 2 },
	{ "TextField", EElementType::TextField, EControlCategory::Input, 1 },
	{ "MultiLineTextField", EElementType::TextField, EControlCategory::Input, 2 },
	{ "Slider", EElementType::Slider, EControlCategory::Input, 2 },
	{ "SpinBox", EElementType::TextField, EControlCategory::Input, 2 },
	{ "Dropdown", EElementType::Dropdown, EControlCategory::Input, 2 },
	{ "SearchDropdown", EElementType::Dropdown, EControlCategory::Input, 2 },
	{ "ContextMenu", EElementType::Dropdown, EControlCategory::Input, 2 },
	{ "List", EElementType::List, EControlCategory::DataViews, 1 },
	{ "TileView", EElementType::List, EControlCategory::DataViews, 2 },
	{ "TreeView", EElementType::List, EControlCategory::DataViews, 2 },
	{ "Table", EElementType::List, EControlCategory::DataViews, 2 },
	{ "Foldout", EElementType::Panel, EControlCategory::Layout, 2 },
	{ "RangeSlider", EElementType::Slider, EControlCategory::Input, 2 },
	{ "KeySelector", EElementType::TextField, EControlCategory::Input, 2 },
	{ "ScaleBox", EElementType::Panel, EControlCategory::Layout, 2 },
	{ "BackgroundBlur", EElementType::Panel, EControlCategory::Layout, 2 },
	{ "Retainer", EElementType::Panel, EControlCategory::Layout, 2 },
};

inline const SControlDescriptor* FindControl(const IXmlNode& node)
{
	for (const SControlDescriptor& descriptor : Controls)
		if (node.isTag(descriptor.tag))
			return &descriptor;
	return nullptr;
}

constexpr bool IsButtonControl(EElementType type)
{
	return type == EElementType::Button || type == EElementType::ToggleButton;
}

constexpr bool CanHostVisualChildren(EElementType type)
{
	return type == EElementType::Panel || IsButtonControl(type);
}

constexpr EBindingType ControlBindingType(EElementType type, bool numeric)
{
	if (type == EElementType::ToggleButton)
		return EBindingType::Toggle;
	if (numeric || type == EElementType::ProgressBar || type == EElementType::Slider || type == EElementType::Scrollbar)
		return EBindingType::Number;
	return EBindingType::Text;
}

constexpr const char* BindingTypeName(EBindingType type)
{
	return type == EBindingType::Number ? "number" : type == EBindingType::Toggle ? "toggle" : "text";
}

template<typename Value>
struct SPropertyOption
{
	const char* name;
	Value value;
};

inline constexpr SPropertyOption<ELayout> LayoutOptions[] = {
	{ "absolute", ELayout::Absolute }, { "horizontal", ELayout::Horizontal },
	{ "vertical", ELayout::Vertical }, { "grid", ELayout::Grid }, { "overlay", ELayout::Overlay },
	{ "scroll", ELayout::Scroll }, { "wrap", ELayout::Wrap }, { "scaleToFit", ELayout::ScaleToFit },
	{ "contents", ELayout::Contents },
};

inline constexpr SPropertyOption<EScaleMode> ScaleOptions[] = {
	{ "fit", EScaleMode::Fit }, { "expand", EScaleMode::Expand }, { "pixel", EScaleMode::Pixel },
};

inline constexpr SPropertyOption<ESlotAlignment> SlotAlignmentOptions[] = {
	{ "anchor", ESlotAlignment::Anchor }, { "start", ESlotAlignment::Start }, { "center", ESlotAlignment::Center },
	{ "end", ESlotAlignment::End }, { "stretch", ESlotAlignment::Stretch },
};

inline constexpr SPropertyOption<ENodeVisibility> VisibilityOptions[] = {
	{ "visible", ENodeVisibility::Visible }, { "hidden", ENodeVisibility::Hidden }, { "collapsed", ENodeVisibility::Collapsed },
};

inline constexpr SPropertyOption<ENodeHitTest> HitTestOptions[] = {
	{ "selfAndChildren", ENodeHitTest::SelfAndChildren }, { "childrenOnly", ENodeHitTest::ChildrenOnly },
	{ "none", ENodeHitTest::None },
};

inline constexpr SPropertyOption<EBindingMode> BindingModeOptions[] = {
	{ "twoWay", EBindingMode::TwoWay }, { "modelToView", EBindingMode::ModelToView },
};

template<typename Value, size_t Count>
bool ReadOption(const IXmlNode& node, const char* attribute, const SPropertyOption<Value> (&options)[Count], Value& value)
{
	const char* name = node.getAttr(attribute);
	if (!*name)
		return true;
	for (const auto& option : options)
	{
		if (std::strcmp(option.name, name) == 0)
		{
			value = option.value;
			return true;
		}
	}
	return false;
}
}
