#pragma once

#include "../../Interface/ICryGameUI.h"
#include "../../Interface/GameUIControlSchema.h"

#include <functional>
#include <array>
#include <memory>
#include <optional>
#include <vector>

namespace Cry::GameUI
{
constexpr size_t MaxTextBytes = 512;
constexpr size_t MaxMultilineTextBytes = 4096;

enum class EListPresentation { Rows, Tiles, Tree };
enum class EEasing : uint8 { Linear, EaseIn, EaseOut, Smooth };
enum class EAnimationPlayback : uint8 { Once, Loop, PingPong };
enum class EMaskShape : uint8 { None, Rounded, Soft };
enum class ETextAlignment : uint8 { Automatic, Left, Center, Right };
enum class EInteractionClip : uint8 { Hover, Pressed, Focused, Disabled };

struct SInteractionAnimation
{
	string name;
	float duration = 0.0f;
};

struct SAnimationKey
{
	float time = 0.0f;
	Vec4 value = Vec4(ZERO);
	std::optional<Vec4> curve;
};

struct SAnimationTrack
{
	ETrackProperty property = ETrackProperty::Opacity;
	EEasing easing = EEasing::Linear;
	string animation;
	string input;
	int inputIndex = -1;
	std::vector<SAnimationKey> keys;
};

struct SAnimationCue
{
	string animation;
	float time = 0.0f;
	string action;
};

struct SLayout
{
	ELayout mode = ELayout::Absolute;
	Vec4 padding = Vec4(ZERO);
	Vec2 referenceSize = Vec2(320, 180);
	float gap = 0.0f;
	int columns = 1;
	bool clip = false;
};

struct SRect
{
	Vec2 position = Vec2(ZERO);
	Vec2 size = Vec2(ZERO);

	bool Contains(const Vec2& point) const;
	bool ContainsRounded(const Vec2& point, float radius) const;
	SRect Intersect(const SRect& other) const;
};

struct SCanvasDefinition;

using TTranslations = std::vector<std::pair<string, string>>;

struct SChoice
{
	string id;
	string text;
	TTranslations translations;
};

struct STextSpan
{
	string text;
	string source;
	Vec2 imageSize = Vec2(24, 24);
	float fontSize = 0.0f;
	std::optional<uint32> color;
};

struct STableColumn
{
	string field;
	string text;
	float weight = 1.0f;
	std::shared_ptr<const SCanvasDefinition> cellTemplate;
};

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
	Vec4         margin = Vec4(ZERO);
	float        aspectRatio = 0.0f;
	Vec2i        gridCell = Vec2i(-1, -1);
	Vec2i        gridSpan = Vec2i(1, 1);
	ESlotAlignment slotAlignX = ESlotAlignment::Anchor;
	ESlotAlignment slotAlignY = ESlotAlignment::Anchor;
	SLayout      layout;
	int          parent = -1;
	int          layoutParent = -1;
	int          subtreeEnd = 0;
	float        flex = 0.0f;
	string       id;
	string       assetPath;
	string       styleId;
	string       group;
	string       action;
	string       binding;
	EBindingMode bindingMode = EBindingMode::TwoWay;
	float        bindingScale = 1.0f;
	float        bindingOffset = 0.0f;
	string       text;
	string       checkedText;
	string       accessibleName;
	string       tooltip;
	string       source;
	string       target;
	string       stateSource;
	int          stateSourceIndex = -1;
	string       visibilitySource;
	string       visibilityValue;
	int          visibilitySourceIndex = -1;
	int          visibilityChoiceIndex = -1;
	int          tabIndex = 0;
	std::array<string, 4> focusLinks;
	std::array<int, 4> focusTargets{ -1, -1, -1, -1 };
	bool         choiceAffectsVisibility = false;
	std::shared_ptr<const SCanvasDefinition> rowTemplate;
	Vec4         slice = Vec4(ZERO);
	Vec4         maskFeather = Vec4(ZERO);
	std::vector<SChoice> choices;
	std::vector<STableColumn> tableColumns;
	string       rowHeightField;
	bool         multiSelect = false;
	std::vector<STextSpan> spans;
	TTranslations translations;
	TTranslations checkedTranslations;
	TTranslations tooltipTranslations;
	std::vector<SAnimationTrack> tracks;
	ETextAlignment textAlignment = ETextAlignment::Automatic;
	EListPresentation listPresentation = EListPresentation::Rows;
	EUIBlendMode blend = EUIBlendMode::NormalPremultiplied;
	EMaskShape   mask = EMaskShape::None;
	EAnimationPlayback playback = EAnimationPlayback::Once;
	ENodeVisibility visibility = ENodeVisibility::Inherit;
	ENodeHitTest hitTest = ENodeHitTest::SelfAndChildren;
	float        fontSize = 24.0f;
	float        letterSpacing = 0.0f;
	float        stateDuration = 0.0f;
	float        valueScale = 0.0f;
	float        valueOffset = 0.0f;
	float        backgroundSlant = 0.0f;
	float        rotation = 0.0f;
	float        maskRadius = 0.0f;
	float        rowHeight = 30.0f;
	float        value = 1.0f;
	float        upperValue = 1.0f;
	float        fadeIn = 0.0f;
	float        fadeOut = 0.0f;
	float        step = 0.0f;
	float        animationDuration = 0.0f;
	float        numberMin = 0.0f;
	float        numberMax = 1.0f;
	bool         animateOnShow = false;
	std::array<SInteractionAnimation, 4> interactionAnimations;
	bool         startsHidden = false;
	bool         disabled = false;
	bool         startsChecked = false;
	std::optional<bool> focusStroke;
	bool         textAlignTop = false;
	bool         choiceStepper = false;
	bool         selectFirst = false;
	bool         multiline = false;
	bool         numeric = false;
	bool         range = false;
	bool         keySelector = false;
	bool         searchable = false;
	string       radioGroup;
	string       dropAction;
	string       contextMenu;
	bool         contextOnly = false;
	bool         contentSlot = false;
	string       slotAccepts;
	bool         retainer = false;
	uint32       refreshFrames = 0;
	float        blurRadius = 0.0f;
	bool         fitContent = false;
	uint32       color = 0xffffffffu;
	uint32       textColor = 0xffffffffu;
	uint32       hoverColor = 0xffffffffu;
	uint32       pressedColor = 0xffffffffu;
	uint32       checkedColor = 0xffffffffu;
	uint32       focusedColor = 0;
	uint32       disabledColor = 0;
	uint32       borderColor = 0;
	std::optional<uint32> hoverTextColor;
	std::optional<uint32> pressedTextColor;
	std::optional<uint32> focusedTextColor;
	std::optional<uint32> checkedTextColor;
};

