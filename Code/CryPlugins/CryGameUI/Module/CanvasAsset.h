#pragma once

#include "../Interface/ICryGameUI.h"

#include <functional>
#include <memory>
#include <vector>

namespace Cry::GameUI
{
constexpr size_t MaxTextBytes = 512;

enum class EElementType
{
	Panel,
	Label,
	Button,
	ToggleButton,
	ProgressBar,
	TextField,
	List,
	Slider,
	Dropdown,
	Tabs,
	Scrollbar,
	Image
};

enum class ELayout { Absolute, Horizontal, Vertical, Grid, Overlay, Scroll };
enum class EScaleMode { Fit, Expand, Pixel };
enum class ETrackProperty : uint8 { Opacity, Color, Offset, Scale };
enum class EEasing : uint8 { Linear, EaseIn, EaseOut, Smooth };

struct SAnimationKey
{
	float time = 0.0f;
	Vec4 value = Vec4(ZERO);
};

struct SAnimationTrack
{
	ETrackProperty property = ETrackProperty::Opacity;
	EEasing easing = EEasing::Linear;
	std::vector<SAnimationKey> keys;
};

struct SLayout
{
	ELayout mode = ELayout::Absolute;
	Vec4 padding = Vec4(ZERO);
	float gap = 0.0f;
	int columns = 1;
	bool clip = false;
};

struct SRect
{
	Vec2 position = Vec2(ZERO);
	Vec2 size = Vec2(ZERO);

	bool Contains(const Vec2& point) const;
	SRect Intersect(const SRect& other) const;
};

struct SCanvasDefinition;

struct SElement
{
	EElementType type = EElementType::Panel;
	Vec2         position = Vec2(ZERO);
	Vec2         size = Vec2(ZERO);
	Vec2         anchorMin = Vec2(ZERO);
	Vec2         anchorMax = Vec2(ZERO);
	Vec2         pivot = Vec2(ZERO);
	Vec2         minimum = Vec2(ZERO);
	Vec2         maximum = Vec2(65536.0f, 65536.0f);
	SLayout      layout;
	int          parent = -1;
	int          subtreeEnd = 0;
	float        flex = 0.0f;
	string       id;
	string       group;
	string       action;
	string       binding;
	string       text;
	string       checkedText;
	string       source;
	string       target;
	std::shared_ptr<const SCanvasDefinition> rowTemplate;
	Vec4         slice = Vec4(ZERO);
	std::vector<std::pair<string, string>> choices;
	std::vector<std::pair<string, string>> translations;
	std::vector<SAnimationTrack> tracks;
	float        fontSize = 24.0f;
	float        rowHeight = 30.0f;
	float        value = 1.0f;
	float        fadeIn = 0.0f;
	float        step = 0.0f;
	float        animationDuration = 0.0f;
	bool         animateOnShow = false;
	bool         startsHidden = false;
	bool         disabled = false;
	bool         startsChecked = false;
	uint32       color = 0xffffffffu;
	uint32       textColor = 0xffffffffu;
	uint32       hoverColor = 0xffffffffu;
	uint32       pressedColor = 0xffffffffu;
	uint32       checkedColor = 0xffffffffu;
	uint32       focusedColor = 0;
	uint32       disabledColor = 0;
};

EBindingType BindingType(EElementType type);

struct SCanvasDefinition
{
	int                   version = 1;
	Vec2                  size = Vec2(ZERO);
	Vec4                  safeArea = Vec4(ZERO);
	EScaleMode             scaleMode = EScaleMode::Fit;
	SLayout               layout;
	string                font;
	uint32                backdrop = 0xff000000u;
	std::vector<SElement> elements;
};

using TLoadDocument = std::function<XmlNodeRef(const char*)>;
using TAssetExists = std::function<bool(const char*)>;
using TResolveAsset = std::function<string(const char*)>;

bool CompileCanvasDefinition(const XmlNodeRef& document, const char* path, const TLoadDocument& load,
                             const TAssetExists& exists, SCanvasDefinition& definition, SAssetDiagnostic& diagnostic,
                             const TResolveAsset& resolve = {});
bool ValidateStyleSheet(const XmlNodeRef& document, const char* path, SAssetDiagnostic& diagnostic);

}