EBindingType BindingType(const SElement& element);
bool IsFocusable(const SElement& element);

struct SPageScrim
{
	float width = 0.0f;
	uint32 color = 0;

	bool operator==(const SPageScrim& other) const { return width == other.width && color == other.color; }
};

struct SCanvasDefinition
{
	// A contents panel groups nodes in the hierarchy while its children keep their parent's slots.
	int LayoutItem(int index, int end) const
	{
		while (index < end && elements[index].layout.mode == ELayout::Contents)
			++index;
		return index;
	}
	std::vector<int>      layoutGroups;
	int                   version = 1;
	Vec2                  size = Vec2(ZERO);
	Vec4                  safeArea = Vec4(ZERO);
	EScaleMode             scaleMode = EScaleMode::Fit;
	SLayout               layout;
	string                sourcePath;
	string                widgetType;
	string                font;
	string                tooltipTarget;
	string                initialFocus;
	string                previewBackdrop;
	string                transitionInAnimation;
	string                transitionOutAnimation;
	Vec2                  transitionOffset = Vec2(ZERO);
	float                 transitionDuration = 0.0f;
	float                 animationDuration = 0.0f;
	bool                  hasLoopingAnimation = false;
	bool                  measuresText = false;
	uint32                backdrop = 0xff000000u;
	SPageScrim            pageScrim;
	std::vector<SElement> elements;
	std::vector<int> tabOrder;
	std::vector<string> animationInputs;
	std::vector<SAnimationCue> cues;
	struct SParameter
	{
		string id;
		string target;
		string property;
	};
	std::vector<SParameter> parameters;
};

using TLoadDocument = std::function<XmlNodeRef(const char*)>;
using TAssetExists = std::function<bool(const char*)>;
using TResolveAsset = std::function<string(const char*)>;

bool CompileCanvasDefinition(const XmlNodeRef& document, const char* path, const TLoadDocument& load,
                             const TAssetExists& exists, SCanvasDefinition& definition, SAssetDiagnostic& diagnostic,
                             const TResolveAsset& resolve = {});
bool ValidateStyleSheet(const XmlNodeRef& document, const char* path, SAssetDiagnostic& diagnostic);
bool ValidatePublishLocales(const XmlNodeRef& document, const char* path, SAssetDiagnostic& diagnostic);

}
