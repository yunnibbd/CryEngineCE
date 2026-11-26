#include "TestHarness.h"
#include "TestAssets.h"

#include "Runtime/Controls/GComponent.h"
#include "Runtime/Controls/GButton.h"
#include "Runtime/Controls/GComboBox.h"
#include "Runtime/Controls/GGraph.h"
#include "Runtime/Controls/GGroup.h"
#include "Runtime/Controls/GImage.h"
#include "Runtime/Controls/GList.h"
#include "Runtime/Controls/GLoader.h"
#include "Runtime/Controls/GMovieClip.h"
#include "Runtime/Controls/GObjectPool.h"
#include "Runtime/Controls/ObjectProperty.h"
#include "Runtime/Controls/GProgressBar.h"
#include "Runtime/Controls/GRoot.h"
#include "Runtime/Controls/GRichTextField.h"
#include "Runtime/Controls/GScrollBar.h"
#include "Runtime/Controls/GSlider.h"
#include "Runtime/Controls/GTextInput.h"
#include "Runtime/Controls/GTextField.h"
#include "Runtime/Controls/GTree.h"
#include "Runtime/Controls/ScrollPane.h"
#include "Runtime/Controller/Controller.h"
#include "Runtime/Animation/TweenManager.h"
#include "Runtime/Animation/MotionPath.h"
#include "Runtime/Animation/Transition.h"
#include "Runtime/Animation/TimerScheduler.h"
#include "Runtime/Display/Container.h"
#include "Runtime/Display/HitTest.h"
#include "Runtime/Display/ImageNode.h"
#include "Runtime/Display/ShapeNode.h"
#include "Runtime/Display/Stage.h"
#include "Runtime/Display/TextNode.h"
#include "Runtime/Events/EventDispatcher.h"
#include "Runtime/Foundation/ConstructionScope.h"
#include "Runtime/Foundation/WireConversions.h"
#include "Runtime/Input/InputMethodBridge.h"
#include "Runtime/Input/InputRouter.h"
#include "Runtime/Layout/Relations.h"
#include "Runtime/Layout/VirtualListLayout.h"
#include "Runtime/Gears/Gear.h"
#include "Runtime/Package/ObjectFactory.h"
#include "Runtime/Package/PackageRegistry.h"
#include "Runtime/Resources/PackageAssetProvider.h"
#include "Runtime/Rendering/GeometryBuilder.h"
#include "Runtime/Text/UBBParser.h"
#include "Runtime/Text/TextLayout.h"
#include "Format/ComponentBlueprintParser.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>

namespace Cry::FairyGUI::Tests
{
namespace
{
bool Near(float lhs, float rhs)
{
	return std::fabs(lhs - rhs) < 0.001f;
}

class FTestLocalizationProvider final : public ILocalizationProvider
{
public:
	const char* GetLanguage() const override { return language.c_str(); }
	bool Localize(const char* source, std::string& outText) const override
	{
		if (source == nullptr || std::strcmp(source, "@greeting") != 0) return false;
		outText = language == "schinese" ? chineseText : "Hello";
		return true;
	}

	std::string language = "english";
	std::string chineseText = "你好";
};

void PushEventCode(SFairyGuiEvent&, void* pUserData)
{
	auto* pPair = static_cast<std::pair<std::vector<int>*, int>*>(pUserData);
	pPair->first->push_back(pPair->second);
}

void DisposeOnTransitionComplete(SFairyGuiEvent&, void* pUserData)
{
	auto* const pState = static_cast<std::pair<CGObject*, int*>*>(pUserData);
	++*pState->second;
	pState->first->Dispose();
}

struct FUnloadOnTransitionCompleteState
{
	CPackageRegistry* pRegistry = nullptr;
	SFairyGuiPackageHandle package;
	int calls = 0;
	bool removed = false;
};

void UnloadPackageOnTransitionComplete(SFairyGuiEvent&, void* pUserData)
{
	auto* const pState = static_cast<FUnloadOnTransitionCompleteState*>(pUserData);
	++pState->calls;
	pState->removed = pState->pRegistry->Remove(pState->package);
}

struct FMutationState
{
	CGObject* pObject = nullptr;
	int primaryCalls = 0;
	int addedCalls = 0;
};

struct FControlledEventRecord
{
	std::vector<int>* pOrder = nullptr;
	int code = 0;
	bool preventDefault = false;
};

struct FDisposeDuringDispatchState
{
	CGObject* pTarget = nullptr;
	int captureCalls = 0;
};

void AddedListener(SFairyGuiEvent&, void* pUserData)
{
	++static_cast<FMutationState*>(pUserData)->addedCalls;
}

void AddListenerDuringDispatch(SFairyGuiEvent&, void* pUserData)
{
	auto* pState = static_cast<FMutationState*>(pUserData);
	++pState->primaryCalls;
	if (pState->primaryCalls == 1)
	{
		pState->pObject->AddEventListener(EFairyGuiEventId::Changed, &AddedListener, pState);
	}
}

void RecordControlledEvent(SFairyGuiEvent& event, void* pUserData)
{
	auto* pRecord = static_cast<FControlledEventRecord*>(pUserData);
	pRecord->pOrder->push_back(pRecord->code);
	if (pRecord->preventDefault) event.PreventDefault();
}

void DisposeTargetDuringCapture(SFairyGuiEvent&, void* pUserData)
{
	auto* pState = static_cast<FDisposeDuringDispatchState*>(pUserData);
	++pState->captureCalls;
	pState->pTarget->Dispose();
}

struct FPointerEventState
{
	int calls = 0;
	float stageX = 0.0f;
	float stageY = 0.0f;
};

struct FPointerCaptureState
{
	int downCalls = 0;
	int moveCalls = 0;
	bool captured = false;
};

struct FDropEventState
{
	int drops = 0;
	int dragEnds = 0;
	SFairyGuiObjectHandle source;
};

class FFakeFontBackend final : public IFontBackend
{
public:
	bool HasGlyph(const char*, uint32_t) const override { return true; }
	bool GetGlyph(const char*, float, uint32_t, FGlyph& outGlyph) override
	{
		outGlyph.texture = 77;
		outGlyph.uv = { 0.0f, 0.0f, 0.1f, 0.2f };
		outGlyph.size = { 8.0f, 10.0f };
		outGlyph.bearing = { 1.0f, 9.0f };
		outGlyph.advance = 9.0f;
		return true;
	}
	float GetLineHeight(const char*, float) override { return 12.0f; }
};

class FMetricFontBackend final : public IFontBackend
{
public:
	bool HasGlyph(const char*, uint32_t) const override { return true; }
	bool GetGlyph(const char*, float, uint32_t, FGlyph& outGlyph) override
	{
		outGlyph.texture = 79;
		outGlyph.uv = { 0.0f, 0.0f, 0.1f, 0.2f };
		outGlyph.size = { 10.0f, 18.0f };
		outGlyph.bearing = { 0.0f, 17.0f };
		outGlyph.advance = 11.0f;
		return true;
	}
	float GetAscent(const char*, float) override { return 26.0f; }
	float GetLineHeight(const char*, float) override { return 30.0f; }
};

class FScalableFontBackend final : public IFontBackend
{
public:
	bool HasGlyph(const char*, uint32_t) const override { return true; }
	bool GetGlyph(const char*, float size, uint32_t, FGlyph& outGlyph) override
	{
		outGlyph.texture = 78;
		outGlyph.uv = { 0.0f, 0.0f, 0.1f, 0.2f };
		outGlyph.size = { size * 0.5f, size };
		outGlyph.bearing = { 0.0f, size };
		outGlyph.advance = size * 0.5f;
		return true;
	}
	float GetLineHeight(const char*, float size) override { return size; }
};

class FShapingFontBackend final : public IFontBackend
{
public:
	bool HasGlyph(const char*, uint32_t) const override { return true; }
	bool GetGlyph(const char*, float, uint32_t codepoint, FGlyph& outGlyph) override
	{
		++fallbackRequests;
		outGlyph.texture = 900 + codepoint;
		outGlyph.size = { 7.0f, 10.0f };
		outGlyph.bearing = { 0.0f, 9.0f };
		outGlyph.advance = 8.0f;
		return true;
	}
	bool ShapeText(const char*, float, std::string_view text, ETextDirection,
		std::vector<FShapedGlyph>& outGlyphs) override
	{
		outGlyphs.clear();
		if (text == "office")
		{
			outGlyphs = {
				{ 1, 10, 0, 8.0f, 0.0f, 1.5f, 2.0f },
				{ 1, 11, 1, 18.0f, 0.0f, 0.0f, 0.0f },
				{ 1, 12, 4, 8.0f, 0.0f, 0.0f, 0.0f },
				{ 1, 13, 5, 8.0f, 0.0f, 0.0f, 0.0f }
			};
			return true;
		}
		if (text == "\xd7\x90\xd7\x91\xd7\x92")
		{
			outGlyphs = {
				{ 1, 23, 4, 9.0f, 0.0f, 0.0f, 0.0f },
				{ 1, 22, 2, 9.0f, 0.0f, 0.0f, 0.0f },
				{ 1, 21, 0, 9.0f, 0.0f, 0.0f, 0.0f }
			};
			return true;
		}
		return false;
	}
	bool GetGlyphByIndex(FFontFaceHandle, const char*, float, uint32_t glyphIndex,
		FGlyph& outGlyph) override
	{
		outGlyph.texture = 700 + glyphIndex;
		outGlyph.size = { 7.0f, 10.0f };
		outGlyph.bearing = { 0.0f, 9.0f };
		outGlyph.advance = 8.0f;
		return true;
	}
	float GetLineHeight(const char*, float) override { return 12.0f; }

	int fallbackRequests = 0;
};

class FFakeInlineTextureProvider final : public ITextureProvider
{
public:
	FTextureHandle RequestTexture(const FTextureRequest& request) override
	{
		path = request.path;
		++requests;
		return 501;
	}
	void ReleaseTexture(FTextureHandle texture) override
	{
		FGUI_CHECK(texture == 501);
		++releases;
	}
	std::string path;
	int requests = 0;
	int releases = 0;
};

class FMultiAtlasTextureProvider final : public ITextureProvider
{
public:
	FTextureHandle RequestTexture(const FTextureRequest& request) override
	{
		paths.push_back(request.path);
		const FTextureHandle handle = nextHandle++;
		liveHandles.push_back(handle);
		return handle;
	}
	void ReleaseTexture(FTextureHandle texture) override
	{
		releasedHandles.push_back(texture);
	}

	std::vector<std::string> paths;
	std::vector<FTextureHandle> liveHandles;
	std::vector<FTextureHandle> releasedHandles;
	FTextureHandle nextHandle = 601;
};

class FRecordingAudioBackend final : public IAudioBackend
{
public:
	FAudioHandle Play(const char* logicalPath, float volume) override
	{
		lastPath = logicalPath != nullptr ? logicalPath : "";
		lastVolume = volume;
		++playCount;
		return 701;
	}

	void Stop(FAudioHandle handle) override
	{
		lastStopped = handle;
		++stopCount;
	}

	std::string lastPath;
	float lastVolume = 0.0f;
	FAudioHandle lastStopped = 0;
	int playCount = 0;
	int stopCount = 0;
};

void RecordPointerEvent(SFairyGuiEvent& event, void* pUserData)
{
	auto* pState = static_cast<FPointerEventState*>(pUserData);
	++pState->calls;
	pState->stageX = event.stageX;
	pState->stageY = event.stageY;
}

void RecordDropEvent(SFairyGuiEvent& event, void* pUserData)
{
	auto* pState = static_cast<FDropEventState*>(pUserData);
	++pState->drops;
	pState->source = event.dragSource;
}

void RecordDragEnd(SFairyGuiEvent&, void* pUserData)
{
	++static_cast<FDropEventState*>(pUserData)->dragEnds;
}

void IncrementEventCount(SFairyGuiEvent&, void* pUserData)
{
	++*static_cast<int*>(pUserData);
}

void StopEventPropagation(SFairyGuiEvent& event, void*)
{
	event.StopPropagation();
}

void ReleaseEventPointerCapture(SFairyGuiEvent& event, void* pUserData)
{
	++*static_cast<int*>(pUserData);
	event.ReleasePointerCapture();
}

void CaptureEventPointer(SFairyGuiEvent& event, void* pUserData)
{
	auto* pState = static_cast<FPointerCaptureState*>(pUserData);
	++pState->downCalls;
	pState->captured = event.CapturePointer();
}

void RecordCapturedMoveAndRelease(SFairyGuiEvent& event, void* pUserData)
{
	++static_cast<FPointerCaptureState*>(pUserData)->moveCalls;
	event.ReleasePointerCapture();
}

void AppendU16(std::vector<uint8_t>& output, uint16_t value)
{
	output.push_back(static_cast<uint8_t>(value >> 8u));
	output.push_back(static_cast<uint8_t>(value));
}

void AppendU32(std::vector<uint8_t>& output, uint32_t value)
{
	output.push_back(static_cast<uint8_t>(value >> 24u));
	output.push_back(static_cast<uint8_t>(value >> 16u));
	output.push_back(static_cast<uint8_t>(value >> 8u));
	output.push_back(static_cast<uint8_t>(value));
}

void AppendF32(std::vector<uint8_t>& output, float value)
{
	uint32_t bits = 0;
	static_assert(sizeof(bits) == sizeof(value), "test requires IEEE-754 float");
	std::memcpy(&bits, &value, sizeof(bits));
	AppendU32(output, bits);
}

Format::FOwnedBuffer MakeNonTweenTransition(ETransitionActionType type,
	int16_t targetIndex, const std::vector<uint8_t>& value)
{
	std::vector<uint8_t> record;
	record.push_back(3); // Header, unused tween block, and value block.
	record.push_back(1); // 16-bit offsets.
	AppendU16(record, 8);
	AppendU16(record, 0);
	AppendU16(record, 18);
	record.push_back(static_cast<uint8_t>(type));
	AppendF32(record, 0.0f);
	AppendU16(record, static_cast<uint16_t>(targetIndex));
	AppendU16(record, Format::kEmptyStringIndex);
	record.push_back(0); // Not tweened.
	for (uint8_t byte : value) record.push_back(byte);

	std::vector<uint8_t> bytes;
	AppendU16(bytes, 0); // Transition name string-table index.
	AppendU32(bytes, 0); // Options.
	bytes.push_back(0); // Auto play.
	AppendU32(bytes, 1); // Auto-play repetitions.
	AppendF32(bytes, 0.0f); // Auto-play delay.
	AppendU16(bytes, 1); // Item count.
	AppendU16(bytes, static_cast<uint16_t>(record.size()));
	for (uint8_t byte : record) bytes.push_back(byte);
	return Format::FOwnedBuffer(std::move(bytes));
}

std::vector<float> ReadJsonFieldValues(const std::string& json, const char* field)
{
	std::vector<float> values;
	const std::string token = std::string("\"") + field + "\":";
	size_t position = 0;
	while ((position = json.find(token, position)) != std::string::npos)
	{
		position += token.size();
		while (position < json.size() && (json[position] == ' ' || json[position] == '\t')) ++position;
		char* pEnd = nullptr;
		const float value = std::strtof(json.c_str() + position, &pEnd);
		if (pEnd == json.c_str() + position) break;
		values.push_back(value);
		position = static_cast<size_t>(pEnd - json.c_str());
	}
	return values;
}

Format::FOwnedBuffer MakeBlockFive(std::vector<uint8_t> payload)
{
	std::vector<uint8_t> bytes;
	bytes.push_back(6);
	bytes.push_back(1);
	for (int index = 0; index < 5; ++index) AppendU16(bytes, 0);
	AppendU16(bytes, 14);
	for (uint8_t value : payload) bytes.push_back(value);
	return Format::FOwnedBuffer(std::move(bytes));
}

Format::FOwnedBuffer MakeBlockSix(std::vector<uint8_t> payload)
{
	std::vector<uint8_t> bytes;
	bytes.push_back(7);
	bytes.push_back(1);
	for (int index = 0; index < 6; ++index) AppendU16(bytes, 0);
	AppendU16(bytes, 16);
	for (uint8_t value : payload) bytes.push_back(value);
	return Format::FOwnedBuffer(std::move(bytes));
}

Format::FOwnedBuffer MakeListWithScrollPane(std::vector<uint8_t> listPayload,
	std::vector<uint8_t> scrollPayload)
{
	std::vector<uint8_t> bytes;
	bytes.push_back(8);
	bytes.push_back(1); // 16-bit offsets.
	for (int index = 0; index < 5; ++index) AppendU16(bytes, 0);
	AppendU16(bytes, 18); // List setup block 5.
	AppendU16(bytes, 0);
	AppendU16(bytes, static_cast<uint16_t>(18 + listPayload.size())); // Scroll setup block 7.
	for (uint8_t value : listPayload) bytes.push_back(value);
	for (uint8_t value : scrollPayload) bytes.push_back(value);
	return Format::FOwnedBuffer(std::move(bytes));
}

Format::FOwnedBuffer MakeEmptyMovieClipResource()
{
	std::vector<uint8_t> bytes;
	bytes.push_back(2); // Timing and frame blocks.
	bytes.push_back(1); // 16-bit offsets.
	AppendU16(bytes, 6);
	AppendU16(bytes, 15);
	AppendU32(bytes, 100); // 100 ms interval.
	bytes.push_back(0); // No swing.
	AppendU32(bytes, 0); // No repeat delay.
	AppendU16(bytes, 0); // No frames are needed for the loader type/lifetime test.
	return Format::FOwnedBuffer(std::move(bytes));
}

std::vector<uint8_t> MakeLoaderChildRecord(uint16_t urlStringIndex)
{
	std::vector<uint8_t> bytes;
	bytes.push_back(6); // Base through loader-specific blocks.
	bytes.push_back(1); // 16-bit offsets.
	AppendU16(bytes, 14); // Base setup block.
	for (int index = 0; index < 4; ++index) AppendU16(bytes, 0);
	const size_t loaderOffsetPosition = bytes.size();
	AppendU16(bytes, 0);

	bytes.push_back(static_cast<uint8_t>(Format::EWireObjectType::Loader));
	AppendU16(bytes, Format::kEmptyStringIndex); // No source item.
	AppendU16(bytes, Format::kEmptyStringIndex); // Current package.
	AppendU16(bytes, Format::kEmptyStringIndex); // Element id.
	AppendU16(bytes, Format::kEmptyStringIndex); // Element name.
	AppendU32(bytes, 0); AppendU32(bytes, 0); // Position.
	bytes.push_back(0); // No explicit size.
	bytes.push_back(0); // No size limits.
	bytes.push_back(0); // No scale.
	bytes.push_back(0); // No skew.
	bytes.push_back(0); // No pivot.
	AppendF32(bytes, 1.0f); // Alpha.
	AppendF32(bytes, 0.0f); // Rotation.
	bytes.push_back(1); // Visible.
	bytes.push_back(1); // Touchable.
	bytes.push_back(0); // Not grayed.
	bytes.push_back(0); // Normal blend.
	bytes.push_back(0); // No filter.
	AppendU16(bytes, Format::kEmptyStringIndex); // No custom data.

	const uint16_t loaderOffset = static_cast<uint16_t>(bytes.size());
	bytes[loaderOffsetPosition] = static_cast<uint8_t>(loaderOffset >> 8u);
	bytes[loaderOffsetPosition + 1] = static_cast<uint8_t>(loaderOffset);
	AppendU16(bytes, urlStringIndex);
	bytes.push_back(0); // Left align.
	bytes.push_back(0); // Top align.
	bytes.push_back(0); // No fill scaling.
	bytes.push_back(0); // Do not shrink only.
	bytes.push_back(0); // Do not auto-size.
	bytes.push_back(1); // Show error sign.
	bytes.push_back(1); // Playing.
	AppendU32(bytes, 0); // Frame zero.
	bytes.push_back(0); // No color override.
	bytes.push_back(0); // No fill method.
	return bytes;
}

std::vector<uint8_t> MakeComponentChildRecord(uint16_t sourceStringIndex)
{
	std::vector<uint8_t> bytes;
	bytes.push_back(1); // Base setup block only.
	bytes.push_back(1); // 16-bit offsets.
	AppendU16(bytes, 4);
	bytes.push_back(static_cast<uint8_t>(Format::EWireObjectType::Component));
	AppendU16(bytes, sourceStringIndex);
	AppendU16(bytes, Format::kEmptyStringIndex); // Current package.
	AppendU16(bytes, Format::kEmptyStringIndex); // Element id.
	AppendU16(bytes, Format::kEmptyStringIndex); // Element name.
	AppendU32(bytes, 0);
	AppendU32(bytes, 0); // Position.
	bytes.push_back(0); // No explicit size.
	bytes.push_back(0); // No size limits.
	bytes.push_back(0); // No scale.
	bytes.push_back(0); // No skew.
	bytes.push_back(0); // No pivot.
	AppendF32(bytes, 1.0f); // Alpha.
	AppendF32(bytes, 0.0f); // Rotation.
	bytes.push_back(1); // Visible.
	bytes.push_back(1); // Touchable.
	bytes.push_back(0); // Not grayed.
	bytes.push_back(0); // Normal blend.
	bytes.push_back(0); // No filter.
	AppendU16(bytes, Format::kEmptyStringIndex); // No custom data.
	return bytes;
}

Format::FOwnedBuffer MakeMinimalComponent(const std::vector<uint8_t>* pChildRecord = nullptr)
{
	std::vector<uint8_t> bytes;
	bytes.push_back(pChildRecord != nullptr ? 3 : 1);
	bytes.push_back(1); // 16-bit offsets.
	AppendU16(bytes, pChildRecord != nullptr ? 8 : 4); // Component header block.
	if (pChildRecord != nullptr)
	{
		AppendU16(bytes, 0); // No controller block.
		AppendU16(bytes, 21); // Child block follows the 13-byte component header.
	}
	AppendU32(bytes, 64); AppendU32(bytes, 32);
	bytes.push_back(0); // No size limits.
	bytes.push_back(0); // No pivot.
	bytes.push_back(0); // No margin.
	bytes.push_back(0); // Visible overflow.
	bytes.push_back(0); // No clip softness.
	if (pChildRecord != nullptr)
	{
		AppendU16(bytes, 1);
		AppendU16(bytes, static_cast<uint16_t>(pChildRecord->size()));
		for (uint8_t value : *pChildRecord)
		{
			bytes.push_back(value);
		}
	}
	return Format::FOwnedBuffer(std::move(bytes));
}

Format::FOwnedBuffer MakeSoftClippedComponent(float softnessX, float softnessY)
{
	std::vector<uint8_t> bytes;
	bytes.push_back(1);
	bytes.push_back(1); // 16-bit offsets.
	AppendU16(bytes, 4);
	AppendU32(bytes, 64); AppendU32(bytes, 32);
	bytes.push_back(0); // No size limits.
	bytes.push_back(0); // No pivot.
	bytes.push_back(0); // No margin.
	bytes.push_back(1); // Hidden overflow.
	bytes.push_back(1); // Clip softness follows.
	AppendF32(bytes, softnessX);
	AppendF32(bytes, softnessY);
	return Format::FOwnedBuffer(std::move(bytes));
}

float TriangleAreaSum(const CDrawList& drawList)
{
	float area = 0.0f;
	for (size_t index = 0; index + 2 < drawList.Indices().size(); index += 3)
	{
		const FVec2& a = drawList.Vertices()[drawList.Indices()[index]].position;
		const FVec2& b = drawList.Vertices()[drawList.Indices()[index + 1]].position;
		const FVec2& c = drawList.Vertices()[drawList.Indices()[index + 2]].position;
		area += std::fabs((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x)) * 0.5f;
	}
	return area;
}

Format::FOwnedBuffer MakeLinearVectorTransition(ETransitionActionType type,
	EEaseType ease = EEaseType::Linear, int16_t targetIndex = 0, int32_t repeat = 0,
	bool autoPlay = false, int32_t autoPlayTimes = 1, float autoPlayDelay = 0.0f)
{
	std::vector<uint8_t> record;
	record.push_back(4); // Four indexed blocks.
	record.push_back(1); // 16-bit offsets.
	AppendU16(record, 10);
	AppendU16(record, 20);
	AppendU16(record, 32);
	AppendU16(record, 42);
	record.push_back(static_cast<uint8_t>(type));
	AppendF32(record, 0.0f);
	AppendU16(record, static_cast<uint16_t>(targetIndex)); // Child index, or -1 for owner.
	AppendU16(record, 0xfffdu); // Empty label.
	record.push_back(1); // Tweened.
	AppendF32(record, 1.0f);
	record.push_back(static_cast<uint8_t>(ease));
	AppendU32(record, static_cast<uint32_t>(repeat));
	record.push_back(0); // No yoyo.
	AppendU16(record, 0xfffdu); // Empty end label.
	record.push_back(1);
	record.push_back(1);
	AppendF32(record, 10.0f);
	AppendF32(record, 20.0f);
	record.push_back(1);
	record.push_back(1);
	AppendF32(record, 110.0f);
	AppendF32(record, 220.0f);

	std::vector<uint8_t> bytes;
	AppendU16(bytes, 0); // Transition name string-table index.
	AppendU32(bytes, 0); // Options.
	bytes.push_back(autoPlay ? 1 : 0);
	AppendU32(bytes, static_cast<uint32_t>(autoPlayTimes));
	AppendF32(bytes, autoPlayDelay);
	AppendU16(bytes, 1); // Item count.
	AppendU16(bytes, static_cast<uint16_t>(record.size()));
	for (uint8_t value : record) bytes.push_back(value);
	return Format::FOwnedBuffer(std::move(bytes));
}

Format::FOwnedBuffer MakeLinearXyTransition()
{
	return MakeLinearVectorTransition(ETransitionActionType::XY);
}

Format::FOwnedBuffer MakeLinearMotionPathTransition()
{
	std::vector<uint8_t> record;
	record.push_back(4);
	record.push_back(1);
	AppendU16(record, 10);
	AppendU16(record, 20);
	AppendU16(record, 32);
	AppendU16(record, 43);
	record.push_back(static_cast<uint8_t>(ETransitionActionType::XY));
	AppendF32(record, 0.0f);
	AppendU16(record, 0);
	AppendU16(record, 0xfffdu);
	record.push_back(1);
	AppendF32(record, 1.0f);
	record.push_back(static_cast<uint8_t>(EEaseType::Linear));
	AppendU32(record, 0);
	record.push_back(0);
	AppendU16(record, 0xfffdu);
	record.push_back(1);
	record.push_back(1);
	AppendF32(record, 10.0f);
	AppendF32(record, 20.0f);
	record.push_back(0); // Package v2 XY values carry a percent-position flag.
	record.push_back(1);
	record.push_back(1);
	AppendF32(record, 110.0f);
	AppendF32(record, 220.0f);
	record.push_back(0); // Package v2 XY values carry a percent-position flag.
	AppendU32(record, 2);
	record.push_back(static_cast<uint8_t>(EMotionPathCurve::Straight));
	AppendF32(record, 0.0f);
	AppendF32(record, 0.0f);
	record.push_back(static_cast<uint8_t>(EMotionPathCurve::Straight));
	AppendF32(record, 100.0f);
	AppendF32(record, 50.0f);

	std::vector<uint8_t> bytes;
	AppendU16(bytes, 0);
	AppendU32(bytes, 0);
	bytes.push_back(0);
	AppendU32(bytes, 1);
	AppendF32(bytes, 0.0f);
	AppendU16(bytes, 1);
	AppendU16(bytes, static_cast<uint16_t>(record.size()));
	for (uint8_t value : record) bytes.push_back(value);
	return Format::FOwnedBuffer(std::move(bytes));
}

Format::FOwnedBuffer MakeThreePageController()
{
	std::vector<uint8_t> bytes;
	bytes.push_back(3); // Three indexed blocks.
	bytes.push_back(1); // 16-bit offsets.
	AppendU16(bytes, 8);  // Header block.
	AppendU16(bytes, 11); // Page block.
	AppendU16(bytes, 0);  // No action block.
	AppendU16(bytes, 0);  // Controller name.
	bytes.push_back(0);   // Auto radio group depth.
	AppendU16(bytes, 3);  // Page count.
	for (uint16_t index = 1; index <= 6; ++index)
		AppendU16(bytes, index);
	return Format::FOwnedBuffer(std::move(bytes));
}

Format::FOwnedBuffer MakeTwoPageControllerWithPlayAction()
{
	std::vector<uint8_t> bytes;
	bytes.push_back(3);
	bytes.push_back(1);
	AppendU16(bytes, 8);
	AppendU16(bytes, 11);
	AppendU16(bytes, 21);
	AppendU16(bytes, 0); // Controller name.
	bytes.push_back(0);
	AppendU16(bytes, 2);
	AppendU16(bytes, 1); AppendU16(bytes, 2);
	AppendU16(bytes, 3); AppendU16(bytes, 4);
	AppendU16(bytes, 1); // Action count.
	AppendU16(bytes, 20); // Action record size.
	bytes.push_back(0); // Play transition.
	AppendU16(bytes, 1); AppendU16(bytes, 1); // From p0.
	AppendU16(bytes, 1); AppendU16(bytes, 3); // To p1.
	AppendU16(bytes, 5); // Transition name.
	AppendU32(bytes, 1); // Play once.
	AppendF32(bytes, 0.0f);
	bytes.push_back(1); // Stop on exit.
	return Format::FOwnedBuffer(std::move(bytes));
}

Format::FOwnedBuffer MakeTwoPageControllerWithChangePageAction()
{
	std::vector<uint8_t> bytes;
	bytes.push_back(3);
	bytes.push_back(1);
	AppendU16(bytes, 8);
	AppendU16(bytes, 11);
	AppendU16(bytes, 21);
	AppendU16(bytes, 0); // Controller name.
	bytes.push_back(0);
	AppendU16(bytes, 2);
	AppendU16(bytes, 1); AppendU16(bytes, 2);
	AppendU16(bytes, 3); AppendU16(bytes, 4);
	AppendU16(bytes, 1); // Action count.
	AppendU16(bytes, 15); // Action record size.
	bytes.push_back(1); // Change page.
	AppendU16(bytes, 1); AppendU16(bytes, 1); // From p0.
	AppendU16(bytes, 1); AppendU16(bytes, 3); // To p1.
	AppendU16(bytes, Format::kEmptyStringIndex); // Same component.
	AppendU16(bytes, 5); // Target controller.
	AppendU16(bytes, 6); // Target page ID.
	return Format::FOwnedBuffer(std::move(bytes));
}

Format::FOwnedBuffer MakeVerticalPageScrollPane()
{
	std::vector<uint8_t> bytes;
	bytes.push_back(1); // Vertical.
	bytes.push_back(3); // Hidden scroll bars.
	AppendU32(bytes, 8); // Page mode.
	bytes.push_back(0); // No scroll-bar margin.
	for (int index = 0; index < 4; ++index)
		AppendU16(bytes, Format::kNullStringIndex); // No auxiliary resources.
	return Format::FOwnedBuffer(std::move(bytes));
}

Format::FOwnedBuffer MakeScrollPane(uint8_t scrollType, uint8_t display, uint32_t flags)
{
	std::vector<uint8_t> bytes;
	bytes.push_back(scrollType);
	bytes.push_back(display);
	AppendU32(bytes, flags);
	bytes.push_back(0); // No scroll-bar margin.
	for (int index = 0; index < 4; ++index)
		AppendU16(bytes, Format::kNullStringIndex); // No auxiliary resources.
	return Format::FOwnedBuffer(std::move(bytes));
}

Format::FOwnedBuffer MakeGearState(uint16_t pageStringIndex,
	const std::vector<uint8_t>& state, bool tween = false)
{
	std::vector<uint8_t> bytes;
	AppendU16(bytes, 0); // Controller index.
	AppendU16(bytes, 1); // One page state.
	AppendU16(bytes, pageStringIndex);
	for (uint8_t value : state) bytes.push_back(value);
	bytes.push_back(0); // No explicit default state.
	bytes.push_back(tween ? 1 : 0);
	if (tween)
	{
		bytes.push_back(static_cast<uint8_t>(EEaseType::Linear));
		AppendF32(bytes, 0.5f);
		AppendF32(bytes, 0.0f);
	}
	return Format::FOwnedBuffer(std::move(bytes));
}

Format::FOwnedBuffer MakeDisplayGear(uint16_t pageStringIndex)
{
	std::vector<uint8_t> bytes;
	AppendU16(bytes, 0); // Controller index.
	AppendU16(bytes, 1); // One visible page.
	AppendU16(bytes, pageStringIndex);
	bytes.push_back(0); // No tween config.
	return Format::FOwnedBuffer(std::move(bytes));
}
}

FGUI_TEST(DisplayTransformCombinesParentAndChild)
{
	auto parent = std::make_shared<CContainer>();
	auto child = std::make_shared<CDisplayObject>();
	parent->SetPosition({ 10.0f, 20.0f });
	parent->SetScale({ 2.0f, 3.0f });
	child->SetPosition({ 4.0f, 5.0f });
	child->SetSize({ 8.0f, 6.0f });
	FGUI_REQUIRE(parent->AddChild(child));
	const FRect bounds = child->WorldBounds();
	FGUI_CHECK(Near(bounds.x, 18.0f));
	FGUI_CHECK(Near(bounds.y, 35.0f));
	FGUI_CHECK(Near(bounds.width, 16.0f));
	FGUI_CHECK(Near(bounds.height, 18.0f));
}

FGUI_TEST(ChildWorldTransformTracksParentChangesAfterInitialEvaluation)
{
	auto parent = std::make_shared<CContainer>();
	auto child = std::make_shared<CDisplayObject>();
	child->SetPosition({ 4.0f, 5.0f });
	child->SetSize({ 8.0f, 6.0f });
	FGUI_REQUIRE(parent->AddChild(child));
	FGUI_CHECK(Near(child->WorldBounds().x, 4.0f));
	parent->SetPosition({ 20.0f, 30.0f });
	const FRect movedBounds = child->WorldBounds();
	FGUI_CHECK(Near(movedBounds.x, 24.0f));
	FGUI_CHECK(Near(movedBounds.y, 35.0f));
}

FGUI_TEST(PivotTransformAndResizeMatchFairyGuiAnchorSemantics)
{
	CUIContext context({});
	CGImage object(context);
	object.SetSize(100.0f, 50.0f);
	object.SetPosition(10.0f, 20.0f);
	object.SetPivot(0.5f, 0.5f, false);
	FRect bounds = object.DisplayObject()->WorldBounds();
	FGUI_CHECK(Near(bounds.x, 10.0f));
	FGUI_CHECK(Near(bounds.y, 20.0f));
	object.SetSize(120.0f, 70.0f);
	FGUI_CHECK(Near(object.Position().x, 0.0f));
	FGUI_CHECK(Near(object.Position().y, 10.0f));
	bounds = object.DisplayObject()->WorldBounds();
	FGUI_CHECK(Near(bounds.x, 0.0f));
	FGUI_CHECK(Near(bounds.y, 10.0f));

	object.SetSize(100.0f, 50.0f);
	object.SetPosition(60.0f, 45.0f);
	object.SetPivot(0.5f, 0.5f, true);
	bounds = object.DisplayObject()->WorldBounds();
	FGUI_CHECK(Near(bounds.x, 10.0f));
	FGUI_CHECK(Near(bounds.y, 20.0f));
	FGUI_CHECK(Near(object.XMin(), 10.0f));
	FGUI_CHECK(Near(object.YMin(), 20.0f));
}

FGUI_TEST(ComponentChildIdIndexTracksRenameDuplicateAndRemoval)
{
	CUIContext context({});
	auto parent = std::make_unique<CGComponent>(context);
	auto first = std::make_unique<CGComponent>(context);
	first->SetId("child-a");
	CGObject* pFirst = first.get();
	FGUI_REQUIRE(parent->AddChild(std::move(first)));
	FGUI_CHECK(parent->FindChildById("child-a") == pFirst);

	pFirst->SetId("shared-id");
	FGUI_CHECK(parent->FindChildById("child-a") == nullptr);
	FGUI_CHECK(parent->FindChildById("shared-id") == pFirst);

	auto second = std::make_unique<CGComponent>(context);
	second->SetId("shared-id");
	CGObject* pSecond = second.get();
	FGUI_REQUIRE(parent->AddChild(std::move(second)));
	FGUI_CHECK(parent->FindChildById("shared-id") == pFirst);

	std::unique_ptr<CGObject> removed = parent->RemoveChild(pFirst);
	FGUI_REQUIRE(removed != nullptr);
	FGUI_CHECK(parent->FindChildById("shared-id") == pSecond);
	removed->Dispose();
	removed.reset();
	parent->Dispose();
	parent.reset();
	FGUI_CHECK(context.Objects().LiveCount() == 0u);
}

FGUI_TEST(RelationsApplyTargetPivotAndRejectDependencyCycles)
{
	CUIContext context({});
	CGComponent parent(context);
	auto target = std::make_unique<CGImage>(context);
	auto dependent = std::make_unique<CGImage>(context);
	CGImage* const pTarget = target.get();
	CGImage* const pDependent = dependent.get();
	pTarget->SetSize(100.0f, 40.0f);
	pTarget->SetPosition(200.0f, 50.0f);
	pTarget->SetPivot(0.5f, 0.0f, true);
	pDependent->SetSize(20.0f, 20.0f);
	pDependent->SetPosition(150.0f, 50.0f);
	FGUI_REQUIRE(parent.AddChild(std::move(target)));
	FGUI_REQUIRE(parent.AddChild(std::move(dependent)));
	FGUI_REQUIRE(pDependent->Relations().Add(*pTarget, ERelationType::RightRight));
	pTarget->SetSize(200.0f, 40.0f);
	FGUI_REQUIRE(parent.ResolveRelations());
	FGUI_CHECK(Near(pDependent->Position().x, 200.0f));

	auto first = std::make_unique<CGImage>(context);
	auto second = std::make_unique<CGImage>(context);
	CGImage* const pFirst = first.get();
	CGImage* const pSecond = second.get();
	FGUI_REQUIRE(parent.AddChild(std::move(first)));
	FGUI_REQUIRE(parent.AddChild(std::move(second)));
	FGUI_REQUIRE(pFirst->Relations().Add(*pSecond, ERelationType::LeftLeft));
	FGUI_REQUIRE(pSecond->Relations().Add(*pFirst, ERelationType::LeftLeft));
	FGUI_CHECK(parent.HasRelationCycle());
	FGUI_CHECK(!parent.ResolveRelations());
}

FGUI_TEST(RelationsAllowCrossAxisDependenciesUsedByRightAlignedChatItems)
{
	CUIContext context({});
	CGComponent message(context);
	message.SetSize(900.0f, 90.0f);

	auto bubble = std::make_unique<CGImage>(context);
	CGImage* const pBubble = bubble.get();
	pBubble->SetPosition(111.0f, 5.0f);
	pBubble->SetSize(700.0f, 55.0f);
	FGUI_REQUIRE(message.AddChild(std::move(bubble)));

	auto text = std::make_unique<CGTextField>(context);
	CGTextField* const pText = text.get();
	pText->SetPosition(124.0f, 18.0f);
	pText->SetSize(663.0f, 28.0f);
	FGUI_REQUIRE(message.AddChild(std::move(text)));

	FGUI_REQUIRE(message.Relations().Add(*pBubble, ERelationType::Height));
	FGUI_REQUIRE(pBubble->Relations().Add(*pText, ERelationType::Width));
	FGUI_REQUIRE(pBubble->Relations().Add(*pText, ERelationType::Height));
	FGUI_REQUIRE(pBubble->Relations().Add(message, ERelationType::RightRight));
	FGUI_REQUIRE(pText->Relations().Add(message, ERelationType::RightRight));

	pText->SetSize(100.0f, 28.0f);
	FGUI_CHECK(!message.HasRelationCycle());
	FGUI_REQUIRE(message.ResolveRelations());
	FGUI_CHECK(Near(pBubble->Size().x, 137.0f));
	FGUI_CHECK(Near(pBubble->Position().x + pBubble->Size().x, 811.0f));
	FGUI_CHECK(Near(pText->Position().x + pText->Size().x, 787.0f));
}

FGUI_TEST(RelationsToParentIgnoreParentStagePositionChanges)
{
	CUIContext context({});
	CGComponent parent(context);
	parent.SetSize(200.0f, 200.0f);

	auto group = std::make_unique<CGGroup>(context);
	CGGroup* const pGroup = group.get();
	pGroup->SetPosition(55.0f, 60.0f);
	pGroup->SetSize(90.0f, 80.0f);
	FGUI_REQUIRE(parent.AddChild(std::move(group)));

	auto member = std::make_unique<CGImage>(context);
	CGImage* const pMember = member.get();
	pMember->SetPosition(55.0f, 60.0f);
	pMember->SetSize(90.0f, 80.0f);
	pMember->SetGroup(pGroup);
	FGUI_REQUIRE(parent.AddChild(std::move(member)));
	FGUI_REQUIRE(pGroup->Relations().Add(parent, ERelationType::CenterCenter));
	FGUI_REQUIRE(pGroup->Relations().Add(parent, ERelationType::MiddleMiddle));

	parent.SetPosition(350.0f, 100.0f);
	FGUI_REQUIRE(parent.ResolveRelations());
	FGUI_CHECK(Near(pGroup->Position().x, 55.0f));
	FGUI_CHECK(Near(pGroup->Position().y, 60.0f));
	FGUI_CHECK(Near(pMember->Position().x, 55.0f));
	FGUI_CHECK(Near(pMember->Position().y, 60.0f));
}

FGUI_TEST(RelationsSkipAChildDisposedBetweenUpdateBoundaries)
{
	CUIContext context({});
	CGComponent root(context);
	auto child = std::make_unique<CGComponent>(context);
	CGComponent* const pChild = child.get();
	FGUI_REQUIRE(root.AddChild(std::move(child)));
	FGUI_REQUIRE(root.ChildCount() == 1u);

	// Transition completion callbacks may dispose a root child after the
	// frame's first collection pass and before relation resolution.
	pChild->Dispose();
	FGUI_REQUIRE(pChild->IsDisposed());
	FGUI_REQUIRE(root.ChildCount() == 1u);
	FGUI_REQUIRE(root.ResolveRelations());
	FGUI_CHECK(root.CollectDisposedChildren() == 1u);
	FGUI_CHECK(root.ChildCount() == 0u);
}

FGUI_TEST(GearsApplyAnimationFontColorAndReleaseTweenDisplayLocks)
{
	CUIContext context({});
	CGComponent parent(context);
	Format::FPackageData package;
	package.header.version = 1;
	package.stringTable = { "controller", "p0", "Page 0", "p1", "Page 1", "p2", "Page 2" };
	auto controller = std::make_unique<CController>(parent);
	Format::FOwnedBuffer controllerData = MakeThreePageController();
	FGUI_REQUIRE(controller->Setup(controllerData.View(), package));
	CController* const pController = controller.get();
	FGUI_REQUIRE(parent.AddController(std::move(controller)));

	auto loader = std::make_unique<CGLoader>(context);
	CGLoader* const pLoader = loader.get();
	FGUI_REQUIRE(parent.AddChild(std::move(loader)));
	std::vector<uint8_t> animationState{ 0 };
	AppendU32(animationState, 7);
	auto animationGear = std::make_unique<CGear>(*pLoader, 5);
	Format::FOwnedBuffer animationData = MakeGearState(3, animationState);
	Format::CByteBuffer animationBuffer(animationData.View());
	animationBuffer.SetStringTable(&package.stringTable);
	FGUI_REQUIRE(animationGear->Setup(animationBuffer, package));
	FGUI_REQUIRE(pLoader->AddGear(std::move(animationGear)));

	auto text = std::make_unique<CGTextField>(context);
	CGTextField* const pText = text.get();
	FGUI_REQUIRE(parent.AddChild(std::move(text)));
	std::vector<uint8_t> fontState;
	AppendU32(fontState, 42);
	auto fontGear = std::make_unique<CGear>(*pText, 9);
	Format::FOwnedBuffer fontData = MakeGearState(3, fontState);
	Format::CByteBuffer fontBuffer(fontData.View());
	fontBuffer.SetStringTable(&package.stringTable);
	FGUI_REQUIRE(fontGear->Setup(fontBuffer, package));
	FGUI_REQUIRE(pText->AddGear(std::move(fontGear)));
	std::vector<uint8_t> colorState;
	AppendU32(colorState, 0x11223344u);
	AppendU32(colorState, 0x55667788u);
	auto colorGear = std::make_unique<CGear>(*pText, 4);
	Format::FOwnedBuffer colorData = MakeGearState(3, colorState);
	Format::CByteBuffer colorBuffer(colorData.View());
	colorBuffer.SetStringTable(&package.stringTable);
	FGUI_REQUIRE(colorGear->Setup(colorBuffer, package));
	FGUI_REQUIRE(pText->AddGear(std::move(colorGear)));

	auto moving = std::make_unique<CGImage>(context);
	CGImage* const pMoving = moving.get();
	FGUI_REQUIRE(parent.AddChild(std::move(moving)));
	auto displayGear = std::make_unique<CGear>(*pMoving, 0);
	Format::FOwnedBuffer displayData = MakeDisplayGear(1);
	Format::CByteBuffer displayBuffer(displayData.View());
	displayBuffer.SetStringTable(&package.stringTable);
	FGUI_REQUIRE(displayGear->Setup(displayBuffer, package));
	FGUI_REQUIRE(pMoving->AddGear(std::move(displayGear)));
	std::vector<uint8_t> xyState;
	AppendU32(xyState, 100);
	AppendU32(xyState, 50);
	auto xyGear = std::make_unique<CGear>(*pMoving, 1);
	Format::FOwnedBuffer xyData = MakeGearState(3, xyState, true);
	Format::CByteBuffer xyBuffer(xyData.View());
	xyBuffer.SetStringTable(&package.stringTable);
	FGUI_REQUIRE(xyGear->Setup(xyBuffer, package));
	FGUI_REQUIRE(pMoving->AddGear(std::move(xyGear)));

	FGUI_REQUIRE(pController->SetSelectedIndex(1));
	FGUI_CHECK(!pLoader->IsPlaying());
	FGUI_CHECK(pLoader->Frame() == 7);
	FGUI_CHECK(Near(pText->TextNode()->FontSize(), 42.0f));
	FGUI_CHECK(Near(pText->Color().r, 0x11 / 255.0f));
	FGUI_CHECK(Near(pText->TextNode()->OutlineColor().g, 0x66 / 255.0f));
	FGUI_CHECK(pMoving->DisplayLockCount() == 1);
	FGUI_CHECK(pMoving->DisplayObject()->IsVisible());
	context.Update(0.5f);
	FGUI_CHECK(pMoving->DisplayLockCount() == 0);
	FGUI_CHECK(!pMoving->DisplayObject()->IsVisible());
	FGUI_CHECK(Near(pMoving->Position().x, 100.0f));
}

FGUI_TEST(ControllerPlayTransitionActionStartsAndStopsNamedTransition)
{
	CUIContext context({});
	CGComponent parent(context);
	auto child = std::make_unique<CGImage>(context);
	CGObject* const pChild = child.get();
	FGUI_REQUIRE(parent.AddChild(std::move(child)));

	Format::FPackageData transitionPackage;
	transitionPackage.header.version = 1;
	transitionPackage.stringTable.push_back("move");
	auto transition = std::make_unique<CTransition>(parent);
	Format::FOwnedBuffer transitionData = MakeLinearXyTransition();
	FGUI_REQUIRE(transition->Setup(transitionData.View(), transitionPackage));
	FGUI_REQUIRE(parent.AddTransition(std::move(transition)));

	Format::FPackageData controllerPackage;
	controllerPackage.header.version = 1;
	controllerPackage.stringTable = {
		"primary", "p0", "Page 0", "p1", "Page 1", "move"
	};
	auto controller = std::make_unique<CController>(parent);
	Format::FOwnedBuffer controllerData = MakeTwoPageControllerWithPlayAction();
	FGUI_REQUIRE(controller->Setup(controllerData.View(), controllerPackage));
	CController* const pController = controller.get();
	FGUI_REQUIRE(parent.AddController(std::move(controller)));

	FGUI_REQUIRE(pController->SetSelectedIndex(1));
	FGUI_CHECK(context.Transitions().ActiveCount() == 1u);
	context.Update(0.25f);
	FGUI_CHECK(Near(pChild->Position().x, 35.0f));
	FGUI_CHECK(Near(pChild->Position().y, 70.0f));
	FGUI_REQUIRE(pController->SetSelectedIndex(0));
	FGUI_CHECK(context.Transitions().ActiveCount() == 0u);
	context.Update(1.0f);
	FGUI_CHECK(Near(pChild->Position().x, 35.0f));
	FGUI_CHECK(Near(pChild->Position().y, 70.0f));
}

FGUI_TEST(ControllerChangePageActionTargetsSiblingControllerById)
{
	CUIContext context({});
	CGComponent parent(context);
	Format::FPackageData secondaryPackage;
	secondaryPackage.header.version = 1;
	secondaryPackage.stringTable = {
		"secondary", "s0", "State 0", "s1", "State 1", "s2", "State 2"
	};
	auto secondary = std::make_unique<CController>(parent);
	Format::FOwnedBuffer secondaryData = MakeThreePageController();
	FGUI_REQUIRE(secondary->Setup(secondaryData.View(), secondaryPackage));
	CController* const pSecondary = secondary.get();
	FGUI_REQUIRE(parent.AddController(std::move(secondary)));

	Format::FPackageData primaryPackage;
	primaryPackage.header.version = 1;
	primaryPackage.stringTable = {
		"primary", "p0", "Page 0", "p1", "Page 1", "secondary", "s1"
	};
	auto primary = std::make_unique<CController>(parent);
	Format::FOwnedBuffer primaryData = MakeTwoPageControllerWithChangePageAction();
	FGUI_REQUIRE(primary->Setup(primaryData.View(), primaryPackage));
	CController* const pPrimary = primary.get();
	FGUI_REQUIRE(parent.AddController(std::move(primary)));

	FGUI_CHECK(pSecondary->SelectedIndex() == 0);
	FGUI_REQUIRE(pPrimary->SetSelectedIndex(1));
	FGUI_CHECK(pSecondary->SelectedIndex() == 1);
	FGUI_CHECK(!pPrimary->IsChanging());
	FGUI_CHECK(!pSecondary->IsChanging());
}

FGUI_TEST(GObjectSizeLimitsClampEverySubsequentLayoutWrite)
{
	CUIContext context({});
	CGImage image(context);
	image.SetSize(80.0f, 40.0f);
	image.SetSizeLimits(100.0f, 300.0f, 50.0f, 200.0f);
	FGUI_CHECK(Near(image.Size().x, 100.0f));
	FGUI_CHECK(Near(image.Size().y, 50.0f));
	image.SetSize(500.0f, 500.0f);
	FGUI_CHECK(Near(image.Size().x, 300.0f));
	FGUI_CHECK(Near(image.Size().y, 200.0f));
	image.SetSizeLimits(0.0f, 0.0f, 0.0f, 0.0f);
	image.SetSize(500.0f, 400.0f);
	FGUI_CHECK(Near(image.Size().x, 500.0f));
	FGUI_CHECK(Near(image.Size().y, 400.0f));
}

FGUI_TEST(TweenManagerAppliesDelayRepeatYoyoAndInvalidatesHandles)
{
	CUIContext context({});
	auto object = std::make_unique<CGImage>(context);
	FTweenSpec spec;
	spec.target = object->GetHandle();
	spec.property = ETweenProperty::XY;
	spec.from = { 0.0f, 10.0f };
	spec.to = { 100.0f, 30.0f };
	spec.delay = 0.25f;
	spec.duration = 1.0f;
	spec.repeat = 1;
	spec.yoyo = true;
	spec.ease = EEaseType::Linear;
	int completionCount = 0;
	spec.onComplete = [&completionCount](STweenHandle) { ++completionCount; };
	const STweenHandle handle = context.Tweens().Add(std::move(spec));
	context.Update(0.2f);
	FGUI_CHECK(Near(object->Position().x, 0.0f));
	context.Update(0.55f);
	FGUI_CHECK(Near(object->Position().x, 50.0f));
	context.Update(1.0f);
	FGUI_CHECK(Near(object->Position().x, 50.0f));
	context.Update(0.5f);
	FGUI_CHECK(Near(object->Position().x, 0.0f));
	FGUI_CHECK(completionCount == 1);
	FGUI_CHECK(!context.Tweens().IsActive(handle));
}

FGUI_TEST(TweenManagerCancelsWhenGenerationTargetIsDisposed)
{
	CUIContext context({});
	auto object = std::make_unique<CGImage>(context);
	FTweenSpec spec;
	spec.target = object->GetHandle();
	spec.property = ETweenProperty::Alpha;
	spec.from.x = 1.0f;
	spec.to.x = 0.0f;
	spec.duration = 1.0f;
	const STweenHandle handle = context.Tweens().Add(std::move(spec));
	object->Dispose();
	context.Update(0.1f);
	FGUI_CHECK(!context.Tweens().IsActive(handle));
	FGUI_CHECK(context.Tweens().ActiveCount() == 0);
}

FGUI_TEST(MotionPathEvaluatesStraightQuadraticCubicAndSplineCurves)
{
	CMotionPath path;
	FGUI_REQUIRE(path.Create({
		{ { 0.0f, 0.0f }, {}, {}, EMotionPathCurve::Straight },
		{ { 100.0f, 50.0f }, {}, {}, EMotionPathCurve::Straight } }));
	FGUI_CHECK(Near(path.PointAt(0.5f).x, 50.0f));
	FGUI_CHECK(Near(path.PointAt(0.5f).y, 25.0f));

	FGUI_REQUIRE(path.Create({
		{ { 0.0f, 0.0f }, { 50.0f, 100.0f }, {}, EMotionPathCurve::Bezier },
		{ { 100.0f, 0.0f }, {}, {}, EMotionPathCurve::Straight } }));
	FGUI_CHECK(Near(path.PointAt(0.5f).x, 50.0f));
	FGUI_CHECK(Near(path.PointAt(0.5f).y, 50.0f));

	FGUI_REQUIRE(path.Create({
		{ { 0.0f, 0.0f }, { 0.0f, 100.0f }, { 100.0f, 100.0f }, EMotionPathCurve::CubicBezier },
		{ { 100.0f, 0.0f }, {}, {}, EMotionPathCurve::Straight } }));
	FGUI_CHECK(Near(path.PointAt(0.5f).x, 50.0f));
	FGUI_CHECK(Near(path.PointAt(0.5f).y, 75.0f));

	FGUI_REQUIRE(path.Create({
		{ { 0.0f, 0.0f }, {}, {}, EMotionPathCurve::CatmullRomSpline },
		{ { 50.0f, 100.0f }, {}, {}, EMotionPathCurve::CatmullRomSpline },
		{ { 100.0f, 0.0f }, {}, {}, EMotionPathCurve::Straight } }));
	FGUI_CHECK(Near(path.PointAt(0.0f).x, 0.0f));
	FGUI_CHECK(Near(path.PointAt(1.0f).x, 100.0f));
}

FGUI_TEST(MotionPathRejectsUnknownCurveTypesAndClearsPreviousGeometry)
{
	CMotionPath path;
	FGUI_REQUIRE(path.Create({
		{ { 0.0f, 0.0f }, {}, {}, EMotionPathCurve::Straight },
		{ { 10.0f, 10.0f }, {}, {}, EMotionPathCurve::Straight } }));
	FGUI_CHECK(!path.Create({
		{ { 0.0f, 0.0f }, {}, {}, static_cast<EMotionPathCurve>(0xffu) },
		{ { 10.0f, 10.0f }, {}, {}, EMotionPathCurve::Straight } }));
	FGUI_CHECK(path.Empty());
}

FGUI_TEST(TransitionMatchesDeterministicFixedTimeSamples)
{
	CUIContext context({});
	CGComponent owner(context);
	auto child = std::make_unique<CGImage>(context);
	CGObject* pChild = child.get();
	FGUI_REQUIRE(owner.AddChild(std::move(child)));
	Format::FPackageData package;
	package.header.version = 1;
	package.stringTable.push_back("move");
	Format::FOwnedBuffer transitionData = MakeLinearXyTransition();
	CTransition transition(owner);
	auto setup = transition.Setup(transitionData.View(), package);
	FGUI_REQUIRE(setup);
	FGUI_CHECK(transition.Name() == "move");
	FGUI_CHECK(Near(transition.Duration(), 1.0f));
	const SFairyGuiTransitionHandle handle = transition.Play();
	FGUI_REQUIRE(handle.IsValid());
	FGUI_CHECK(context.Transitions().IsActive(handle));
	context.Update(0.25f);
	FGUI_CHECK(Near(pChild->Position().x, 35.0f));
	FGUI_CHECK(Near(pChild->Position().y, 70.0f));
	context.Update(0.25f);
	FGUI_CHECK(Near(pChild->Position().x, 60.0f));
	FGUI_CHECK(Near(pChild->Position().y, 120.0f));
	context.Update(0.5f);
	FGUI_CHECK(Near(pChild->Position().x, 110.0f));
	FGUI_CHECK(Near(pChild->Position().y, 220.0f));
	FGUI_CHECK(!context.Transitions().IsActive(handle));
}

FGUI_TEST(InfiniteTransitionRemainsActiveUntilExplicitlyStopped)
{
	CUIContext context({});
	CGComponent owner(context);
	auto child = std::make_unique<CGImage>(context);
	FGUI_REQUIRE(owner.AddChild(std::move(child)));
	Format::FPackageData package;
	package.header.version = 1;
	package.stringTable.push_back("loop");
	Format::FOwnedBuffer transitionData = MakeLinearVectorTransition(
		ETransitionActionType::XY, EEaseType::Linear, 0, -1);
	CTransition transition(owner);
	FGUI_REQUIRE(transition.Setup(transitionData.View(), package));
	int completionCount = 0;
	owner.AddEventListener(EFairyGuiEventId::TransitionComplete,
		&IncrementEventCount, &completionCount);
	const SFairyGuiTransitionHandle handle = transition.Play();
	FGUI_REQUIRE(handle.IsValid());

	context.Update(3.25f);
	FGUI_CHECK(context.Transitions().IsActive(handle));
	FGUI_CHECK(completionCount == 0);

	transition.Stop(handle);
	FGUI_CHECK(!context.Transitions().IsActive(handle));
	FGUI_CHECK(completionCount == 0);
}

FGUI_TEST(InfiniteAutoPlayTransitionRemainsActiveAndKeepsAnimating)
{
	CUIContext context({});
	CGComponent owner(context);
	auto child = std::make_unique<CGImage>(context);
	CGImage* const pChild = child.get();
	FGUI_REQUIRE(owner.AddChild(std::move(child)));
	Format::FPackageData package;
	package.header.version = 1;
	package.stringTable.push_back("loop");
	Format::FOwnedBuffer transitionData = MakeLinearVectorTransition(
		ETransitionActionType::XY, EEaseType::Linear, 0, 0, true, -1);
	CTransition transition(owner);
	FGUI_REQUIRE(transition.Setup(transitionData.View(), package));
	transition.StartAutoPlay();
	FGUI_REQUIRE(context.Transitions().ActiveCount() == 1u);

	context.Update(0.5f);
	FGUI_CHECK(Near(pChild->Position().x, 60.0f));
	FGUI_CHECK(Near(pChild->Position().y, 120.0f));
	context.Update(3.0f);
	FGUI_CHECK(context.Transitions().ActiveCount() == 1u);
	transition.StopAll();
	FGUI_CHECK(context.Transitions().ActiveCount() == 0u);
}

FGUI_TEST(TransitionOwnerXyValuesRemainRelativeToEachOwnersLayoutPosition)
{
	CUIContext context({});
	Format::FPackageData package;
	package.header.version = 1;
	package.stringTable.push_back("move");
	Format::FOwnedBuffer transitionData = MakeLinearVectorTransition(
		ETransitionActionType::XY, EEaseType::Linear, -1);

	CGComponent first(context);
	first.SetPosition(35.0f, 140.0f);
	CTransition firstTransition(first);
	FGUI_REQUIRE(firstTransition.Setup(transitionData.View(), package));
	FGUI_REQUIRE(firstTransition.Play().IsValid());

	CGComponent second(context);
	second.SetPosition(80.0f, 300.0f);
	CTransition secondTransition(second);
	FGUI_REQUIRE(secondTransition.Setup(transitionData.View(), package));
	FGUI_REQUIRE(secondTransition.Play().IsValid());

	context.Update(1.0f);
	FGUI_CHECK(Near(first.Position().x, 145.0f));
	FGUI_CHECK(Near(first.Position().y, 360.0f));
	FGUI_CHECK(Near(second.Position().x, 190.0f));
	FGUI_CHECK(Near(second.Position().y, 520.0f));
}

FGUI_TEST(TransitionCompletionRetiresItsHandleBeforeReentrantOwnerDisposal)
{
	CUIContext context({});
	CGComponent owner(context);
	auto child = std::make_unique<CGImage>(context);
	FGUI_REQUIRE(owner.AddChild(std::move(child)));
	Format::FPackageData package;
	package.header.version = 1;
	package.stringTable.push_back("move");
	CTransition transition(owner);
	Format::FOwnedBuffer transitionData = MakeLinearXyTransition();
	FGUI_REQUIRE(transition.Setup(transitionData.View(), package));
	int completionCount = 0;
	std::pair<CGObject*, int*> state{ &owner, &completionCount };
	owner.AddEventListener(EFairyGuiEventId::TransitionComplete,
		&DisposeOnTransitionComplete, &state);
	const SFairyGuiTransitionHandle handle = transition.Play();
	FGUI_REQUIRE(handle.IsValid());
	context.Update(1.0f);
	FGUI_CHECK(completionCount == 1);
	FGUI_CHECK(owner.IsDisposed());
	FGUI_CHECK(!context.Transitions().IsActive(handle));
	FGUI_CHECK(context.Transitions().ActiveCount() == 0u);
}

FGUI_TEST(PackageReloadKeepsHandleStableAndRetainsLiveImmutableSnapshot)
{
	CPackageRegistry registry;
	Format::FPackageData original;
	original.header.version = 1;
	original.header.id = "RELOAD01";
	original.header.name = "ReloadPackage";
	const SFairyGuiPackageHandle handle = registry.Add("ui/reload.fui", std::move(original));
	FGUI_REQUIRE(handle.IsValid());
	const std::shared_ptr<CUIPackage> retained = registry.Acquire(handle);
	FGUI_REQUIRE(retained != nullptr);

	Format::FPackageData replacement;
	replacement.header.version = 2;
	replacement.header.id = "RELOAD01";
	replacement.header.name = "ReloadPackage";
	FGUI_REQUIRE(registry.Replace(handle, std::move(replacement)));
	FGUI_REQUIRE(registry.Resolve(handle) != nullptr);
	FGUI_CHECK(registry.Resolve(handle)->Data().header.version == 2);
	FGUI_CHECK(retained->Data().header.version == 1);

	Format::FPackageData incompatible;
	incompatible.header.version = 3;
	incompatible.header.id = "OTHER001";
	incompatible.header.name = "ReloadPackage";
	FGUI_CHECK(!registry.Replace(handle, std::move(incompatible)));
	FGUI_CHECK(registry.Resolve(handle)->Data().header.version == 2);
}

FGUI_TEST(TransitionCompletionCanUnloadItsPackageWhileOwnerRetainsMetadata)
{
	CUIContext context({});
	CPackageRegistry registry;
	Format::FPackageData packageData;
	packageData.header.id = "TRANS001";
	packageData.header.name = "TransitionPackage";
	const SFairyGuiPackageHandle packageHandle = registry.Add(
		"ui/transition.fui", std::move(packageData));
	FGUI_REQUIRE(packageHandle.IsValid());
	std::shared_ptr<CUIPackage> package = registry.Acquire(packageHandle);
	FGUI_REQUIRE(package != nullptr);
	std::weak_ptr<CUIPackage> weakPackage = package;
	CGComponent owner(context);
	owner.SetPackageOwner(package);
	package.reset();
	auto child = std::make_unique<CGImage>(context);
	FGUI_REQUIRE(owner.AddChild(std::move(child)));
	Format::FPackageData transitionPackage;
	transitionPackage.header.version = 1;
	transitionPackage.stringTable.push_back("move");
	CTransition transition(owner);
	Format::FOwnedBuffer transitionData = MakeLinearXyTransition();
	FGUI_REQUIRE(transition.Setup(transitionData.View(), transitionPackage));
	FUnloadOnTransitionCompleteState state{ &registry, packageHandle };
	owner.AddEventListener(EFairyGuiEventId::TransitionComplete,
		&UnloadPackageOnTransitionComplete, &state);
	const SFairyGuiTransitionHandle transitionHandle = transition.Play();
	FGUI_REQUIRE(transitionHandle.IsValid());
	context.Update(1.0f);
	FGUI_CHECK(state.calls == 1);
	FGUI_CHECK(state.removed);
	FGUI_CHECK(registry.Resolve(packageHandle) == nullptr);
	FGUI_CHECK(owner.PackageOwner() != nullptr);
	FGUI_CHECK(!weakPackage.expired());
	FGUI_CHECK(!context.Transitions().IsActive(transitionHandle));
	owner.Dispose();
	FGUI_CHECK(weakPackage.expired());
}

FGUI_TEST(TransitionMatchesPinnedUpstreamQuadOutOracle)
{
	const std::string oracle = LoadTestText("Differential/transition_oracle_v1.json");
	FGUI_REQUIRE(oracle.find("94fa2231db6814ce26631823ea6f2fafc442eb0c") != std::string::npos);
	FGUI_REQUIRE(oracle.find("6550f86e9816617c92db7688c1f6326a33c8b23942133accfded8887bc067ed3")
		!= std::string::npos);
	const std::vector<float> times = ReadJsonFieldValues(oracle, "time");
	const std::vector<float> xValues = ReadJsonFieldValues(oracle, "x");
	const std::vector<float> yValues = ReadJsonFieldValues(oracle, "y");
	FGUI_REQUIRE(times.size() == 5);
	FGUI_REQUIRE(xValues.size() == times.size());
	FGUI_REQUIRE(yValues.size() == times.size());

	CUIContext context({});
	CGComponent owner(context);
	auto child = std::make_unique<CGImage>(context);
	CGObject* pChild = child.get();
	FGUI_REQUIRE(owner.AddChild(std::move(child)));
	Format::FPackageData package;
	package.header.version = 1;
	package.stringTable.push_back("move");
	Format::FOwnedBuffer transitionData = MakeLinearVectorTransition(
		ETransitionActionType::XY, EEaseType::QuadOut);
	CTransition transition(owner);
	FGUI_REQUIRE(transition.Setup(transitionData.View(), package));
	FGUI_REQUIRE(transition.Play().IsValid());
	float previousTime = 0.0f;
	for (size_t index = 0; index < times.size(); ++index)
	{
		context.Update(times[index] - previousTime);
		FGUI_CHECK(Near(pChild->Position().x, xValues[index]));
		FGUI_CHECK(Near(pChild->Position().y, yValues[index]));
		previousTime = times[index];
	}
}

FGUI_TEST(TransitionVersionTwoMotionPathOffsetsTheTweenStartValue)
{
	CUIContext context({});
	CGComponent owner(context);
	auto child = std::make_unique<CGImage>(context);
	CGObject* const pChild = child.get();
	FGUI_REQUIRE(owner.AddChild(std::move(child)));
	Format::FPackageData package;
	package.header.version = 2;
	package.stringTable.push_back("path");
	CTransition transition(owner);
	Format::FOwnedBuffer transitionData = MakeLinearMotionPathTransition();
	auto setup = transition.Setup(transitionData.View(), package);
	if (!setup)
	{
		ReportFailure("transition.Setup(transitionData.View(), package)", __FILE__, __LINE__,
			setup.Error().message);
		return;
	}
	FGUI_REQUIRE(transition.Play().IsValid());
	context.Update(0.5f);
	FGUI_CHECK(Near(pChild->Position().x, 60.0f));
	FGUI_CHECK(Near(pChild->Position().y, 45.0f));
	context.Update(0.5f);
	FGUI_CHECK(Near(pChild->Position().x, 110.0f));
	FGUI_CHECK(Near(pChild->Position().y, 70.0f));
}

FGUI_TEST(TransitionTweensSkewWithTheSameDeterministicClock)
{
	CUIContext context({});
	CGComponent owner(context);
	auto child = std::make_unique<CGImage>(context);
	CGObject* const pChild = child.get();
	FGUI_REQUIRE(owner.AddChild(std::move(child)));
	Format::FPackageData package;
	package.header.version = 1;
	package.stringTable.push_back("skew");
	Format::FOwnedBuffer transitionData = MakeLinearVectorTransition(ETransitionActionType::Skew);
	CTransition transition(owner);
	FGUI_REQUIRE(transition.Setup(transitionData.View(), package));
	const SFairyGuiTransitionHandle handle = transition.Play();
	FGUI_REQUIRE(handle.IsValid());
	context.Update(0.5f);
	FGUI_CHECK(Near(pChild->Skew().x, 60.0f));
	FGUI_CHECK(Near(pChild->Skew().y, 120.0f));
	context.Update(0.5f);
	FGUI_CHECK(Near(pChild->Skew().x, 110.0f));
	FGUI_CHECK(Near(pChild->Skew().y, 220.0f));
}

FGUI_TEST(TransitionAppliesTextIconAnimationAndSoundActions)
{
	FRecordingAudioBackend audio;
	FPlatformServices services;
	services.pAudioBackend = &audio;
	CUIContext context(services);
	CGComponent owner(context);
	auto button = std::make_unique<CGButton>(context);
	CGButton* const pButton = button.get();
	FGUI_REQUIRE(owner.AddChild(std::move(button)));
	auto loader = std::make_unique<CGLoader>(context);
	CGLoader* const pLoader = loader.get();
	FGUI_REQUIRE(owner.AddChild(std::move(loader)));

	Format::FPackageData package;
	package.header.version = 1;
	package.stringTable = { "actions", "Ready", "ui://Test/Icon", "ui/click.wav" };

	std::vector<uint8_t> textValue;
	AppendU16(textValue, 1);
	CTransition text(owner);
	Format::FOwnedBuffer textData = MakeNonTweenTransition(
		ETransitionActionType::Text, 0, textValue);
	FGUI_REQUIRE(text.Setup(textData.View(), package));
	FGUI_REQUIRE(text.Play().IsValid());
	context.Update(0.001f);
	FGUI_CHECK(pButton->GetText() == "Ready");

	std::vector<uint8_t> iconValue;
	AppendU16(iconValue, 2);
	CTransition icon(owner);
	Format::FOwnedBuffer iconData = MakeNonTweenTransition(
		ETransitionActionType::Icon, 0, iconValue);
	FGUI_REQUIRE(icon.Setup(iconData.View(), package));
	FGUI_REQUIRE(icon.Play().IsValid());
	context.Update(0.001f);
	FGUI_CHECK(pButton->GetIcon() == "ui://Test/Icon");

	std::vector<uint8_t> animationValue;
	animationValue.push_back(0); // Stop playback.
	AppendU32(animationValue, 7);
	CTransition animation(owner);
	Format::FOwnedBuffer animationData = MakeNonTweenTransition(
		ETransitionActionType::Animation, 1, animationValue);
	FGUI_REQUIRE(animation.Setup(animationData.View(), package));
	FGUI_REQUIRE(animation.Play().IsValid());
	context.Update(0.001f);
	FGUI_CHECK(!pLoader->IsPlaying());
	FGUI_CHECK(pLoader->Frame() == 7);

	std::vector<uint8_t> soundValue;
	AppendU16(soundValue, 3);
	AppendF32(soundValue, 0.35f);
	CTransition sound(owner);
	Format::FOwnedBuffer soundData = MakeNonTweenTransition(
		ETransitionActionType::Sound, 0, soundValue);
	FGUI_REQUIRE(sound.Setup(soundData.View(), package));
	FGUI_REQUIRE(sound.Play().IsValid());
	context.Update(0.001f);
	FGUI_CHECK(audio.playCount == 1);
	FGUI_CHECK(audio.lastPath == "ui/click.wav");
	FGUI_CHECK(Near(audio.lastVolume, 0.35f));
}

FGUI_TEST(TransitionShakeUsesDeterministicClockAndRestoresOrigin)
{
	CUIContext context({});
	CGComponent owner(context);
	auto child = std::make_unique<CGImage>(context);
	CGObject* const pChild = child.get();
	pChild->SetPosition(10.0f, 20.0f);
	FGUI_REQUIRE(owner.AddChild(std::move(child)));
	Format::FPackageData package;
	package.header.version = 1;
	package.stringTable.push_back("shake");
	std::vector<uint8_t> value;
	AppendF32(value, 5.0f);
	AppendF32(value, 1.0f);
	CTransition transition(owner);
	Format::FOwnedBuffer data = MakeNonTweenTransition(
		ETransitionActionType::Shake, 0, value);
	FGUI_REQUIRE(transition.Setup(data.View(), package));
	FGUI_REQUIRE(transition.Play().IsValid());
	context.Update(0.1f);
	constexpr float Pi = 3.14159265358979323846f;
	const float amplitude = 4.5f;
	const float phase = 0.1f * Pi * 16.0f;
	FGUI_CHECK(Near(pChild->Position().x, 10.0f + std::sin(phase) * amplitude));
	FGUI_CHECK(Near(pChild->Position().y, 20.0f + std::cos(phase * 1.37f) * amplitude));
	context.Update(0.9f);
	FGUI_CHECK(Near(pChild->Position().x, 10.0f));
	FGUI_CHECK(Near(pChild->Position().y, 20.0f));
}

FGUI_TEST(TransitionActionStartsNamedNestedTransition)
{
	CUIContext context({});
	CGComponent owner(context);
	auto child = std::make_unique<CGComponent>(context);
	CGComponent* const pChild = child.get();
	FGUI_REQUIRE(owner.AddChild(std::move(child)));

	Format::FPackageData innerPackage;
	innerPackage.header.version = 1;
	innerPackage.stringTable.push_back("inner");
	std::vector<uint8_t> visibleValue{ 0 };
	auto inner = std::make_unique<CTransition>(*pChild);
	Format::FOwnedBuffer innerData = MakeNonTweenTransition(
		ETransitionActionType::Visible, -1, visibleValue);
	FGUI_REQUIRE(inner->Setup(innerData.View(), innerPackage));
	FGUI_REQUIRE(pChild->AddTransition(std::move(inner)));

	Format::FPackageData outerPackage;
	outerPackage.header.version = 1;
	outerPackage.stringTable = { "outer", "inner" };
	std::vector<uint8_t> nestedValue;
	AppendU16(nestedValue, 1);
	AppendU32(nestedValue, 1);
	CTransition outer(owner);
	Format::FOwnedBuffer outerData = MakeNonTweenTransition(
		ETransitionActionType::Transition, 0, nestedValue);
	FGUI_REQUIRE(outer.Setup(outerData.View(), outerPackage));
	FGUI_REQUIRE(outer.Play().IsValid());
	context.Update(0.001f); // Starts the nested transition.
	FGUI_CHECK(pChild->IsVisible());
	context.Update(0.001f); // Applies the nested transition's first action.
	FGUI_CHECK(!pChild->IsVisible());
}

FGUI_TEST(TransitionColorFilterMatchesReferenceNoOpBehavior)
{
	CUIContext context({});
	CGComponent owner(context);
	auto child = std::make_unique<CGImage>(context);
	FGUI_REQUIRE(owner.AddChild(std::move(child)));
	Format::FPackageData package;
	package.header.version = 1;
	package.stringTable.push_back("filter");
	std::vector<uint8_t> value;
	AppendF32(value, 1.0f);
	AppendF32(value, 0.0f);
	AppendF32(value, 0.0f);
	AppendF32(value, 1.0f);
	CTransition transition(owner);
	Format::FOwnedBuffer data = MakeNonTweenTransition(
		ETransitionActionType::ColorFilter, 0, value);
	auto setup = transition.Setup(data.View(), package);
	FGUI_REQUIRE(setup);
	FGUI_REQUIRE(transition.Play().IsValid());
	context.Update(0.001f);
	FGUI_CHECK(owner.ChildAt(0) != nullptr);
}

FGUI_TEST(TimerSchedulerIsDeterministicAndSafeToCancelInCallback)
{
	CUIContext context({});
	int calls = 0;
	SFairyGuiTimerHandle handle;
	handle = context.Timers().Add(0.1f, 0.1f, 0,
		[&](SFairyGuiTimerHandle current)
		{
			++calls;
			if (calls == 3) FGUI_CHECK(context.Timers().Cancel(current));
		});
	FGUI_REQUIRE(handle.IsValid());
	context.Update(0.05f);
	FGUI_CHECK(calls == 0);
	context.Update(0.35f);
	FGUI_CHECK(calls == 3);
	FGUI_CHECK(!context.Timers().IsActive(handle));
}

FGUI_TEST(TimerSchedulerCancelsOwnerBoundTimerOnDispose)
{
	CUIContext context({});
	auto object = std::make_unique<CGImage>(context);
	int calls = 0;
	const SFairyGuiTimerHandle handle = context.Timers().Add(1.0f, 0.0f, 1,
		[&](SFairyGuiTimerHandle) { ++calls; }, object->GetHandle());
	FGUI_REQUIRE(handle.IsValid());
	object->Dispose();
	context.Update(2.0f);
	FGUI_CHECK(calls == 0);
	FGUI_CHECK(!context.Timers().IsActive(handle));
}

FGUI_TEST(DrawListPreservesTextAndGeometryOrdering)
{
	CDrawList drawList;
	FDrawState state;
	const FRenderVertex vertices[] = {
		{ { 0.0f, 0.0f }, {}, 0xffffffffu },
		{ { 1.0f, 0.0f }, {}, 0xffffffffu },
		{ { 0.0f, 1.0f }, {}, 0xffffffffu }
	};
	const uint16_t indices[] = { 0, 1, 2 };
	FGUI_REQUIRE(drawList.Append(state, vertices, 3, indices, 3));
	CTextNode text;
	text.SetSize({ 100.0f, 30.0f });
	text.SetText("FairyGUI");
	text.Render(drawList);
	state.texture = 2;
	FGUI_REQUIRE(drawList.Append(state, vertices, 3, indices, 3));
	FGUI_REQUIRE(drawList.Operations().size() == 3);
	FGUI_CHECK(drawList.Operations()[0].type == FRenderOperation::EType::Geometry);
	FGUI_CHECK(drawList.Operations()[1].type == FRenderOperation::EType::Text);
	FGUI_CHECK(drawList.Operations()[2].type == FRenderOperation::EType::Geometry);
}

FGUI_TEST(TextNodeBuildsAlphaGlyphGeometryWhenFontBackendIsAvailable)
{
	FFakeFontBackend font;
	CTextNode text(&font);
	text.SetSize({ 100.0f, 30.0f });
	text.SetText("AB");
	CDrawList drawList;
	text.Render(drawList);
	FGUI_REQUIRE(drawList.Commands().size() == 1);
	FGUI_CHECK(drawList.Commands()[0].state.texture == 77);
	FGUI_CHECK(drawList.Commands()[0].state.shader == FDrawState::EShader::Alpha);
	FGUI_CHECK(drawList.Vertices().size() == 8);
	FGUI_CHECK(drawList.Indices().size() == 12);
	FGUI_CHECK(drawList.TextCommands().empty());
}

FGUI_TEST(MiddleAlignedTextUsesTheFontAscenderForItsBaseline)
{
	FMetricFontBackend font;
	CTextNode text(&font);
	text.SetSize({ 163.0f, 63.0f });
	text.SetFontSize(22.0f);
	text.SetAlignment(1, 1);
	text.SetText("A");
	CDrawList drawList;
	text.Render(drawList);
	FGUI_REQUIRE(drawList.Vertices().size() == 4);
	FGUI_CHECK(Near(drawList.Vertices()[0].position.y, 25.5f));
	FGUI_CHECK(Near(drawList.Vertices()[2].position.y, 43.5f));
}

FGUI_TEST(TextLayoutWrapsLatinWordsAndCjkCharactersDeterministically)
{
	FFakeFontBackend font;
	FTextLayoutRun latin;
	latin.text = "hello world";
	latin.style.fontSize = 16.0f;
	FTextLayoutResult layout;
	FGUI_REQUIRE(CTextLayout::Build({ latin }, font, 60.0f, false, 0.0f, 0.0f, layout));
	FGUI_CHECK(layout.lines.size() == 2);
	FGUI_CHECK(layout.glyphs.size() == 11);
	FGUI_CHECK(layout.glyphs[6].line == 1);

	FTextLayoutRun cjk;
	cjk.text = "\xe4\xb8\xad\xe6\x96\x87\xe6\x96\xad\xe8\xa1\x8c";
	cjk.style.fontSize = 16.0f;
	FGUI_REQUIRE(CTextLayout::Build({ cjk }, font, 20.0f, false, 0.0f, 0.0f, layout));
	FGUI_CHECK(layout.lines.size() == 2);
	FGUI_CHECK(layout.glyphs.size() == 4);
	FGUI_CHECK(layout.glyphs[2].line == 1);
}

FGUI_TEST(TextLayoutConsumesShapedLigaturesClustersRtlOrderAndOffsets)
{
	FShapingFontBackend font;
	FTextLayoutRun latin;
	latin.text = "office";
	latin.style.fontSize = 16.0f;
	FTextLayoutResult layout;
	FGUI_REQUIRE(CTextLayout::Build({ latin }, font, 200.0f, false, 1.0f, 0.0f, layout));
	FGUI_CHECK(layout.glyphs.size() == 4);
	FGUI_CHECK(layout.glyphs[0].textIndex == 0);
	FGUI_CHECK(layout.glyphs[1].textIndex == 1);
	FGUI_CHECK(layout.glyphs[1].textLength == 3);
	FGUI_CHECK(layout.glyphs[2].textIndex == 4);
	FGUI_CHECK(layout.glyphs[3].textIndex == 5);
	FGUI_CHECK(Near(layout.glyphs[0].shapingOffset.x, 1.5f));
	FGUI_CHECK(Near(layout.glyphs[0].shapingOffset.y, -2.0f));
	FGUI_CHECK(Near(layout.lines[0].width, 46.0f));

	FTextLayoutRun rtl;
	rtl.text = "\xd7\x90\xd7\x91\xd7\x92";
	rtl.style.fontSize = 16.0f;
	FGUI_REQUIRE(CTextLayout::Build({ rtl }, font, 200.0f, false, 0.0f, 0.0f, layout));
	FGUI_CHECK(layout.glyphs.size() == 3);
	FGUI_CHECK(layout.glyphs[0].textIndex == 2);
	FGUI_CHECK(layout.glyphs[0].rightToLeft);
	FGUI_CHECK(layout.glyphs[1].textIndex == 1);
	FGUI_CHECK(layout.glyphs[2].textIndex == 0);
	FGUI_CHECK(font.fallbackRequests == 0);
}

FGUI_TEST(TextLayoutAppliesUnicodeBidiAcrossRichStyleBoundaries)
{
	FShapingFontBackend font;
	FTextLayoutRun latin;
	latin.text = "abc ";
	latin.style.fontSize = 16.0f;
	latin.style.color = { 1.0f, 0.0f, 0.0f, 1.0f };
	FTextLayoutRun mixed;
	mixed.text = "\xd7\x90\xd7\x91\xd7\x92 123";
	mixed.style.fontSize = 16.0f;
	mixed.style.color = { 0.0f, 1.0f, 0.0f, 1.0f };
	FTextLayoutResult layout;
	FGUI_REQUIRE(CTextLayout::Build({ latin, mixed }, font, 300.0f, false,
		0.0f, 0.0f, layout));
	FGUI_REQUIRE(layout.glyphs.size() == 11);
	const size_t expected[] = { 0, 1, 2, 3, 8, 9, 10, 7, 6, 5, 4 };
	for (size_t index = 0; index < layout.glyphs.size(); ++index)
		FGUI_CHECK(layout.glyphs[index].textIndex == expected[index]);
	FGUI_CHECK(layout.glyphs.front().style.color.r == 1.0f);
	FGUI_CHECK(layout.glyphs.back().style.color.g == 1.0f);
}

FGUI_TEST(TextNodePreservesRichRunColorsInGlyphMesh)
{
	FFakeFontBackend font;
	CTextNode text(&font);
	text.SetSize({ 100.0f, 30.0f });
	text.SetText("AB");
	FTextLayoutRun red;
	red.text = "A";
	red.style.fontSize = 16.0f;
	red.style.color = { 1.0f, 0.0f, 0.0f, 1.0f };
	FTextLayoutRun green = red;
	green.text = "B";
	green.style.color = { 0.0f, 1.0f, 0.0f, 1.0f };
	text.SetRichRuns({ red, green });
	CDrawList drawList;
	text.Render(drawList);
	FGUI_REQUIRE(drawList.Vertices().size() == 8);
	FGUI_CHECK(drawList.Vertices()[0].color == 0xffff0000u);
	FGUI_CHECK(drawList.Vertices()[4].color == 0xff00ff00u);
}

FGUI_TEST(ShapeNodeTessellatesEllipseInsteadOfFallingBackToRectangle)
{
	CShapeNode ellipse;
	ellipse.SetSize({ 80.0f, 40.0f });
	ellipse.SetShape(2, 2.0f, { 1.0f, 0.0f, 0.0f, 1.0f },
		{ 0.0f, 1.0f, 0.0f, 1.0f });
	CDrawList drawList;
	ellipse.Render(drawList);
	FGUI_CHECK(drawList.Vertices().size() == 97);
	FGUI_CHECK(drawList.Indices().size() == 288);
	FGUI_CHECK(drawList.Commands().size() == 1);
}

FGUI_TEST(GraphParsesRoundedRectangleAndRebuildsAfterResize)
{
	std::vector<uint8_t> payload;
	payload.push_back(1);
	AppendU32(payload, 2);
	AppendU32(payload, 0xffffffffu);
	AppendU32(payload, 0x4080ffffu);
	payload.push_back(1);
	AppendF32(payload, 8.0f);
	AppendF32(payload, 12.0f);
	AppendF32(payload, 16.0f);
	AppendF32(payload, 4.0f);
	Format::FOwnedBuffer setup = MakeBlockFive(std::move(payload));
	Format::FPackageData package;
	CUIContext context({});
	CGGraph graph(context);
	graph.SetSize(80.0f, 50.0f);
	FGUI_REQUIRE(graph.SetupGraph(setup.View(), package));
	CDrawList drawList;
	graph.DisplayObject()->Render(drawList);
	FGUI_CHECK(drawList.Vertices().size() == 246);
	FGUI_CHECK(drawList.Indices().size() == 318);
	FGUI_CHECK(drawList.Commands().size() == 1);
	float firstMaximumX = 0.0f;
	for (const FRenderVertex& vertex : drawList.Vertices())
		firstMaximumX = std::max(firstMaximumX, vertex.position.x);

	graph.SetSize(140.0f, 70.0f);
	drawList.Clear();
	graph.DisplayObject()->Render(drawList);
	float secondMaximumX = 0.0f;
	for (const FRenderVertex& vertex : drawList.Vertices())
		secondMaximumX = std::max(secondMaximumX, vertex.position.x);
	FGUI_CHECK(secondMaximumX > firstMaximumX + 50.0f);
}

FGUI_TEST(GraphParsesAndTessellatesConcavePolygon)
{
	std::vector<uint8_t> payload;
	payload.push_back(3);
	AppendU32(payload, 2);
	AppendU32(payload, 0xffffffffu);
	AppendU32(payload, 0x40a0ffffu);
	payload.push_back(0);
	AppendU16(payload, 10);
	for (const FVec2 point : { FVec2{ 0.0f, 0.0f }, FVec2{ 40.0f, 0.0f },
		FVec2{ 40.0f, 40.0f }, FVec2{ 20.0f, 20.0f }, FVec2{ 0.0f, 40.0f } })
	{
		AppendF32(payload, point.x);
		AppendF32(payload, point.y);
	}
	Format::FOwnedBuffer setup = MakeBlockFive(std::move(payload));
	Format::FPackageData package;
	CUIContext context({});
	CGGraph graph(context);
	graph.SetSize(40.0f, 40.0f);
	FGUI_REQUIRE(graph.SetupGraph(setup.View(), package));
	CDrawList drawList;
	graph.DisplayObject()->Render(drawList);
	FGUI_CHECK(drawList.Vertices().size() == 29);
	FGUI_CHECK(drawList.Indices().size() == 39);
	FGUI_CHECK(drawList.Commands().size() == 1);
}

FGUI_TEST(GraphRegularPolygonRebuildsAfterResize)
{
	std::vector<uint8_t> payload;
	payload.push_back(4);
	AppendU32(payload, 0);
	AppendU32(payload, 0);
	AppendU32(payload, 0xffffffffu);
	payload.push_back(0);
	AppendU16(payload, 5);
	AppendF32(payload, 90.0f);
	AppendU16(payload, 0);
	Format::FOwnedBuffer setup = MakeBlockFive(std::move(payload));
	Format::FPackageData package;
	CUIContext context({});
	CGGraph graph(context);
	graph.SetSize(100.0f, 60.0f);
	FGUI_REQUIRE(graph.SetupGraph(setup.View(), package));
	CDrawList drawList;
	graph.DisplayObject()->Render(drawList);
	FGUI_CHECK(drawList.Vertices().size() == 9);
	FGUI_CHECK(drawList.Indices().size() == 9);
	float firstMaximumX = 0.0f;
	for (const FRenderVertex& vertex : drawList.Vertices())
		firstMaximumX = std::max(firstMaximumX, vertex.position.x);

	graph.SetSize(200.0f, 100.0f);
	drawList.Clear();
	graph.DisplayObject()->Render(drawList);
	float secondMaximumX = 0.0f;
	for (const FRenderVertex& vertex : drawList.Vertices())
		secondMaximumX = std::max(secondMaximumX, vertex.position.x);
	FGUI_CHECK(secondMaximumX > firstMaximumX + 50.0f);
}

FGUI_TEST(ScrollPaneMovesContentAndClampsToBounds)
{
	CUIContext context({});
	CGComponent component(context);
	component.SetSize(100.0f, 80.0f);
	CScrollPane pane(component);
	pane.SetContentSize(260.0f, 300.0f);
	pane.SetPosition(500.0f, 500.0f, false);
	FGUI_CHECK(Near(pane.Position().x, 0.0f));
	FGUI_CHECK(Near(pane.Position().y, 220.0f));
	FGUI_CHECK(Near(component.ContentContainer()->Position().y, -220.0f));
}

FGUI_TEST(ScrollPaneLeftBarAndClipFlagsMatchExportedLayout)
{
	CUIContext context({});
	CGComponent component(context);
	component.SetSize(100.0f, 80.0f);
	CScrollPane pane(component);
	Format::FPackageData package;
	Format::FOwnedBuffer setup = MakeScrollPane(2, 2, 1);
	FGUI_REQUIRE(pane.Setup(setup.View(), package));

	auto bar = std::make_unique<CGScrollBar>(context);
	CGScrollBar* pBar = bar.get();
	bar->SetSize(12.0f, 20.0f);
	FGUI_REQUIRE(pane.AttachScrollBar(std::move(bar), true));
	pane.SetContentSize(200.0f, 200.0f);
	FGUI_CHECK(Near(pane.ViewSize().x, 88.0f));
	FGUI_CHECK(Near(component.ContentContainer()->Position().x, 12.0f));
	FGUI_CHECK(Near(pane.ClipRectangle().x, 12.0f));
	FGUI_CHECK(!pBar->IsVisible());
	component.DispatchEvent(EFairyGuiEventId::PointerEnter);
	FGUI_CHECK(pBar->IsVisible());

	CGComponent unclippedComponent(context);
	CScrollPane unclipped(unclippedComponent);
	Format::FOwnedBuffer unclippedSetup = MakeScrollPane(1, 3, 512 | 2048);
	FGUI_REQUIRE(unclipped.Setup(unclippedSetup.View(), package));
	FGUI_CHECK(!unclipped.IsClippingEnabled());
	FGUI_CHECK(unclipped.DontClipMargin());
}

FGUI_TEST(ScrollPaneRefreshLocksExposeBarsAtBothSettledEdges)
{
	CUIContext context({});
	CGComponent component(context);
	component.SetSize(180.0f, 80.0f);
	CScrollPane pane(component);
	auto header = std::make_unique<CGComponent>(context);
	CGComponent* pHeader = header.get();
	header->SetSize(100.0f, 12.0f);
	auto headerIndicator = std::make_unique<CGImage>(context);
	CGImage* pHeaderIndicator = headerIndicator.get();
	headerIndicator->SetPosition(40.0f, 0.0f);
	headerIndicator->SetSize(20.0f, 10.0f);
	FGUI_REQUIRE(headerIndicator->Relations().Add(*pHeader, ERelationType::CenterCenter));
	FGUI_REQUIRE(header->AddChild(std::move(headerIndicator)));
	auto footer = std::make_unique<CGComponent>(context);
	CGComponent* pFooter = footer.get();
	footer->SetSize(100.0f, 12.0f);
	auto footerIndicator = std::make_unique<CGImage>(context);
	CGImage* pFooterIndicator = footerIndicator.get();
	footerIndicator->SetPosition(40.0f, 0.0f);
	footerIndicator->SetSize(20.0f, 10.0f);
	FGUI_REQUIRE(footerIndicator->Relations().Add(*pFooter, ERelationType::CenterCenter));
	FGUI_REQUIRE(footer->AddChild(std::move(footerIndicator)));
	FGUI_REQUIRE(pane.AttachRefreshBar(std::move(header), true));
	FGUI_REQUIRE(pane.AttachRefreshBar(std::move(footer), false));
	pane.SetContentSize(180.0f, 300.0f);

	pane.LockHeader(20.0f);
	FGUI_CHECK(Near(pane.Position().y, -20.0f));
	FGUI_CHECK(Near(component.ContentContainer()->Position().y, 20.0f));
	FGUI_CHECK(pHeader->IsVisible());
	FGUI_CHECK(Near(pHeader->Size().x, 180.0f));
	FGUI_CHECK(Near(pHeader->Size().y, 20.0f));
	FGUI_CHECK(Near(pHeaderIndicator->Position().x, 80.0f));
	pane.LockHeader(0.0f);
	FGUI_CHECK(Near(pane.Position().y, 0.0f));
	FGUI_CHECK(!pHeader->IsVisible());

	pane.SetPosition(0.0f, 220.0f, false);
	pane.LockFooter(24.0f);
	FGUI_CHECK(Near(pane.Position().y, 244.0f));
	FGUI_CHECK(pFooter->IsVisible());
	FGUI_CHECK(Near(pFooter->Size().x, 180.0f));
	FGUI_CHECK(Near(pFooter->Size().y, 24.0f));
	FGUI_CHECK(Near(pFooter->Position().y, 56.0f));
	FGUI_CHECK(Near(pFooterIndicator->Position().x, 80.0f));
	pane.LockFooter(0.0f);
	FGUI_CHECK(Near(pane.Position().y, 220.0f));
	FGUI_CHECK(!pFooter->IsVisible());
}

FGUI_TEST(ScrollPaneDispatchesPullReleaseAndScrollLifecycleEvents)
{
	CUIContext context({});
	auto stage = std::make_shared<CStage>();
	auto root = std::make_unique<CGComponent>(context, EObjectType::Component, stage);
	root->SetSize(100.0f, 80.0f);
	CScrollPane pane(*root);
	pane.SetContentSize(100.0f, 300.0f);
	int pullDown = 0;
	int scroll = 0;
	int scrollEnd = 0;
	root->AddEventListener(EFairyGuiEventId::PullDownRelease, &IncrementEventCount, &pullDown);
	root->AddEventListener(EFairyGuiEventId::Scroll, &IncrementEventCount, &scroll);
	root->AddEventListener(EFairyGuiEventId::ScrollEnd, &IncrementEventCount, &scrollEnd);
	CInputRouter router(context, *stage, *root);
	FPointerInput down;
	down.type = FPointerInput::EType::Down;
	down.pointerId = 7;
	down.screenPosition = { 50.0f, 40.0f };
	router.Queue(down);
	FPointerInput move = down;
	move.type = FPointerInput::EType::Move;
	move.screenPosition = { 50.0f, 76.0f };
	router.Queue(move);
	FPointerInput up = move;
	up.type = FPointerInput::EType::Up;
	router.Queue(up);
	router.Update();
	FGUI_CHECK(pullDown == 1);
	FGUI_CHECK(scroll > 0);
	for (int frame = 0; frame < 240 && scrollEnd == 0; ++frame)
		context.Update(1.0f / 60.0f);
	FGUI_CHECK(scrollEnd == 1);
	if (!Near(pane.Position().y, 0.0f))
		ReportFailure("Near(pane.Position().y, 0.0f)", __FILE__, __LINE__,
			"position=" + std::to_string(pane.Position().y));
}

FGUI_TEST(ScrollPaneViewportAcceptsDragFromEmptyAreas)
{
	CUIContext context({});
	auto stage = std::make_shared<CStage>();
	auto root = std::make_unique<CGComponent>(context, EObjectType::Component, stage);
	root->SetSize(200.0f, 160.0f);
	auto child = std::make_unique<CGComponent>(context);
	CGComponent* const pChild = child.get();
	pChild->SetPosition(20.0f, 20.0f);
	pChild->SetSize(100.0f, 80.0f);
	Format::FPackageData package;
	Format::FOwnedBuffer scrollData = MakeScrollPane(1, 3, 0);
	Format::FFuiError error;
	FGUI_REQUIRE(pChild->SetupScrollPane(scrollData.View(), package, error));
	FGUI_CHECK(pChild->DisplayContainer()->IsOpaque());
	pChild->ScrollPane()->SetContentSize(100.0f, 80.0f);
	int pullDown = 0;
	pChild->AddEventListener(EFairyGuiEventId::PullDownRelease,
		&IncrementEventCount, &pullDown);
	FGUI_REQUIRE(root->AddChild(std::move(child)));

	CInputRouter router(context, *stage, *root);
	FPointerInput input;
	input.pointerId = 19;
	input.type = FPointerInput::EType::Down;
	input.screenPosition = { 70.0f, 60.0f };
	router.Queue(input);
	input.type = FPointerInput::EType::Move;
	input.screenPosition = { 70.0f, 100.0f };
	router.Queue(input);
	input.type = FPointerInput::EType::Up;
	router.Queue(input);
	router.Update();
	FGUI_CHECK(pullDown == 1);
}

FGUI_TEST(ScrollPaneRuntimeHardBoundaryPreventsElasticTopOverscroll)
{
	CUIContext context({});
	auto stage = std::make_shared<CStage>();
	auto root = std::make_unique<CGComponent>(context, EObjectType::Component, stage);
	root->SetSize(200.0f, 160.0f);
	auto paneOwner = std::make_unique<CGComponent>(context);
	CGComponent* const pPaneOwner = paneOwner.get();
	pPaneOwner->SetSize(100.0f, 80.0f);
	Format::FPackageData package;
	Format::FOwnedBuffer scrollData = MakeScrollPane(1, 3, 0);
	Format::FFuiError error;
	FGUI_REQUIRE(pPaneOwner->SetupScrollPane(scrollData.View(), package, error));
	pPaneOwner->ScrollPane()->SetContentSize(100.0f, 300.0f);
	IFairyGuiObject* const pPublicObject = pPaneOwner;
	FGUI_REQUIRE(pPublicObject->SetScrollBouncebackEnabled(false));
	FGUI_REQUIRE(root->AddChild(std::move(paneOwner)));

	CInputRouter router(context, *stage, *root);
	FPointerInput input;
	input.pointerId = 27;
	input.type = FPointerInput::EType::Down;
	input.screenPosition = { 50.0f, 40.0f };
	router.Queue(input);
	input.type = FPointerInput::EType::Move;
	input.screenPosition = { 50.0f, 100.0f };
	router.Queue(input);
	input.type = FPointerInput::EType::Up;
	router.Queue(input);
	router.Update();
	FGUI_CHECK(Near(pPaneOwner->ScrollPane()->Position().y, 0.0f));
}

FGUI_TEST(ScrollPaneCapturesDragFromDescendantContent)
{
	CUIContext context({});
	auto stage = std::make_shared<CStage>();
	auto root = std::make_unique<CGComponent>(context, EObjectType::Component, stage);
	root->SetSize(200.0f, 160.0f);
	auto paneOwner = std::make_unique<CGComponent>(context);
	CGComponent* const pPaneOwner = paneOwner.get();
	pPaneOwner->SetPosition(20.0f, 20.0f);
	pPaneOwner->SetSize(100.0f, 80.0f);
	Format::FPackageData package;
	Format::FOwnedBuffer scrollData = MakeScrollPane(1, 3, 0);
	Format::FFuiError error;
	FGUI_REQUIRE(pPaneOwner->SetupScrollPane(scrollData.View(), package, error));
	pPaneOwner->ScrollPane()->SetContentSize(100.0f, 80.0f);

	auto item = std::make_unique<CGComponent>(context);
	CGComponent* const pItem = item.get();
	pItem->SetSize(100.0f, 40.0f);
	pItem->AddEventListener(EFairyGuiEventId::PointerMove,
		&StopEventPropagation, nullptr);
	FGUI_REQUIRE(pPaneOwner->AddChild(std::move(item)));
	int pullDown = 0;
	pPaneOwner->AddEventListener(EFairyGuiEventId::PullDownRelease,
		&IncrementEventCount, &pullDown);
	FGUI_REQUIRE(root->AddChild(std::move(paneOwner)));

	CInputRouter router(context, *stage, *root);
	FPointerInput input;
	input.pointerId = 23;
	input.type = FPointerInput::EType::Down;
	input.screenPosition = { 70.0f, 40.0f };
	router.Queue(input);
	input.type = FPointerInput::EType::Move;
	input.screenPosition = { 70.0f, 80.0f };
	router.Queue(input);
	input.type = FPointerInput::EType::Up;
	router.Queue(input);
	router.Update();
	FGUI_CHECK(pullDown == 1);
}

FGUI_TEST(NestedScrollPanesRequireHeldDirectionalDragAndReleaseBothOwners)
{
	CUIContext context({});
	auto stage = std::make_shared<CStage>();
	auto root = std::make_unique<CGComponent>(context, EObjectType::Component, stage);
	root->SetSize(320.0f, 240.0f);
	Format::FPackageData package;
	Format::FFuiError error;

	auto outer = std::make_unique<CGComponent>(context);
	CGComponent* const pOuter = outer.get();
	pOuter->SetSize(200.0f, 160.0f);
	Format::FOwnedBuffer verticalData = MakeScrollPane(1, 3, 0);
	FGUI_REQUIRE(pOuter->SetupScrollPane(verticalData.View(), package, error));
	pOuter->ScrollPane()->SetContentSize(200.0f, 400.0f);

	auto inner = std::make_unique<CGComponent>(context);
	CGComponent* const pInner = inner.get();
	pInner->SetSize(200.0f, 80.0f);
	Format::FOwnedBuffer horizontalData = MakeScrollPane(0, 3, 0);
	FGUI_REQUIRE(pInner->SetupScrollPane(horizontalData.View(), package, error));
	pInner->ScrollPane()->SetContentSize(400.0f, 80.0f);
	FGUI_REQUIRE(pOuter->AddChild(std::move(inner)));
	FGUI_REQUIRE(root->AddChild(std::move(outer)));

	CInputRouter router(context, *stage, *root);
	FPointerInput input;
	input.pointerId = 29;
	input.type = FPointerInput::EType::Down;
	input.screenPosition = { 100.0f, 40.0f };
	router.Queue(input);
	input.type = FPointerInput::EType::Up;
	router.Queue(input);
	input.type = FPointerInput::EType::Move;
	input.screenPosition = { 40.0f, 40.0f };
	router.Queue(input);
	router.Update();
	FGUI_CHECK(Near(pInner->ScrollPane()->Position().x, 0.0f));
	FGUI_CHECK(Near(pOuter->ScrollPane()->Position().y, 0.0f));

	input.pointerId = 30;
	input.type = FPointerInput::EType::Down;
	input.screenPosition = { 100.0f, 40.0f };
	router.Queue(input);
	input.type = FPointerInput::EType::Move;
	input.screenPosition = { 40.0f, 40.0f };
	router.Queue(input);
	input.type = FPointerInput::EType::Up;
	router.Queue(input);
	router.Update();
	FGUI_CHECK(pInner->ScrollPane()->Position().x > 0.0f);
	FGUI_CHECK(Near(pOuter->ScrollPane()->Position().y, 0.0f));
	const float revealedPosition = pInner->ScrollPane()->Position().x;

	// A click inside a horizontally revealed row stops any remaining inertia,
	// but must not close the Stick/Delete action pane.
	input.pointerId = 32;
	input.type = FPointerInput::EType::Down;
	input.screenPosition = { 40.0f, 40.0f };
	router.Queue(input);
	input.type = FPointerInput::EType::Up;
	router.Queue(input);
	router.Update();
	FGUI_CHECK(Near(pInner->ScrollPane()->Position().x, revealedPosition));

	pInner->ScrollPane()->SetPosition(0.0f, 0.0f, false);
	input.pointerId = 31;
	input.type = FPointerInput::EType::Down;
	input.screenPosition = { 100.0f, 60.0f };
	router.Queue(input);
	input.type = FPointerInput::EType::Move;
	input.screenPosition = { 100.0f, 20.0f };
	router.Queue(input);
	input.type = FPointerInput::EType::Up;
	router.Queue(input);
	router.Update();
	FGUI_CHECK(Near(pInner->ScrollPane()->Position().x, 0.0f));
	FGUI_CHECK(pOuter->ScrollPane()->Position().y > 0.0f);
}

FGUI_TEST(GroupMainGridResizeAndAlphaPropagationMatchExportedSemantics)
{
	CUIContext context({});
	CGComponent parent(context);
	auto group = std::make_unique<CGGroup>(context);
	CGGroup* pGroup = group.get();
	Format::FPackageData package;
	package.header.version = 2;
	std::vector<uint8_t> payload;
	payload.push_back(1); // Horizontal layout.
	AppendU32(payload, 0); // Line gap.
	AppendU32(payload, 5); // Column gap.
	payload.push_back(0); // Include invisible members.
	payload.push_back(0); // Auto-size is enabled.
	AppendU16(payload, 1); // The second member is the main grid item.
	Format::FOwnedBuffer setup = MakeBlockFive(std::move(payload));
	FGUI_REQUIRE(pGroup->SetupGroup(setup.View(), package));
	FGUI_REQUIRE(parent.AddChild(std::move(group)));

	auto first = std::make_unique<CGImage>(context);
	auto second = std::make_unique<CGImage>(context);
	auto third = std::make_unique<CGImage>(context);
	CGImage* pFirst = first.get();
	CGImage* pSecond = second.get();
	CGImage* pThird = third.get();
	pFirst->SetSize(20.0f, 10.0f);
	pSecond->SetSize(30.0f, 10.0f);
	pThird->SetSize(40.0f, 10.0f);
	pFirst->SetGroup(pGroup);
	pSecond->SetGroup(pGroup);
	pThird->SetGroup(pGroup);
	FGUI_REQUIRE(parent.AddChild(std::move(first)));
	FGUI_REQUIRE(parent.AddChild(std::move(second)));
	FGUI_REQUIRE(parent.AddChild(std::move(third)));
	pGroup->LayoutMembers();
	FGUI_CHECK(Near(pGroup->Size().x, 100.0f));

	pGroup->SetSize(160.0f, 20.0f);
	FGUI_CHECK(Near(pFirst->Size().x, 20.0f));
	FGUI_CHECK(Near(pSecond->Size().x, 90.0f));
	FGUI_CHECK(Near(pThird->Size().x, 40.0f));
	FGUI_CHECK(Near(pFirst->Size().y, 20.0f));
	FGUI_CHECK(Near(pSecond->Position().x, 25.0f));
	FGUI_CHECK(Near(pThird->Position().x, 120.0f));

	pGroup->SetAlpha(0.35f);
	FGUI_CHECK(Near(pFirst->Alpha(), 0.35f));
	FGUI_CHECK(Near(pSecond->Alpha(), 0.35f));
	FGUI_CHECK(Near(pThird->Alpha(), 0.35f));
}

FGUI_TEST(GroupDisplayGearVisibilityPropagatesToMembers)
{
	CUIContext context({});
	CGComponent parent(context);
	Format::FPackageData package;
	package.header.version = 1;
	package.stringTable = { "controller", "p0", "Page 0", "p1", "Page 1", "p2", "Page 2" };
	auto controller = std::make_unique<CController>(parent);
	Format::FOwnedBuffer controllerData = MakeThreePageController();
	FGUI_REQUIRE(controller->Setup(controllerData.View(), package));
	CController* const pController = controller.get();
	FGUI_REQUIRE(parent.AddController(std::move(controller)));

	auto group = std::make_unique<CGGroup>(context);
	CGGroup* const pGroup = group.get();
	FGUI_REQUIRE(parent.AddChild(std::move(group)));
	auto displayGear = std::make_unique<CGear>(*pGroup, 0);
	Format::FOwnedBuffer displayData = MakeDisplayGear(3); // Visible only on p1.
	Format::CByteBuffer displayBuffer(displayData.View());
	displayBuffer.SetStringTable(&package.stringTable);
	FGUI_REQUIRE(displayGear->Setup(displayBuffer, package));
	FGUI_REQUIRE(pGroup->AddGear(std::move(displayGear)));

	auto member = std::make_unique<CGImage>(context);
	CGImage* const pMember = member.get();
	pMember->SetGroup(pGroup);
	FGUI_REQUIRE(parent.AddChild(std::move(member)));
	parent.ApplyAllControllers();
	FGUI_CHECK(!pGroup->DisplayObject()->IsVisible());
	FGUI_CHECK(!pMember->DisplayObject()->IsVisible());

	FGUI_REQUIRE(pController->SetSelectedIndex(1));
	FGUI_CHECK(pGroup->DisplayObject()->IsVisible());
	FGUI_CHECK(pMember->DisplayObject()->IsVisible());
	FGUI_REQUIRE(pController->SetSelectedIndex(2));
	FGUI_CHECK(!pGroup->DisplayObject()->IsVisible());
	FGUI_CHECK(!pMember->DisplayObject()->IsVisible());
}

FGUI_TEST(GroupNeverInterceptsInputForItsMembers)
{
	CUIContext context({});
	CGGroup group(context);
	FGUI_CHECK(!group.IsTouchable());

	// The common package-object setup applies the serialized generic touchable
	// flag after construction. A group must preserve its layout-only semantics.
	group.SetTouchable(true);
	FGUI_CHECK(!group.IsTouchable());
	group.SetSize(200.0f, 100.0f);
	FGUI_CHECK(group.DisplayObject()->HitTest({ 10.0f, 10.0f }) == nullptr);
}

FGUI_TEST(ProgressBarPreservesFilledBarGeometryAndUpdatesFillAmount)
{
	CUIContext context({});
	CGProgressBar progress(context);
	progress.SetSize(100.0f, 20.0f);
	auto bar = std::make_unique<CGImage>(context);
	CGImage* pBar = bar.get();
	bar->SetName("bar");
	bar->SetSize(80.0f, 10.0f);
	bar->ImageNode()->SetFill(EFillMethod::Horizontal, 0, true, 1.0f);
	FGUI_REQUIRE(progress.AddChild(std::move(bar)));
	Format::FPackageData package;
	Format::FOwnedBuffer extension(std::vector<uint8_t>{ 0, 1 }); // Percent, reverse.
	FGUI_REQUIRE(progress.SetupComponentExtension(extension.View(), package));

	progress.SetValue(25.0);
	FGUI_CHECK(Near(pBar->Size().x, 80.0f));
	FGUI_CHECK(Near(pBar->ImageNode()->FillAmount(), 0.75f));

	Format::FOwnedBuffer invalid(std::vector<uint8_t>{ 4, 0 });
	CGProgressBar invalidProgress(context);
	FGUI_CHECK(!invalidProgress.SetupComponentExtension(invalid.View(), package));
}

FGUI_TEST(SliderPreservesDecimalTitlesAndUsesGripRelativeTrackClicks)
{
	CUIContext context({});
	CGSlider slider(context);
	slider.SetSize(100.0f, 20.0f);
	auto title = std::make_unique<CGTextField>(context);
	CGTextField* pTitle = title.get();
	title->SetName("title");
	FGUI_REQUIRE(slider.AddChild(std::move(title)));
	auto bar = std::make_unique<CGGraph>(context);
	CGGraph* pBar = bar.get();
	bar->SetName("bar");
	bar->SetPosition(10.0f, 5.0f);
	bar->SetSize(80.0f, 10.0f);
	FGUI_REQUIRE(slider.AddChild(std::move(bar)));
	auto grip = std::make_unique<CGGraph>(context);
	CGGraph* pGrip = grip.get();
	grip->SetName("grip");
	grip->SetPosition(85.0f, 0.0f);
	grip->SetSize(10.0f, 20.0f);
	FGUI_REQUIRE(slider.AddChild(std::move(grip)));
	FGUI_REQUIRE(pGrip->Relations().Add(*pBar, ERelationType::RightRight));
	Format::FPackageData package;
	package.header.version = 2;
	Format::FOwnedBuffer extension(std::vector<uint8_t>{ 2, 0, 0, 1 });
	FGUI_REQUIRE(slider.SetupComponentExtension(extension.View(), package));

	slider.SetValue(12.5);
	FGUI_CHECK(pTitle->GetText() == "12.5");
	slider.SetValue(50.0);
	FGUI_CHECK(Near(pGrip->Position().x, 45.0f));
	SFairyGuiEvent click;
	click.id = EFairyGuiEventId::PointerDown;
	click.stageX = 55.0f;
	click.stageY = 10.0f;
	slider.DispatchEvent(click);
	FGUI_CHECK(Near(static_cast<float>(slider.Value()), 62.5f));
}

FGUI_TEST(SliderResolvesHorizontalAndVerticalGripRelationsAfterValueChanges)
{
	CUIContext context({});
	Format::FPackageData package;
	package.header.version = 2;
	Format::FOwnedBuffer extension(std::vector<uint8_t>{ 0, 0, 0, 1 });

	CGSlider horizontal(context);
	horizontal.SetSize(112.0f, 23.0f);
	auto horizontalBar = std::make_unique<CGGraph>(context);
	CGGraph* pHorizontalBar = horizontalBar.get();
	horizontalBar->SetName("bar");
	horizontalBar->SetPosition(5.0f, 9.0f);
	horizontalBar->SetSize(100.0f, 6.0f);
	FGUI_REQUIRE(horizontal.AddChild(std::move(horizontalBar)));
	auto horizontalGrip = std::make_unique<CGGraph>(context);
	CGGraph* pHorizontalGrip = horizontalGrip.get();
	horizontalGrip->SetName("grip");
	horizontalGrip->SetPosition(101.0f, 2.0f);
	horizontalGrip->SetSize(11.0f, 20.0f);
	FGUI_REQUIRE(horizontal.AddChild(std::move(horizontalGrip)));
	FGUI_REQUIRE(pHorizontalGrip->Relations().Add(*pHorizontalBar, ERelationType::RightRight));
	FGUI_REQUIRE(horizontal.SetupComponentExtension(extension.View(), package));
	horizontal.SetValue(50.0);
	FGUI_CHECK(Near(pHorizontalBar->Size().x, 50.0f));
	FGUI_CHECK(Near(pHorizontalGrip->Position().x, 51.0f));

	CGSlider vertical(context);
	vertical.SetSize(23.0f, 112.0f);
	auto verticalBar = std::make_unique<CGGraph>(context);
	CGGraph* pVerticalBar = verticalBar.get();
	verticalBar->SetName("bar_v");
	verticalBar->SetPosition(8.0f, 7.0f);
	verticalBar->SetSize(6.0f, 100.0f);
	FGUI_REQUIRE(vertical.AddChild(std::move(verticalBar)));
	auto verticalGrip = std::make_unique<CGGraph>(context);
	CGGraph* pVerticalGrip = verticalGrip.get();
	verticalGrip->SetName("grip");
	verticalGrip->SetPosition(3.0f, 102.0f);
	verticalGrip->SetSize(20.0f, 10.0f);
	FGUI_REQUIRE(vertical.AddChild(std::move(verticalGrip)));
	FGUI_REQUIRE(pVerticalGrip->Relations().Add(*pVerticalBar, ERelationType::BottomBottom));
	FGUI_REQUIRE(vertical.SetupComponentExtension(extension.View(), package));
	vertical.SetValue(50.0);
	FGUI_CHECK(Near(pVerticalBar->Size().y, 50.0f));
	FGUI_CHECK(Near(pVerticalGrip->Position().y, 52.0f));
}

FGUI_TEST(ComboBoxPopulatesDropdownAfterInstanceItemsAreParsed)
{
	CUIContext context({});
	CGComboBox combo(context);
	combo.SetSize(132.0f, 40.0f);
	auto dropdown = std::make_unique<CGComponent>(context);
	CGComponent* pDropdown = dropdown.get();
	dropdown->SetSize(100.0f, 100.0f);
	auto list = std::make_unique<CGList>(context);
	CGList* pList = list.get();
	list->SetName("list");
	list->SetSize(94.0f, 94.0f);
	FGUI_REQUIRE(dropdown->AddChild(std::move(list)));
	combo.SetDropdown(std::move(dropdown), pList, [&context]() -> std::unique_ptr<CGObject>
	{
		auto item = std::make_unique<CGButton>(context);
		item->SetSize(102.0f, 40.0f);
		return item;
	});

	Format::FPackageData package;
	package.header.version = 2;
	package.stringTable = { "Item 1", "value-1", "Item 2", "value-2" };
	std::vector<uint8_t> payload;
	payload.push_back(static_cast<uint8_t>(Format::EWireObjectType::ComboBox));
	AppendU16(payload, 2);
	for (uint16_t index = 0; index < 2; ++index)
	{
		AppendU16(payload, 6);
		AppendU16(payload, static_cast<uint16_t>(index * 2));
		AppendU16(payload, static_cast<uint16_t>(index * 2 + 1));
		AppendU16(payload, Format::kEmptyStringIndex);
	}
	AppendU16(payload, Format::kEmptyStringIndex);
	AppendU16(payload, Format::kEmptyStringIndex);
	payload.push_back(0);
	AppendU32(payload, 10);
	payload.push_back(0);
	AppendU16(payload, 0xffffu);
	Format::FOwnedBuffer setup = MakeBlockSix(std::move(payload));
	FGUI_REQUIRE(combo.SetupComponentAfterAdd(setup.View(), package));

	FGUI_CHECK(combo.Items().size() == 2);
	FGUI_CHECK(combo.GetText() == "Item 1");
	FGUI_CHECK(pList->ChildCount() == 2);
	FGUI_CHECK(pList->ChildAt(0)->GetText() == "Item 1");
	FGUI_CHECK(pList->ChildAt(1)->GetText() == "Item 2");
	FGUI_CHECK(Near(pList->Size().x, 126.0f));
	FGUI_CHECK(Near(pList->Size().y, 80.0f));
	FGUI_CHECK(Near(pDropdown->Size().x, 132.0f));
	FGUI_CHECK(Near(pDropdown->Size().y, 86.0f));
}

FGUI_TEST(ComboBoxClipsDropdownToVisibleItemCount)
{
	CUIContext context({});
	CGComboBox combo(context);
	combo.SetSize(132.0f, 40.0f);
	auto dropdown = std::make_unique<CGComponent>(context);
	CGComponent* pDropdown = dropdown.get();
	dropdown->SetSize(100.0f, 100.0f);
	auto list = std::make_unique<CGList>(context);
	CGList* pList = list.get();
	pList->SetName("list");
	pList->SetSize(94.0f, 94.0f);
	FGUI_REQUIRE(dropdown->AddChild(std::move(list)));
	combo.SetDropdown(std::move(dropdown), pList, [&context]() -> std::unique_ptr<CGObject>
	{
		auto item = std::make_unique<CGButton>(context);
		item->SetSize(102.0f, 40.0f);
		return item;
	});

	Format::FPackageData package;
	package.header.version = 2;
	for (uint16_t index = 0; index < 8; ++index)
	{
		package.stringTable.push_back("Item " + std::to_string(index + 1));
		package.stringTable.push_back("value-" + std::to_string(index + 1));
	}
	std::vector<uint8_t> payload;
	payload.push_back(static_cast<uint8_t>(Format::EWireObjectType::ComboBox));
	AppendU16(payload, 8);
	for (uint16_t index = 0; index < 8; ++index)
	{
		AppendU16(payload, 6);
		AppendU16(payload, static_cast<uint16_t>(index * 2));
		AppendU16(payload, static_cast<uint16_t>(index * 2 + 1));
		AppendU16(payload, Format::kEmptyStringIndex);
	}
	AppendU16(payload, Format::kEmptyStringIndex);
	AppendU16(payload, Format::kEmptyStringIndex);
	payload.push_back(0);
	AppendU32(payload, 5);
	payload.push_back(0);
	AppendU16(payload, 0xffffu);
	Format::FOwnedBuffer setup = MakeBlockSix(std::move(payload));
	FGUI_REQUIRE(combo.SetupComponentAfterAdd(setup.View(), package));

	FGUI_CHECK(pList->ChildCount() == 8);
	FGUI_CHECK(Near(pList->Size().y, 200.0f));
	FGUI_CHECK(Near(pDropdown->Size().y, 206.0f));
	FGUI_CHECK(pList->DisplayContainer()->HitTest({ 10.0f, 180.0f }) != nullptr);
	FGUI_CHECK(pList->DisplayContainer()->HitTest({ 10.0f, 220.0f }) == nullptr);
}

FGUI_TEST(ComboBoxSelectsClickedDropdownItemThroughInputRouter)
{
	CUIContext context({});
	auto stage = std::make_shared<CStage>();
	CGRoot root(context, stage);
	root.SetSize(400.0f, 300.0f);
	auto combo = std::make_unique<CGComboBox>(context);
	CGComboBox* pCombo = combo.get();
	pCombo->SetPosition(20.0f, 20.0f);
	pCombo->SetSize(132.0f, 40.0f);
	auto dropdown = std::make_unique<CGComponent>(context);
	CGComponent* pDropdown = dropdown.get();
	dropdown->SetSize(100.0f, 100.0f);
	auto list = std::make_unique<CGList>(context);
	CGList* pList = list.get();
	pList->SetName("list");
	pList->SetSize(94.0f, 94.0f);
	FGUI_REQUIRE(dropdown->AddChild(std::move(list)));
	pCombo->SetDropdown(std::move(dropdown), pList, [&context]() -> std::unique_ptr<CGObject>
	{
		auto item = std::make_unique<CGButton>(context);
		item->SetSize(102.0f, 40.0f);
		return item;
	});

	Format::FPackageData package;
	package.header.version = 2;
	package.stringTable = { "Item 1", "value-1", "Item 2", "value-2" };
	std::vector<uint8_t> payload;
	payload.push_back(static_cast<uint8_t>(Format::EWireObjectType::ComboBox));
	AppendU16(payload, 2);
	for (uint16_t index = 0; index < 2; ++index)
	{
		AppendU16(payload, 6);
		AppendU16(payload, static_cast<uint16_t>(index * 2));
		AppendU16(payload, static_cast<uint16_t>(index * 2 + 1));
		AppendU16(payload, Format::kEmptyStringIndex);
	}
	AppendU16(payload, Format::kEmptyStringIndex);
	AppendU16(payload, Format::kEmptyStringIndex);
	payload.push_back(0);
	AppendU32(payload, 10);
	payload.push_back(0);
	AppendU16(payload, 0xffffu);
	Format::FOwnedBuffer setup = MakeBlockSix(std::move(payload));
	FGUI_REQUIRE(pCombo->SetupComponentExtension({}, package));
	FGUI_REQUIRE(pCombo->SetupComponentAfterAdd(setup.View(), package));
	FGUI_REQUIRE(root.AddChild(std::move(combo)));

	CInputRouter router(context, *stage, root);
	auto click = [&router](float x, float y)
	{
		FPointerInput input;
		input.screenPosition = { x, y };
		input.type = FPointerInput::EType::Down;
		router.Queue(input);
		input.type = FPointerInput::EType::Up;
		router.Queue(input);
		router.Update();
	};
	click(30.0f, 30.0f);
	FGUI_REQUIRE(root.IsPopupShown(pDropdown));
	click(30.0f, 100.0f);
	FGUI_CHECK(pCombo->SelectedIndex() == 1);
	FGUI_CHECK(pCombo->GetText() == "Item 2");
	FGUI_CHECK(!root.IsPopupShown(pDropdown));
}

FGUI_TEST(PageModeScrollPaneSynchronizesItsParentControllerBothWays)
{
	CUIContext context({});
	CGComponent parent(context);
	auto child = std::make_unique<CGComponent>(context);
	CGComponent* pChild = child.get();
	pChild->SetSize(100.0f, 100.0f);
	FGUI_REQUIRE(parent.AddChild(std::move(child)));

	Format::FPackageData package;
	package.header.version = 1;
	package.stringTable = { "pages", "p0", "Page 0", "p1", "Page 1", "p2", "Page 2" };
	auto controller = std::make_unique<CController>(parent);
	Format::FOwnedBuffer controllerData = MakeThreePageController();
	FGUI_REQUIRE(controller->Setup(controllerData.View(), package));
	CController* pController = controller.get();
	FGUI_REQUIRE(parent.AddController(std::move(controller)));

	Format::FOwnedBuffer scrollData = MakeVerticalPageScrollPane();
	Format::FFuiError error;
	FGUI_REQUIRE(pChild->SetupScrollPane(scrollData.View(), package, error));
	CScrollPane* pPane = pChild->ScrollPane();
	FGUI_REQUIRE(pPane != nullptr);
	pPane->SetContentSize(100.0f, 300.0f);
	pPane->SetPageController(pController);

	FGUI_REQUIRE(pController->SetSelectedIndex(2));
	FGUI_CHECK(Near(pPane->Position().y, 200.0f));
	pPane->SetPosition(0.0f, 110.0f, false);
	FGUI_CHECK(pController->SelectedIndex() == 1);
	FGUI_CHECK(Near(pPane->Position().y, 100.0f));
}

FGUI_TEST(PageModeScrollPanePublishesTheSettledPageAfterDragging)
{
	CUIContext context({});
	CGComponent parent(context);
	auto child = std::make_unique<CGComponent>(context);
	CGComponent* pChild = child.get();
	pChild->SetSize(100.0f, 100.0f);
	FGUI_REQUIRE(parent.AddChild(std::move(child)));

	Format::FPackageData package;
	package.header.version = 1;
	package.stringTable = { "pages", "p0", "Page 0", "p1", "Page 1", "p2", "Page 2" };
	auto controller = std::make_unique<CController>(parent);
	Format::FOwnedBuffer controllerData = MakeThreePageController();
	FGUI_REQUIRE(controller->Setup(controllerData.View(), package));
	CController* pController = controller.get();
	FGUI_REQUIRE(parent.AddController(std::move(controller)));

	Format::FOwnedBuffer scrollData = MakeScrollPane(0, 3, 8 | 256);
	Format::FFuiError error;
	FGUI_REQUIRE(pChild->SetupScrollPane(scrollData.View(), package, error));
	CScrollPane* pPane = pChild->ScrollPane();
	FGUI_REQUIRE(pPane != nullptr);
	pPane->SetContentSize(300.0f, 100.0f);
	pPane->SetPageController(pController);

	SFairyGuiEvent down;
	down.id = EFairyGuiEventId::PointerDown;
	down.pointerId = 17;
	down.stageX = 90.0f;
	down.stageY = 50.0f;
	pChild->DispatchEvent(down);
	SFairyGuiEvent move = down;
	move.id = EFairyGuiEventId::PointerMove;
	move.stageX = 10.0f;
	pChild->DispatchEvent(move);
	FGUI_CHECK(Near(pPane->Position().x, 80.0f));
	FGUI_CHECK(pController->SelectedIndex() == 0);
	SFairyGuiEvent up = move;
	up.id = EFairyGuiEventId::PointerUp;
	pChild->DispatchEvent(up);

	FGUI_CHECK(pController->SelectedIndex() == 1);
	FGUI_CHECK(Near(pPane->Position().x, 100.0f));
}

FGUI_TEST(ListSingleColumnLayoutUsesAvailableWidthAndGap)
{
	CUIContext context({});
	CGList list(context);
	list.SetSize(120.0f, 200.0f);
	auto first = std::make_unique<CGImage>(context);
	first->SetSize(20.0f, 30.0f);
	auto second = std::make_unique<CGImage>(context);
	second->SetSize(20.0f, 40.0f);
	FGUI_REQUIRE(list.AddChild(std::move(first)));
	FGUI_REQUIRE(list.AddChild(std::move(second)));
	FGUI_CHECK(Near(list.ChildAt(0)->Size().x, 120.0f));
	FGUI_CHECK(Near(list.ChildAt(0)->Position().y, 0.0f));
	FGUI_CHECK(Near(list.ChildAt(1)->Position().y, 30.0f));
}

FGUI_TEST(ListResizeRefreshesNestedSwipeRowScrollBounds)
{
	CUIContext context({});
	Format::FPackageData package;
	Format::FFuiError error;

	auto item = std::make_unique<CGComponent>(context);
	CGComponent* const pItem = item.get();
	pItem->SetSize(720.0f, 88.0f);
	Format::FOwnedBuffer scrollData = MakeScrollPane(0, 3, 648);
	FGUI_REQUIRE(pItem->SetupScrollPane(scrollData.View(), package, error));

	auto divider = std::make_unique<CGGraph>(context);
	CGGraph* const pDivider = divider.get();
	pDivider->SetPosition(0.0f, 86.0f);
	pDivider->SetSize(1000.0f, 2.0f);
	FGUI_REQUIRE(pDivider->Relations().Add(*pItem, ERelationType::Width));
	FGUI_REQUIRE(pItem->AddChild(std::move(divider)));

	auto stick = std::make_unique<CGGraph>(context);
	CGGraph* const pStick = stick.get();
	pStick->SetPosition(720.0f, 0.0f);
	pStick->SetSize(140.0f, 88.0f);
	FGUI_REQUIRE(pStick->Relations().Add(*pItem, ERelationType::LeftRight));
	FGUI_REQUIRE(pItem->AddChild(std::move(stick)));

	auto remove = std::make_unique<CGGraph>(context);
	CGGraph* const pRemove = remove.get();
	pRemove->SetPosition(860.0f, 0.0f);
	pRemove->SetSize(140.0f, 88.0f);
	FGUI_REQUIRE(pRemove->Relations().Add(*pItem, ERelationType::LeftRight));
	FGUI_REQUIRE(pItem->AddChild(std::move(remove)));
	FGUI_REQUIRE(pItem->ResolveRelations());
	FGUI_CHECK(Near(pItem->ScrollPane()->ContentSize().x, 1000.0f));

	CGList list(context);
	list.SetSize(472.0f, 200.0f);
	FGUI_REQUIRE(list.AddChild(std::move(item)));

	FGUI_CHECK(Near(pItem->Size().x, 472.0f));
	FGUI_CHECK(Near(pDivider->Size().x, 752.0f));
	FGUI_CHECK(Near(pStick->Position().x, 472.0f));
	FGUI_CHECK(Near(pRemove->Position().x, 612.0f));
	FGUI_CHECK(Near(pItem->ScrollPane()->ContentSize().x, 752.0f));
	pItem->ScrollPane()->SetPosition(1000.0f, 0.0f, false);
	FGUI_CHECK(Near(pItem->ScrollPane()->Position().x, 280.0f));
}

FGUI_TEST(PublicObjectInterfaceFindsNamedDirectComponentChildren)
{
	CUIContext context({});
	CGComponent component(context);
	auto child = std::make_unique<CGImage>(context);
	child->SetName("bagBtn");
	const SFairyGuiObjectHandle childHandle = child->GetHandle();
	FGUI_REQUIRE(component.AddChild(std::move(child)));

	IFairyGuiObject* const pPublicComponent = &component;
	FGUI_CHECK(pPublicComponent->GetChild("bagBtn") == childHandle);
	FGUI_CHECK(!pPublicComponent->GetChild("missing").IsValid());
	CGImage leaf(context);
	FGUI_CHECK(!static_cast<IFairyGuiObject*>(&leaf)->GetChild("anything").IsValid());
}

FGUI_TEST(PublicObjectBringToFrontUpdatesPainterAndHitTestOrder)
{
	CUIContext context({});
	CGComponent root(context);
	root.SetSize(100.0f, 100.0f);
	auto closeButton = std::make_unique<CGImage>(context);
	auto overlay = std::make_unique<CGImage>(context);
	CGObject* const pCloseButton = closeButton.get();
	CGObject* const pOverlay = overlay.get();
	closeButton->SetSize(50.0f, 50.0f);
	overlay->SetSize(50.0f, 50.0f);
	FGUI_REQUIRE(root.AddChild(std::move(closeButton)));
	FGUI_REQUIRE(root.AddChild(std::move(overlay)));
	FGUI_CHECK(root.ContentContainer()->HitTest({ 10.0f, 10.0f }) == pOverlay->DisplayObject());

	IFairyGuiObject* const pPublicCloseButton = pCloseButton;
	FGUI_REQUIRE(pPublicCloseButton->BringToFront());
	FGUI_CHECK(root.ChildAt(1) == pCloseButton);
	FGUI_CHECK(root.ContentContainer()->HitTest({ 10.0f, 10.0f }) == pCloseButton->DisplayObject());

	CGImage detached(context);
	FGUI_CHECK(!static_cast<IFairyGuiObject*>(&detached)->BringToFront());
}

FGUI_TEST(ComponentRenderOrderChangesPainterAndHitTestOrderWithoutChangingLogicalChildren)
{
	CUIContext context({});
	CGComponent component(context);
	component.SetSize(100.0f, 100.0f);
	auto first = std::make_unique<CGImage>(context);
	auto second = std::make_unique<CGImage>(context);
	auto third = std::make_unique<CGImage>(context);
	CGObject* const pFirst = first.get();
	CGObject* const pSecond = second.get();
	CGObject* const pThird = third.get();
	first->SetSize(50.0f, 50.0f);
	second->SetSize(50.0f, 50.0f);
	third->SetSize(50.0f, 50.0f);
	FGUI_REQUIRE(component.AddChild(std::move(first)));
	FGUI_REQUIRE(component.AddChild(std::move(second)));
	FGUI_REQUIRE(component.AddChild(std::move(third)));

	component.SetChildrenRenderOrder(EChildrenRenderOrder::Descent);
	FGUI_CHECK(component.ChildAt(0) == pFirst);
	FGUI_CHECK(component.ChildAt(1) == pSecond);
	FGUI_CHECK(component.ChildAt(2) == pThird);
	FGUI_CHECK(component.ContentContainer()->ChildAt(2) == pFirst->DisplayObject());
	FGUI_CHECK(component.ContentContainer()->HitTest({ 10.0f, 10.0f }) == pFirst->DisplayObject());

	component.SetChildrenRenderOrder(EChildrenRenderOrder::Arch);
	component.SetApexIndex(1);
	FGUI_CHECK(component.ContentContainer()->ChildAt(0) == pFirst->DisplayObject());
	FGUI_CHECK(component.ContentContainer()->ChildAt(1) == pThird->DisplayObject());
	FGUI_CHECK(component.ContentContainer()->ChildAt(2) == pSecond->DisplayObject());
	FGUI_CHECK(component.ContentContainer()->HitTest({ 10.0f, 10.0f }) == pSecond->DisplayObject());
}

FGUI_TEST(ListSynchronizesSelectionControllerBothWays)
{
	CUIContext context({});
	CGComponent parent(context);
	auto list = std::make_unique<CGList>(context);
	CGList* const pList = list.get();
	pList->SetSize(100.0f, 100.0f);
	for (int index = 0; index < 3; ++index)
	{
		auto item = std::make_unique<CGImage>(context);
		item->SetSize(10.0f, 10.0f);
		FGUI_REQUIRE(pList->AddChild(std::move(item)));
	}
	FGUI_REQUIRE(parent.AddChild(std::move(list)));

	Format::FPackageData package;
	package.header.version = 1;
	package.stringTable = { "pages", "p0", "Page 0", "p1", "Page 1", "p2", "Page 2" };
	auto controller = std::make_unique<CController>(parent);
	Format::FOwnedBuffer controllerData = MakeThreePageController();
	FGUI_REQUIRE(controller->Setup(controllerData.View(), package));
	CController* const pController = controller.get();
	FGUI_REQUIRE(parent.AddController(std::move(controller)));
	pList->SetSelectionController(pController);

	pList->SetSelectedIndex(2);
	FGUI_CHECK(pController->SelectedIndex() == 2);
	FGUI_REQUIRE(pController->SetSelectedIndex(1));
	FGUI_CHECK(pList->SelectedIndex() == 1);
}

FGUI_TEST(ListAlignmentAndFoldInvisibleItemsMatchExportedSemantics)
{
	CUIContext context({});
	CGList list(context);
	list.SetSize(100.0f, 100.0f);
	for (int index = 0; index < 3; ++index)
	{
		auto item = std::make_unique<CGImage>(context);
		item->SetSize(10.0f, 10.0f);
		if (index == 1) item->SetVisible(false);
		FGUI_REQUIRE(list.AddChild(std::move(item)));
	}
	FGUI_CHECK(Near(list.ChildAt(2)->Position().y, 20.0f));
	list.SetFoldInvisibleItems(true);
	FGUI_CHECK(Near(list.ChildAt(2)->Position().y, 10.0f));
	list.SetAlignment(0, 1);
	FGUI_CHECK(Near(list.ChildAt(0)->Position().y, 40.0f));
	FGUI_CHECK(Near(list.ChildAt(2)->Position().y, 50.0f));
}

FGUI_TEST(VirtualListRangeIncludesOverscanAndClampsAtEnd)
{
	const FVirtualListRange middle = CVirtualListLayout::Calculate(125.0f, 50.0f, 10.0f, 0.0f, 100, 1);
	FGUI_CHECK(middle.first == 11);
	FGUI_CHECK(middle.count == 8);
	const FVirtualListRange end = CVirtualListLayout::Calculate(990.0f, 50.0f, 10.0f, 0.0f, 100, 1);
	FGUI_CHECK(end.first == 98);
	FGUI_CHECK(end.count == 2);
	FGUI_CHECK(Near(CVirtualListLayout::ContentExtent(10.0f, 2.0f, 4), 46.0f));
}

FGUI_TEST(ObjectPoolReusesObjectWithoutInvalidatingHandle)
{
	CUIContext context({});
	CGObjectPool pool;
	auto image = std::make_unique<CGImage>(context);
	image->SetResourceUrl("ui://pool/image");
	const SFairyGuiObjectHandle handle = image->GetHandle();
	CGObject* const original = image.get();
	pool.Return(std::move(image));
	FGUI_CHECK(pool.Count() == 1);
	auto reused = pool.Acquire("ui://pool/image", {});
	FGUI_REQUIRE(reused != nullptr);
	FGUI_CHECK(reused.get() == original);
	FGUI_CHECK(reused->GetHandle() == handle);
	FGUI_CHECK(context.Objects().Resolve(handle) == reused.get());
	FGUI_CHECK(reused->IsVisible());
}

FGUI_TEST(VirtualListCreatesOnlyVisibleCells)
{
	CUIContext context({});
	CGList list(context);
	list.SetSize(120.0f, 50.0f);
	list.SetDefaultItemUrl("ui://virtual/item");
	size_t created = 0;
	FGUI_REQUIRE(list.EnableVirtual(1000, 10.0f,
		[&context, &created](size_t)
		{
			++created;
			auto item = std::make_unique<CGImage>(context);
			item->SetResourceUrl("ui://virtual/item");
			return item;
		}));
	FGUI_CHECK(list.IsVirtual());
	FGUI_CHECK(list.ChildCount() == 8);
	FGUI_CHECK(created == 8);
	FGUI_CHECK(Near(list.ChildAt(7)->Position().y, 70.0f));
	list.RefreshVirtualItems();
	FGUI_CHECK(created == 8);
	FGUI_CHECK(list.ChildCount() == 8);
}

FGUI_TEST(VirtualListPoolsItemsByProvidedResourceUrl)
{
	CUIContext context({});
	CGList list(context);
	list.SetSize(120.0f, 20.0f);
	list.SetDefaultItemUrl("ui://virtual/left");
	size_t created = 0;
	auto resourceUrl = [](size_t index)
	{
		return index % 2 == 0 ? std::string("ui://virtual/left")
			: std::string("ui://virtual/right");
	};
	FGUI_REQUIRE(list.EnableVirtual(4, 10.0f,
		[&context, &created, resourceUrl](size_t index)
		{
			++created;
			auto item = std::make_unique<CGImage>(context);
			item->SetResourceUrl(resourceUrl(index));
			return item;
		}, {}, resourceUrl));
	FGUI_REQUIRE(list.ChildCount() == 4);
	for (size_t index = 0; index < list.ChildCount(); ++index)
		FGUI_CHECK(list.ChildAt(index)->ResourceUrl() == resourceUrl(index));
	FGUI_CHECK(created == 4);

	list.RefreshVirtualItems();
	FGUI_CHECK(created == 4);
	for (size_t index = 0; index < list.ChildCount(); ++index)
		FGUI_CHECK(list.ChildAt(index)->ResourceUrl() == resourceUrl(index));
}

FGUI_TEST(VirtualListSettlesNestedRelationsAfterEveryRender)
{
	CUIContext context({});
	CGList list(context);
	list.SetSize(100.0f, 20.0f);
	list.SetDefaultItemUrl("ui://virtual/chat");
	auto createItem = [&context](size_t)
	{
		auto item = std::make_unique<CGComponent>(context);
		item->SetResourceUrl("ui://virtual/chat");
		item->SetSize(100.0f, 10.0f);
		auto bubble = std::make_unique<CGImage>(context);
		bubble->SetName("bubble");
		bubble->SetSize(80.0f, 10.0f);
		CGImage* const pBubble = bubble.get();
		auto text = std::make_unique<CGImage>(context);
		text->SetName("text");
		text->SetSize(80.0f, 10.0f);
		CGImage* const pText = text.get();
		if (!item->AddChild(std::move(bubble)) || !item->AddChild(std::move(text))
			|| !pBubble->Relations().Add(*pText, ERelationType::Width))
		{
			return std::unique_ptr<CGObject>{};
		}
		return std::unique_ptr<CGObject>(std::move(item));
	};
	auto renderItem = [](size_t index, CGObject& item)
	{
		auto* const pComponent = dynamic_cast<CGComponent*>(&item);
		if (pComponent == nullptr) return;
		CGObject* const pText = pComponent->FindChildByName("text");
		if (pText != nullptr) pText->SetSize(index == 0 ? 20.0f : 40.0f, 10.0f);
	};
	FGUI_REQUIRE(list.EnableVirtual(1, 10.0f, createItem, renderItem));
	auto* pItem = dynamic_cast<CGComponent*>(list.ChildAt(0));
	FGUI_REQUIRE(pItem != nullptr);
	FGUI_CHECK(Near(pItem->FindChildByName("bubble")->Size().x, 20.0f));

	list.SetVirtualItemCount(2);
	FGUI_REQUIRE(list.ChildCount() == 2);
	pItem = dynamic_cast<CGComponent*>(list.ChildAt(1));
	FGUI_REQUIRE(pItem != nullptr);
	FGUI_CHECK(Near(pItem->FindChildByName("bubble")->Size().x, 40.0f));
}

FGUI_TEST(VirtualListClickKeepsRevealedNestedSwipeRowOpen)
{
	std::vector<uint8_t> listPayload;
	listPayload.push_back(0); // Single-column layout.
	listPayload.push_back(0); // Single selection.
	listPayload.push_back(0); // Left aligned.
	listPayload.push_back(0); // Top aligned.
	for (int index = 0; index < 4; ++index) AppendU16(listPayload, 0);
	listPayload.push_back(1); // Auto-resize items.
	listPayload.push_back(0); // Ascent render order.
	AppendU16(listPayload, 0); // Apex index.
	listPayload.push_back(0); // No margin.
	listPayload.push_back(2); // Scroll overflow.
	listPayload.push_back(0); // No clip softness.
	listPayload.push_back(1); // Scroll the clicked item into view.
	listPayload.push_back(0); // Do not fold invisible items.

	std::vector<uint8_t> scrollPayload;
	scrollPayload.push_back(1); // Vertical scrolling.
	scrollPayload.push_back(3); // Hidden scroll bars.
	AppendU32(scrollPayload, 0);
	scrollPayload.push_back(0);
	for (int index = 0; index < 4; ++index)
		AppendU16(scrollPayload, Format::kNullStringIndex);

	Format::FPackageData package;
	package.header.version = 2;
	Format::FOwnedBuffer setup = MakeListWithScrollPane(
		std::move(listPayload), std::move(scrollPayload));
	CUIContext context({});
	CGList list(context);
	list.SetSize(200.0f, 160.0f);
	FGUI_REQUIRE(list.SetupList(setup.View(), package));
	list.SetDefaultItemUrl("ui://scroll/row");
	size_t renderCount = 0;
	FGUI_REQUIRE(list.EnableVirtual(10, 80.0f,
		[&context, &package](size_t)
		{
			auto row = std::make_unique<CGComponent>(context);
			row->SetResourceUrl("ui://scroll/row");
			row->SetSize(300.0f, 80.0f);
			Format::FOwnedBuffer rowScrollData = MakeScrollPane(0, 3, 128);
			Format::FFuiError error;
			if (!row->SetupScrollPane(rowScrollData.View(), package, error)) return std::unique_ptr<CGObject>{};
			auto action = std::make_unique<CGButton>(context);
			action->SetName("b0");
			action->SetPosition(200.0f, 0.0f);
			action->SetSize(100.0f, 80.0f);
			if (!row->AddChild(std::move(action)) || !row->ResolveRelations())
				return std::unique_ptr<CGObject>{};
			return std::unique_ptr<CGObject>(std::move(row));
		},
		[&renderCount](size_t, CGObject& item)
		{
			++renderCount;
			if (auto* const pRow = dynamic_cast<CGComponent*>(&item))
				pRow->ScrollPane()->SetPosition(0.0f, 0.0f, false);
		}));

	auto* const pFirstRow = dynamic_cast<CGComponent*>(list.ChildAt(0));
	FGUI_REQUIRE(pFirstRow != nullptr && pFirstRow->ScrollPane() != nullptr);
	pFirstRow->ScrollPane()->SetPosition(100.0f, 0.0f, false);
	const size_t renderCountBeforeClick = renderCount;
	CGObject* const pAction = pFirstRow->ChildAt(0);
	FGUI_REQUIRE(pAction != nullptr);
	pAction->DispatchEvent(EFairyGuiEventId::Click);

	auto* const pVisibleFirstRow = dynamic_cast<CGComponent*>(list.ChildAt(0));
	FGUI_REQUIRE(pVisibleFirstRow != nullptr && pVisibleFirstRow->ScrollPane() != nullptr);
	FGUI_CHECK(renderCount == renderCountBeforeClick);
	FGUI_CHECK(Near(pVisibleFirstRow->ScrollPane()->Position().x, 100.0f));
}

FGUI_TEST(VirtualListExportedScrollPaneSupportsDragAndNavigation)
{
	std::vector<uint8_t> listPayload;
	listPayload.push_back(0); // Single-column layout.
	listPayload.push_back(0); // Single selection.
	listPayload.push_back(0); // Left aligned.
	listPayload.push_back(0); // Top aligned.
	for (int index = 0; index < 4; ++index) AppendU16(listPayload, 0); // Gaps and counts.
	listPayload.push_back(1); // Auto-resize items.
	listPayload.push_back(0); // Ascent render order.
	AppendU16(listPayload, 0); // Apex index.
	listPayload.push_back(0); // No margin.
	listPayload.push_back(2); // Scroll overflow.
	listPayload.push_back(0); // No clip softness.

	std::vector<uint8_t> scrollPayload;
	scrollPayload.push_back(1); // Vertical scrolling.
	scrollPayload.push_back(0); // Default scroll-bar display.
	AppendU32(scrollPayload, 0); // Default behavior flags.
	scrollPayload.push_back(0); // No scroll-bar margin.
	for (int index = 0; index < 4; ++index)
		AppendU16(scrollPayload, Format::kNullStringIndex); // No auxiliary resources.

	Format::FOwnedBuffer setup = MakeListWithScrollPane(
		std::move(listPayload), std::move(scrollPayload));
	Format::FPackageData package;
	CUIContext context({});
	CGList list(context);
	list.SetSize(380.0f, 473.0f);
	FGUI_REQUIRE(list.SetupList(setup.View(), package));
	FGUI_REQUIRE(list.ScrollPane() != nullptr);
	list.SetDefaultItemUrl("ui://virtual/mail");
	FGUI_REQUIRE(list.EnableVirtual(1000, 125.0f,
		[&context](size_t)
		{
			auto item = std::make_unique<CGImage>(context);
			item->SetResourceUrl("ui://virtual/mail");
			return item;
		}));

	FGUI_CHECK(list.GetFirstVisibleListItem() == 0);
	SFairyGuiEvent down;
	down.id = EFairyGuiEventId::PointerDown;
	down.pointerId = 7;
	down.stageY = 400.0f;
	list.DispatchEvent(down);
	SFairyGuiEvent move;
	move.id = EFairyGuiEventId::PointerMove;
	move.pointerId = 7;
	move.stageY = 0.0f;
	list.DispatchEvent(move);
	FGUI_CHECK(list.ScrollPane()->Position().y > 0.0f);
	FGUI_CHECK(list.GetFirstVisibleListItem() > 0);
	SFairyGuiEvent up;
	up.id = EFairyGuiEventId::PointerUp;
	up.pointerId = 7;
	up.stageY = 0.0f;
	list.DispatchEvent(up);

	FGUI_REQUIRE(list.SetListSelectedIndex(500));
	FGUI_REQUIRE(list.ScrollListItemIntoView(500, true));
	FGUI_CHECK(list.GetListSelectedIndex() == 500);
	FGUI_CHECK(list.GetFirstVisibleListItem() == 499);
	FGUI_REQUIRE(list.ScrollToTop());
	FGUI_CHECK(list.GetFirstVisibleListItem() == 0);
	FGUI_REQUIRE(list.ScrollToBottom());
	FGUI_CHECK(list.GetFirstVisibleListItem() > 990);
}

FGUI_TEST(TreeExpansionControlsVisibleCellsAndSelection)
{
	CUIContext context({});
	CGTree tree(context);
	std::unique_ptr<CGTreeNode> folder = std::make_unique<CGTreeNode>(true);
	CGTreeNode* const folderNode = folder.get();
	auto folderCell = std::make_unique<CGImage>(context);
	FGUI_REQUIRE(tree.AddNode(tree.RootNode(), std::move(folder), std::move(folderCell)) == folderNode);
	std::unique_ptr<CGTreeNode> leaf = std::make_unique<CGTreeNode>(false);
	CGTreeNode* const leafNode = leaf.get();
	auto leafCell = std::make_unique<CGImage>(context);
	FGUI_REQUIRE(tree.AddNode(*folderNode, std::move(leaf), std::move(leafCell)) == leafNode);
	FGUI_CHECK(!leafNode->Cell()->IsVisible());
	folderNode->SetExpanded(true);
	FGUI_CHECK(leafNode->Cell()->IsVisible());
	tree.SelectNode(leafNode);
	FGUI_CHECK(tree.SelectedNode() == leafNode);
	tree.CollapseAll(tree.RootNode());
	FGUI_CHECK(!folderNode->IsExpanded());
	FGUI_CHECK(!leafNode->Cell()->IsVisible());
}

FGUI_TEST(RootPositionsAndClosesPopupWithoutDestroyingIt)
{
	CUIContext context({});
	auto stage = std::make_shared<CStage>();
	CGRoot root(context, stage);
	root.SetSize(200.0f, 120.0f);
	auto target = std::make_unique<CGImage>(context);
	target->SetPosition(170.0f, 90.0f);
	target->SetSize(20.0f, 20.0f);
	CGImage* pTarget = target.get();
	FGUI_REQUIRE(root.AddChild(std::move(target)));
	auto popup = std::make_unique<CGComponent>(context);
	popup->SetSize(80.0f, 50.0f);
	CGObject* pPopup = root.ShowPopup(std::move(popup), pTarget, EPopupDirection::Auto);
	FGUI_REQUIRE(pPopup != nullptr);
	FGUI_CHECK(root.PopupCount() == 1);
	FGUI_CHECK(Near(pPopup->Position().x, 120.0f));
	FGUI_CHECK(Near(pPopup->Position().y, 40.0f));
	root.HidePopup(pPopup);
	FGUI_CHECK(!pPopup->IsVisible());
	FGUI_CHECK(root.PopupCount() == 0);
	FGUI_CHECK(context.Objects().Resolve(pPopup->GetHandle()) == pPopup);
}

FGUI_TEST(ContainerHitTestUsesReversePainterOrder)
{
	auto root = std::make_shared<CContainer>();
	root->SetSize({ 100.0f, 100.0f });
	auto back = std::make_shared<CDisplayObject>();
	auto front = std::make_shared<CDisplayObject>();
	back->SetSize({ 50.0f, 50.0f });
	front->SetSize({ 50.0f, 50.0f });
	FGUI_REQUIRE(root->AddChild(back));
	FGUI_REQUIRE(root->AddChild(front));
	FGUI_CHECK(root->HitTest({ 10.0f, 10.0f }) == front.get());
}

FGUI_TEST(DrawListOnlyMergesAdjacentCompatibleCommands)
{
	CDrawList drawList;
	FDrawState firstState;
	firstState.texture = 7;
	FDrawState secondState;
	secondState.texture = 8;
	const FMatrix2D transform;
	FGUI_REQUIRE(CGeometryBuilder::AddQuad(drawList, firstState, transform,
		{ 0.0f, 0.0f, 10.0f, 10.0f }, { 0.0f, 0.0f, 1.0f, 1.0f }, 0xffffffffu));
	FGUI_REQUIRE(CGeometryBuilder::AddQuad(drawList, firstState, transform,
		{ 10.0f, 0.0f, 10.0f, 10.0f }, { 0.0f, 0.0f, 1.0f, 1.0f }, 0xffffffffu));
	FGUI_REQUIRE(CGeometryBuilder::AddQuad(drawList, secondState, transform,
		{ 20.0f, 0.0f, 10.0f, 10.0f }, { 0.0f, 0.0f, 1.0f, 1.0f }, 0xffffffffu));
	FGUI_REQUIRE(CGeometryBuilder::AddQuad(drawList, firstState, transform,
		{ 30.0f, 0.0f, 10.0f, 10.0f }, { 0.0f, 0.0f, 1.0f, 1.0f }, 0xffffffffu));
	FGUI_CHECK(drawList.Commands().size() == 3);
	FGUI_CHECK(drawList.Commands()[0].indexCount == 12);
	FGUI_CHECK(drawList.Commands()[1].indexCount == 6);
	FGUI_CHECK(drawList.Commands()[2].indexCount == 6);
}

FGUI_TEST(DrawListSeparatesCommandsWithDifferentClipSoftness)
{
	CDrawList drawList;
	FDrawState firstState;
	firstState.clip.enabled = true;
	firstState.clip.rectangle = { 0.0f, 0.0f, 40.0f, 40.0f };
	firstState.clip.softness = { 2.0f, 3.0f, 2.0f, 3.0f };
	FDrawState secondState = firstState;
	secondState.clip.softness.left = 5.0f;
	const FMatrix2D transform;
	FGUI_REQUIRE(CGeometryBuilder::AddQuad(drawList, firstState, transform,
		{ 0.0f, 0.0f, 10.0f, 10.0f }, { 0.0f, 0.0f, 1.0f, 1.0f }, 0xffffffffu));
	FGUI_REQUIRE(CGeometryBuilder::AddQuad(drawList, secondState, transform,
		{ 10.0f, 0.0f, 10.0f, 10.0f }, { 0.0f, 0.0f, 1.0f, 1.0f }, 0xffffffffu));
	FGUI_CHECK(drawList.Commands().size() == 2);
}

FGUI_TEST(NestedSoftClipPreservesTheSoftnessOfEachContributingEdge)
{
	auto root = std::make_shared<CContainer>();
	root->SetSize({ 100.0f, 100.0f });
	root->SetClipRectangle({ 0.0f, 0.0f, 100.0f, 100.0f }, { 10.0f, 20.0f });
	auto nested = std::make_shared<CContainer>();
	nested->SetPosition({ 20.0f, 10.0f });
	nested->SetScale({ 2.0f, 3.0f });
	nested->SetSize({ 100.0f, 100.0f });
	nested->SetClipRectangle({ 0.0f, 0.0f, 100.0f, 100.0f }, { 3.0f, 4.0f });
	auto content = std::make_shared<CShapeNode>();
	content->SetSize({ 100.0f, 100.0f });
	content->SetShape(1, 0.0f, {}, { 1.0f, 1.0f, 1.0f, 1.0f });
	FGUI_REQUIRE(nested->AddChild(content));
	FGUI_REQUIRE(root->AddChild(nested));
	CDrawList drawList;
	root->Render(drawList);
	FGUI_REQUIRE(drawList.Commands().size() == 1);
	const FClipState& clip = drawList.Commands()[0].state.clip;
	FGUI_CHECK(Near(clip.rectangle.x, 20.0f));
	FGUI_CHECK(Near(clip.rectangle.y, 10.0f));
	FGUI_CHECK(Near(clip.rectangle.width, 80.0f));
	FGUI_CHECK(Near(clip.rectangle.height, 90.0f));
	FGUI_CHECK(Near(clip.softness.left, 6.0f));
	FGUI_CHECK(Near(clip.softness.top, 12.0f));
	FGUI_CHECK(Near(clip.softness.right, 10.0f));
	FGUI_CHECK(Near(clip.softness.bottom, 20.0f));
}

FGUI_TEST(ComponentBlueprintAcceptsFiniteNonNegativeClipSoftness)
{
	Format::FPackageData package;
	Format::FPackageItem item;
	item.type = Format::EWirePackageItemType::Component;
	item.id = "soft";
	Format::FOwnedBuffer owned = MakeSoftClippedComponent(7.0f, 9.0f);
	item.rawData = owned.View();
	auto parsed = Format::CComponentBlueprintParser::Parse(package, item);
	FGUI_REQUIRE(parsed);
	FGUI_CHECK(parsed.Value().hasClipSoftness);
	FGUI_CHECK(Near(parsed.Value().clipSoftnessX, 7.0f));
	FGUI_CHECK(Near(parsed.Value().clipSoftnessY, 9.0f));

	Format::FOwnedBuffer invalidOwned = MakeSoftClippedComponent(-1.0f, 2.0f);
	item.rawData = invalidOwned.View();
	auto invalid = Format::CComponentBlueprintParser::Parse(package, item);
	FGUI_CHECK(!invalid);
	FGUI_CHECK(invalid.Error().code == Format::EFuiErrorCode::MalformedRecord);
}

FGUI_TEST(ComponentBlueprintRejectsNegativeDimensionsAndUnknownOverflowMode)
{
	auto makeHeader = [](int32_t width, uint8_t overflow)
	{
		std::vector<uint8_t> bytes;
		bytes.push_back(1);
		bytes.push_back(1);
		AppendU16(bytes, 4);
		AppendU32(bytes, static_cast<uint32_t>(width));
		AppendU32(bytes, 32);
		bytes.push_back(0); // No size limits.
		bytes.push_back(0); // No pivot.
		bytes.push_back(0); // No margin.
		bytes.push_back(overflow);
		bytes.push_back(0); // No clip softness.
		return Format::FOwnedBuffer(std::move(bytes));
	};
	Format::FPackageData package;
	Format::FPackageItem item;
	item.type = Format::EWirePackageItemType::Component;
	item.id = "invalid";
	Format::FOwnedBuffer negative = makeHeader(-1, 0);
	item.rawData = negative.View();
	auto parsed = Format::CComponentBlueprintParser::Parse(package, item);
	FGUI_CHECK(!parsed);
	FGUI_CHECK(parsed.Error().code == Format::EFuiErrorCode::MalformedRecord);
	Format::FOwnedBuffer overflow = makeHeader(64, 3);
	item.rawData = overflow.View();
	parsed = Format::CComponentBlueprintParser::Parse(package, item);
	FGUI_CHECK(!parsed);
	FGUI_CHECK(parsed.Error().code == Format::EFuiErrorCode::MalformedRecord);
}

FGUI_TEST(ListSetupRetainsExportedClipSoftness)
{
	CUIContext context({});
	CGList list(context);
	std::vector<uint8_t> payload;
	payload.push_back(0); // Single-column layout.
	payload.push_back(0); // Single selection.
	payload.push_back(0); // Left aligned.
	payload.push_back(0); // Top aligned.
	AppendU16(payload, 0); // Line gap.
	AppendU16(payload, 0); // Column gap.
	AppendU16(payload, 0); // Line count.
	AppendU16(payload, 0); // Column count.
	payload.push_back(1); // Auto-resize items.
	payload.push_back(0); // Ascent render order.
	AppendU16(payload, 0); // Apex index.
	payload.push_back(0); // No margin.
	payload.push_back(1); // Hidden overflow.
	payload.push_back(1); // Clip softness follows.
	AppendF32(payload, 5.0f);
	AppendF32(payload, 7.0f);
	Format::FOwnedBuffer setup = MakeBlockFive(std::move(payload));
	Format::FPackageData package;
	FGUI_REQUIRE(list.SetupList(setup.View(), package));
	FGUI_CHECK(Near(list.ClipSoftness().x, 5.0f));
	FGUI_CHECK(Near(list.ClipSoftness().y, 7.0f));
}

FGUI_TEST(PaginationListDerivesMissingRowAndColumnCounts)
{
	CUIContext context({});
	CGList list(context);
	std::vector<uint8_t> payload;
	payload.push_back(4); // Pagination layout.
	payload.push_back(0); // Single selection.
	payload.push_back(0); // Left aligned.
	payload.push_back(0); // Top aligned.
	AppendU16(payload, 5); // Line gap.
	AppendU16(payload, 5); // Column gap.
	AppendU16(payload, 0); // Derive line count from the view height.
	AppendU16(payload, 0); // Derive column count from the view width.
	payload.push_back(1); // Auto-resize items.
	payload.push_back(0); // Ascent render order.
	AppendU16(payload, 0); // Apex index.
	payload.push_back(0); // No margin.
	payload.push_back(0); // Visible overflow.
	payload.push_back(0); // No clip softness.
	Format::FOwnedBuffer setup = MakeBlockFive(std::move(payload));
	Format::FPackageData package;
	FGUI_REQUIRE(list.SetupList(setup.View(), package));
	list.SetSize(525.0f, 332.0f);
	for (int index = 0; index < 16; ++index)
	{
		auto item = std::make_unique<CGComponent>(context);
		item->SetSize(100.0f, 100.0f);
		FGUI_REQUIRE(list.AddChild(std::move(item)));
	}
	FGUI_CHECK(Near(list.ChildAt(0)->Position().x, 0.0f));
	FGUI_CHECK(Near(list.ChildAt(0)->Position().y, 0.0f));
	FGUI_CHECK(Near(list.ChildAt(4)->Position().x, 420.0f));
	FGUI_CHECK(Near(list.ChildAt(5)->Position().x, 0.0f));
	FGUI_CHECK(Near(list.ChildAt(5)->Position().y, 105.0f));
	FGUI_CHECK(Near(list.ChildAt(14)->Position().x, 420.0f));
	FGUI_CHECK(Near(list.ChildAt(14)->Position().y, 210.0f));
	FGUI_CHECK(Near(list.ChildAt(15)->Position().x, 525.0f));
	FGUI_CHECK(Near(list.ChildAt(15)->Position().y, 0.0f));
}

FGUI_TEST(ContainerMaskEmitsPushTestAndPopCommands)
{
	auto root = std::make_shared<CContainer>();
	root->SetSize({ 100.0f, 100.0f });
	auto mask = std::make_shared<CShapeNode>();
	mask->SetSize({ 40.0f, 40.0f });
	mask->SetShape(1, 0.0f, {}, { 1.0f, 1.0f, 1.0f, 1.0f });
	auto content = std::make_shared<CShapeNode>();
	content->SetSize({ 80.0f, 80.0f });
	content->SetShape(1, 0.0f, {}, { 1.0f, 0.0f, 0.0f, 1.0f });
	FGUI_REQUIRE(root->AddChild(mask));
	FGUI_REQUIRE(root->AddChild(content));
	FGUI_REQUIRE(root->SetMask(mask.get()));
	CDrawList drawList;
	root->Render(drawList);
	FGUI_REQUIRE(drawList.Commands().size() == 3);
	FGUI_CHECK(drawList.Commands()[0].state.maskOperation == FDrawState::EMaskOperation::Push);
	FGUI_CHECK(drawList.Commands()[1].state.maskOperation == FDrawState::EMaskOperation::Test);
	FGUI_CHECK(drawList.Commands()[2].state.maskOperation == FDrawState::EMaskOperation::Pop);
	FGUI_CHECK(drawList.Commands()[0].state.stencilReference == 1);
	FGUI_CHECK(root->HitTest({ 20.0f, 20.0f }) == content.get());
	FGUI_CHECK(root->HitTest({ 60.0f, 60.0f }) == nullptr);
}

FGUI_TEST(ContainerInvertedMaskTestsTheParentStencilAndInvertsHitTesting)
{
	auto root = std::make_shared<CContainer>();
	root->SetSize({ 100.0f, 100.0f });
	auto mask = std::make_shared<CShapeNode>();
	mask->SetSize({ 40.0f, 40.0f });
	mask->SetShape(1, 0.0f, {}, { 1.0f, 1.0f, 1.0f, 1.0f });
	auto content = std::make_shared<CShapeNode>();
	content->SetSize({ 80.0f, 80.0f });
	content->SetShape(1, 0.0f, {}, { 1.0f, 0.0f, 0.0f, 1.0f });
	FGUI_REQUIRE(root->AddChild(mask));
	FGUI_REQUIRE(root->AddChild(content));
	FGUI_REQUIRE(root->SetMask(mask.get(), true));
	FGUI_CHECK(root->IsMaskInverted());

	CDrawList drawList;
	root->Render(drawList);
	FGUI_REQUIRE(drawList.Commands().size() == 3);
	FGUI_CHECK(drawList.Commands()[0].state.maskOperation == FDrawState::EMaskOperation::Push);
	FGUI_CHECK(drawList.Commands()[0].state.stencilReference == 1);
	FGUI_CHECK(drawList.Commands()[1].state.maskOperation == FDrawState::EMaskOperation::Test);
	FGUI_CHECK(drawList.Commands()[1].state.stencilReference == 0);
	FGUI_CHECK(drawList.Commands()[2].state.maskOperation == FDrawState::EMaskOperation::Pop);
	FGUI_CHECK(drawList.Commands()[2].state.stencilReference == 1);
	FGUI_CHECK(root->HitTest({ 20.0f, 20.0f }) == nullptr);
	FGUI_CHECK(root->HitTest({ 60.0f, 60.0f }) == content.get());
}

FGUI_TEST(NestedInvertedMaskTestsTheContainingMaskStencil)
{
	auto root = std::make_shared<CContainer>();
	root->SetSize({ 100.0f, 100.0f });
	auto outerMask = std::make_shared<CShapeNode>();
	outerMask->SetSize({ 100.0f, 100.0f });
	outerMask->SetShape(1, 0.0f, {}, { 1.0f, 1.0f, 1.0f, 1.0f });
	auto nested = std::make_shared<CContainer>();
	nested->SetSize({ 100.0f, 100.0f });
	auto innerMask = std::make_shared<CShapeNode>();
	innerMask->SetSize({ 40.0f, 40.0f });
	innerMask->SetShape(1, 0.0f, {}, { 1.0f, 1.0f, 1.0f, 1.0f });
	auto content = std::make_shared<CShapeNode>();
	content->SetSize({ 80.0f, 80.0f });
	content->SetShape(1, 0.0f, {}, { 1.0f, 0.0f, 0.0f, 1.0f });
	FGUI_REQUIRE(nested->AddChild(innerMask));
	FGUI_REQUIRE(nested->AddChild(content));
	FGUI_REQUIRE(nested->SetMask(innerMask.get(), true));
	FGUI_REQUIRE(root->AddChild(outerMask));
	FGUI_REQUIRE(root->AddChild(nested));
	FGUI_REQUIRE(root->SetMask(outerMask.get()));

	CDrawList drawList;
	root->Render(drawList);
	FGUI_REQUIRE(drawList.Commands().size() == 5);
	FGUI_CHECK(drawList.Commands()[0].state.maskOperation == FDrawState::EMaskOperation::Push);
	FGUI_CHECK(drawList.Commands()[0].state.stencilReference == 1);
	FGUI_CHECK(drawList.Commands()[1].state.maskOperation == FDrawState::EMaskOperation::Push);
	FGUI_CHECK(drawList.Commands()[1].state.stencilReference == 2);
	FGUI_CHECK(drawList.Commands()[2].state.maskOperation == FDrawState::EMaskOperation::Test);
	FGUI_CHECK(drawList.Commands()[2].state.stencilReference == 1);
	FGUI_CHECK(drawList.Commands()[3].state.maskOperation == FDrawState::EMaskOperation::Pop);
	FGUI_CHECK(drawList.Commands()[3].state.stencilReference == 2);
	FGUI_CHECK(drawList.Commands()[4].state.maskOperation == FDrawState::EMaskOperation::Pop);
	FGUI_CHECK(drawList.Commands()[4].state.stencilReference == 1);
}

FGUI_TEST(PixelHitTestParsesPackedBitsAndTracksComponentScale)
{
	std::vector<uint8_t> bytes;
	AppendU32(bytes, 0u);
	AppendU32(bytes, 4u);
	bytes.push_back(1u);
	AppendU32(bytes, 2u);
	// 4x4 bitmap, low bit first: pixels (1, 0), (2, 1), (3, 3).
	bytes.push_back(0x42u);
	bytes.push_back(0x80u);
	Format::FOwnedBuffer owned(std::move(bytes));
	auto parsed = FPixelHitTestData::Parse(owned.View());
	FGUI_REQUIRE(parsed);
	FGUI_CHECK(parsed.Value().PixelWidth() == 4);
	FGUI_CHECK(Near(parsed.Value().Scale(), 1.0f));
	FGUI_CHECK(parsed.Value().Contains({ 1.1f, 0.1f }, { 4.0f, 4.0f },
		{ 4.0f, 4.0f }, {}));
	FGUI_CHECK(parsed.Value().Contains({ 5.1f, 3.1f }, { 8.0f, 8.0f },
		{ 4.0f, 4.0f }, {}));
	FGUI_CHECK(!parsed.Value().Contains({ 2.1f, 0.1f }, { 4.0f, 4.0f },
		{ 4.0f, 4.0f }, {}));

	auto container = std::make_shared<CContainer>();
	container->SetSize({ 8.0f, 8.0f });
	container->SetOpaque(true);
	container->SetPixelHitTest(parsed.TakeValue(), {}, { 4.0f, 4.0f });
	FGUI_CHECK(container->HitTest({ 2.1f, 0.1f }) == container.get());
	FGUI_CHECK(container->HitTest({ 4.1f, 0.1f }) == nullptr);
}

FGUI_TEST(PixelHitTestRejectsMalformedStorage)
{
	std::vector<uint8_t> zeroScale;
	AppendU32(zeroScale, 0u);
	AppendU32(zeroScale, 4u);
	zeroScale.push_back(0u);
	AppendU32(zeroScale, 1u);
	zeroScale.push_back(1u);
	Format::FOwnedBuffer zeroScaleOwned(std::move(zeroScale));
	auto result = FPixelHitTestData::Parse(zeroScaleOwned.View());
	FGUI_CHECK(!result);
	FGUI_CHECK(result.Error().code == Format::EFuiErrorCode::MalformedRecord);

	std::vector<uint8_t> truncated;
	AppendU32(truncated, 0u);
	AppendU32(truncated, 4u);
	truncated.push_back(1u);
	AppendU32(truncated, 2u);
	truncated.push_back(1u);
	Format::FOwnedBuffer truncatedOwned(std::move(truncated));
	result = FPixelHitTestData::Parse(truncatedOwned.View());
	FGUI_CHECK(!result);
	FGUI_CHECK(result.Error().code == Format::EFuiErrorCode::UnexpectedEnd);
}

FGUI_TEST(ShapeGeometryHitTestUsesRenderedEllipseAndPolygonInsteadOfBounds)
{
	CShapeNode ellipse;
	ellipse.SetSize({ 80.0f, 40.0f });
	ellipse.SetShape(2, 0.0f, {}, { 1.0f, 1.0f, 1.0f, 1.0f });
	FGUI_CHECK(ellipse.HitTestGeometry({ 40.0f, 20.0f }));
	FGUI_CHECK(!ellipse.HitTestGeometry({ 2.0f, 2.0f }));

	CShapeNode polygon;
	polygon.SetSize({ 40.0f, 40.0f });
	polygon.SetShape(3, 0.0f, {}, { 1.0f, 1.0f, 1.0f, 1.0f });
	FGUI_REQUIRE(polygon.SetPolygon({ { 0.0f, 0.0f }, { 40.0f, 0.0f },
		{ 40.0f, 40.0f }, { 20.0f, 20.0f }, { 0.0f, 40.0f } }));
	FGUI_CHECK(polygon.HitTestGeometry({ 10.0f, 10.0f }));
	FGUI_CHECK(!polygon.HitTestGeometry({ 20.0f, 35.0f }));
}

FGUI_TEST(TransparentGraphGeometryRemainsTouchable)
{
	CShapeNode rectangle;
	rectangle.SetSize({ 120.0f, 80.0f });
	rectangle.SetShape(1, 0.0f, {}, {});
	FGUI_CHECK(rectangle.HitTest({ 60.0f, 40.0f }) == &rectangle);
	FGUI_CHECK(rectangle.HitTest({ 121.0f, 40.0f }) == nullptr);

	CShapeNode ellipse;
	ellipse.SetSize({ 80.0f, 40.0f });
	ellipse.SetShape(2, 0.0f, {}, {});
	FGUI_CHECK(ellipse.HitTest({ 40.0f, 20.0f }) == &ellipse);
	FGUI_CHECK(ellipse.HitTest({ 2.0f, 2.0f }) == nullptr);

	rectangle.SetTouchable(false);
	FGUI_CHECK(rectangle.HitTest({ 60.0f, 40.0f }) == nullptr);
}

FGUI_TEST(ContainerShapeHitTestUsesInvisibleChildGeometryAsHitArea)
{
	auto root = std::make_shared<CContainer>();
	root->SetSize({ 100.0f, 100.0f });
	root->SetOpaque(true);
	auto shape = std::make_shared<CShapeNode>();
	shape->SetPosition({ 10.0f, 10.0f });
	shape->SetSize({ 60.0f, 40.0f });
	shape->SetShape(2, 0.0f, {}, { 1.0f, 1.0f, 1.0f, 1.0f });
	auto content = std::make_shared<CDisplayObject>();
	content->SetSize({ 100.0f, 100.0f });
	FGUI_REQUIRE(root->AddChild(shape));
	FGUI_REQUIRE(root->AddChild(content));
	shape->SetVisible(false);
	FGUI_REQUIRE(root->SetShapeHitTest(shape));
	FGUI_CHECK(root->HasShapeHitTest());
	FGUI_CHECK(root->HitTest({ 40.0f, 30.0f }) == content.get());
	FGUI_CHECK(root->HitTest({ 12.0f, 12.0f }) == nullptr);

	FGUI_REQUIRE(root->RemoveChild(shape.get()) == shape);
	FGUI_CHECK(root->HitTest({ 40.0f, 30.0f }) == nullptr);
	root->ClearHitTest();
	FGUI_CHECK(root->HitTest({ 40.0f, 30.0f }) == content.get());
}

FGUI_TEST(NineSliceBuildsNineQuadsAndPreservesBounds)
{
	CDrawList drawList;
	FDrawState state;
	const FMatrix2D transform;
	FGUI_REQUIRE(CGeometryBuilder::AddNineSlice(drawList, state, transform,
		{ 0.0f, 0.0f, 200.0f, 100.0f }, { 0.0f, 0.0f, 1.0f, 1.0f },
		{ 20.0f, 10.0f, 60.0f, 30.0f }, { 100.0f, 50.0f }, 0xffffffffu));
	FGUI_CHECK(drawList.Vertices().size() == 16);
	FGUI_CHECK(drawList.Indices().size() == 54);
	FGUI_CHECK(drawList.Commands().size() == 1);
	FGUI_CHECK(Near(drawList.Vertices().back().position.x, 200.0f));
	FGUI_CHECK(Near(drawList.Vertices().back().position.y, 100.0f));
}

FGUI_TEST(FilledImageGeometryPreservesDirectionUvAndRadialArea)
{
	FDrawState state;
	const FMatrix2D transform;
	CDrawList horizontal;
	FGUI_REQUIRE(CGeometryBuilder::AddFilledQuad(horizontal, state, transform,
		{ 0.0f, 0.0f, 100.0f, 80.0f }, { 0.0f, 0.0f, 1.0f, 1.0f },
		EFillMethod::Horizontal, 1, true, 0.25f, 0xffffffffu));
	FGUI_REQUIRE(horizontal.Vertices().size() == 4);
	FGUI_CHECK(Near(horizontal.Vertices()[0].position.x, 75.0f));
	FGUI_CHECK(Near(horizontal.Vertices()[0].uv.x, 0.75f));
	FGUI_CHECK(Near(TriangleAreaSum(horizontal), 2000.0f));

	CDrawList radial90;
	FGUI_REQUIRE(CGeometryBuilder::AddFilledQuad(radial90, state, transform,
		{ 0.0f, 0.0f, 100.0f, 100.0f }, { 0.0f, 0.0f, 1.0f, 1.0f },
		EFillMethod::Radial90, 0, true, 0.5f, 0xffffffffu));
	FGUI_CHECK(Near(TriangleAreaSum(radial90), 5000.0f));
	FGUI_CHECK(Near(radial90.Vertices().front().position.x, 0.0f));
	FGUI_CHECK(Near(radial90.Vertices().front().position.y, 0.0f));

	CDrawList radial360;
	FGUI_REQUIRE(CGeometryBuilder::AddFilledQuad(radial360, state, transform,
		{ 0.0f, 0.0f, 100.0f, 100.0f }, { 0.0f, 0.0f, 1.0f, 1.0f },
		EFillMethod::Radial360, 0, true, 0.25f, 0xffffffffu));
	FGUI_CHECK(Near(TriangleAreaSum(radial360), 2500.0f));
}

FGUI_TEST(TiledImageGeometryCropsTheLastTileUv)
{
	FDrawState state;
	const FMatrix2D transform;
	CDrawList drawList;
	FGUI_REQUIRE(CGeometryBuilder::AddTiledQuad(drawList, state, transform,
		{ 0.0f, 0.0f, 25.0f, 15.0f }, { 0.2f, 0.3f, 0.4f, 0.5f },
		{ 10.0f, 10.0f }, 0xffffffffu));
	FGUI_CHECK(drawList.Vertices().size() == 24);
	FGUI_CHECK(drawList.Indices().size() == 36);
	FGUI_CHECK(drawList.Commands().size() == 1);
	const FRenderVertex& last = drawList.Vertices().back();
	FGUI_CHECK(Near(last.position.x, 20.0f));
	FGUI_CHECK(Near(last.position.y, 15.0f));
	FGUI_CHECK(Near(last.uv.x, 0.2f));
	FGUI_CHECK(Near(last.uv.y, 0.55f));
}

FGUI_TEST(ImageSetupAppliesFlipColorAndRadialFill)
{
	std::vector<uint8_t> payload;
	payload.push_back(1);
	AppendU32(payload, 0x20406080u);
	payload.push_back(3);
	payload.push_back(static_cast<uint8_t>(EFillMethod::Radial180));
	payload.push_back(2);
	payload.push_back(0);
	AppendF32(payload, 0.75f);
	Format::FOwnedBuffer setup = MakeBlockFive(std::move(payload));
	Format::FPackageData package;
	CUIContext context({});
	CGImage image(context);
	auto result = image.SetupImage(setup.View(), package);
	FGUI_REQUIRE(result);
	FGUI_CHECK(image.ImageNode()->FillMethod() == EFillMethod::Radial180);
	FGUI_CHECK(image.ImageNode()->FillOrigin() == 2);
	FGUI_CHECK(!image.ImageNode()->FillClockwise());
	FGUI_CHECK(Near(image.ImageNode()->FillAmount(), 0.75f));
	FGUI_CHECK(Near(image.ImageNode()->Color().r, 0x20 / 255.0f));
}

FGUI_TEST(LoaderFillModesAlignAndShrinkContentBounds)
{
	std::vector<uint8_t> payload;
	AppendU16(payload, 0);
	payload.push_back(2);
	payload.push_back(1);
	payload.push_back(static_cast<uint8_t>(ELoaderFillType::Scale));
	payload.push_back(0);
	payload.push_back(0);
	payload.push_back(1);
	payload.push_back(1);
	AppendU32(payload, 0);
	payload.push_back(0);
	payload.push_back(0);
	Format::FOwnedBuffer setup = MakeBlockFive(std::move(payload));
	Format::FPackageData package;
	package.stringTable.push_back("ui://PkgImage");
	CUIContext context({});
	CGLoader loader(context);
	auto result = loader.SetupLoader(setup.View(), package);
	FGUI_REQUIRE(result);
	FTextureRegion region;
	region.originalSize = { 100.0f, 50.0f };
	region.packedSize = region.originalSize;
	loader.ImageNode()->SetTextureRegion(region);
	loader.SetSize(300.0f, 300.0f);
	const FRect scaled = loader.ImageNode()->ContentBounds();
	FGUI_CHECK(Near(scaled.x, 0.0f));
	FGUI_CHECK(Near(scaled.y, 75.0f));
	FGUI_CHECK(Near(scaled.width, 300.0f));
	FGUI_CHECK(Near(scaled.height, 150.0f));

	std::vector<uint8_t> shrinkPayload;
	AppendU16(shrinkPayload, 0);
	shrinkPayload.push_back(1);
	shrinkPayload.push_back(1);
	shrinkPayload.push_back(static_cast<uint8_t>(ELoaderFillType::ScaleNoBorder));
	shrinkPayload.push_back(1);
	shrinkPayload.push_back(0);
	shrinkPayload.push_back(1);
	shrinkPayload.push_back(1);
	AppendU32(shrinkPayload, 0);
	shrinkPayload.push_back(0);
	shrinkPayload.push_back(0);
	Format::FOwnedBuffer shrinkSetup = MakeBlockFive(std::move(shrinkPayload));
	FGUI_REQUIRE(loader.SetupLoader(shrinkSetup.View(), package));
	loader.SetSize(300.0f, 300.0f);
	const FRect shrunk = loader.ImageNode()->ContentBounds();
	FGUI_CHECK(Near(shrunk.x, 100.0f));
	FGUI_CHECK(Near(shrunk.y, 125.0f));
	FGUI_CHECK(Near(shrunk.width, 100.0f));
	FGUI_CHECK(Near(shrunk.height, 50.0f));
}

FGUI_TEST(DrawListClipsTrianglesAndInterpolatesUvs)
{
	CDrawList drawList;
	FDrawState state;
	state.clip.enabled = true;
	state.clip.rectangle = { 2.0f, 2.0f, 6.0f, 6.0f };
	const FMatrix2D transform;
	FGUI_REQUIRE(CGeometryBuilder::AddQuad(drawList, state, transform,
		{ 0.0f, 0.0f, 10.0f, 10.0f }, { 0.0f, 0.0f, 1.0f, 1.0f }, 0xffffffffu));
	FGUI_REQUIRE(!drawList.Vertices().empty());
	for (const FRenderVertex& vertex : drawList.Vertices())
	{
		FGUI_CHECK(vertex.position.x >= 2.0f && vertex.position.x <= 8.0f);
		FGUI_CHECK(vertex.position.y >= 2.0f && vertex.position.y <= 8.0f);
		FGUI_CHECK(vertex.uv.x >= 0.199f && vertex.uv.x <= 0.801f);
		FGUI_CHECK(vertex.uv.y >= 0.199f && vertex.uv.y <= 0.801f);
	}
}

FGUI_TEST(InputRouterDispatchesClickInDesignCoordinates)
{
	CUIContext context({});
	auto stage = std::make_shared<CStage>();
	auto root = std::make_unique<CGComponent>(context, EObjectType::Component, stage);
	root->SetSize(100.0f, 100.0f);
	root->SetScale(2.0f, 2.0f);
	root->SetPosition(10.0f, 20.0f);
	auto child = std::make_unique<CGImage>(context);
	child->SetPosition(5.0f, 6.0f);
	child->SetSize(20.0f, 20.0f);
	CGImage* pChild = child.get();
	FGUI_REQUIRE(root->AddChild(std::move(child)));
	FPointerEventState click;
	pChild->AddEventListener(EFairyGuiEventId::Click, &RecordPointerEvent, &click);
	CInputRouter router(context, *stage, *root);
	FPointerInput down;
	down.type = FPointerInput::EType::Down;
	down.screenPosition = { 30.0f, 42.0f };
	router.Queue(down);
	FPointerInput up = down;
	up.type = FPointerInput::EType::Up;
	router.Queue(up);
	router.Update();
	FGUI_CHECK(click.calls == 1);
	FGUI_CHECK(Near(click.stageX, 10.0f));
	FGUI_CHECK(Near(click.stageY, 11.0f));
}

FGUI_TEST(InputRouterKeepsClickTargetAcrossButtonChildren)
{
	CUIContext context({});
	auto stage = std::make_shared<CStage>();
	auto root = std::make_unique<CGComponent>(context, EObjectType::Component, stage);
	root->SetSize(200.0f, 100.0f);
	auto button = std::make_unique<CGButton>(context);
	button->SetSize(100.0f, 100.0f);
	CGButton* pButton = button.get();
	auto left = std::make_unique<CGImage>(context);
	left->SetSize(50.0f, 100.0f);
	FGUI_REQUIRE(button->AddChild(std::move(left)));
	auto right = std::make_unique<CGImage>(context);
	right->SetPosition(50.0f, 0.0f);
	right->SetSize(50.0f, 100.0f);
	FGUI_REQUIRE(button->AddChild(std::move(right)));
	FGUI_REQUIRE(root->AddChild(std::move(button)));
	FPointerEventState click;
	pButton->AddEventListener(EFairyGuiEventId::Click, &RecordPointerEvent, &click);
	CInputRouter router(context, *stage, *root);
	FPointerInput down;
	down.type = FPointerInput::EType::Down;
	down.screenPosition = { 25.0f, 20.0f };
	router.Queue(down);
	FPointerInput up = down;
	up.type = FPointerInput::EType::Up;
	up.screenPosition = { 65.0f, 20.0f };
	router.Queue(up);
	router.Update();
	FGUI_CHECK(click.calls == 1);

	down.screenPosition = { 5.0f, 20.0f };
	up.screenPosition = { 75.0f, 20.0f };
	router.Queue(down);
	router.Queue(up);
	router.Update();
	FGUI_CHECK(click.calls == 1);
}

FGUI_TEST(PointerEventCanReleaseAutomaticCapture)
{
	CUIContext context({});
	auto stage = std::make_shared<CStage>();
	auto root = std::make_unique<CGComponent>(context, EObjectType::Component, stage);
	root->SetSize(200.0f, 100.0f);
	auto child = std::make_unique<CGImage>(context);
	child->SetSize(40.0f, 40.0f);
	CGImage* pChild = child.get();
	FGUI_REQUIRE(root->AddChild(std::move(child)));

	int downCalls = 0;
	int moveCalls = 0;
	pChild->AddEventListener(EFairyGuiEventId::PointerDown,
		&ReleaseEventPointerCapture, &downCalls);
	pChild->AddEventListener(EFairyGuiEventId::PointerMove,
		&IncrementEventCount, &moveCalls);

	CInputRouter router(context, *stage, *root);
	FPointerInput down;
	down.type = FPointerInput::EType::Down;
	down.pointerId = 9;
	down.screenPosition = { 10.0f, 10.0f };
	router.Queue(down);
	router.Update();
	FGUI_CHECK(downCalls == 1);

	FPointerInput move = down;
	move.type = FPointerInput::EType::Move;
	move.screenPosition = { 150.0f, 70.0f };
	router.Queue(move);
	router.Update();
	FGUI_CHECK(moveCalls == 0);
}

FGUI_TEST(RuntimeDiagnosticsProvesObjectBoundStateDrainsOnDispose)
{
	CUIContext context({});
	auto stage = std::make_shared<CStage>();
	auto root = std::make_unique<CGComponent>(context, EObjectType::Component, stage);
	root->SetSize(200.0f, 100.0f);
	auto child = std::make_unique<CGImage>(context);
	child->SetSize(40.0f, 40.0f);
	child->SetFocusable(true);
	CGImage* pChild = child.get();
	FGUI_REQUIRE(root->AddChild(std::move(child)));

	int eventCalls = 0;
	pChild->AddEventListener(EFairyGuiEventId::Changed, &IncrementEventCount, &eventCalls);
	FGUI_REQUIRE(context.Focus().SetFocus(pChild));
	FTweenSpec tween;
	tween.target = pChild->GetHandle();
	tween.property = ETweenProperty::Alpha;
	tween.from.x = 0.0f;
	tween.to.x = 1.0f;
	tween.duration = 10.0f;
	FGUI_REQUIRE(context.Tweens().Add(std::move(tween)).IsValid());
	FGUI_REQUIRE(context.Timers().Add(10.0f, 0.0f, 1,
		[](SFairyGuiTimerHandle) {}, pChild->GetHandle()).IsValid());

	CInputRouter router(context, *stage, *root);
	FGUI_REQUIRE(router.SetPointerCapture(17, pChild->GetHandle()));
	SFairyGuiRuntimeStats stats = context.GetRuntimeStats();
	router.AccumulateRuntimeStats(stats);
	FGUI_CHECK(stats.liveObjectCount == 2u);
	FGUI_CHECK(stats.listenerCount == 1u);
	FGUI_CHECK(stats.activeTweenCount == 1u);
	FGUI_CHECK(stats.activeTimerCount == 1u);
	FGUI_CHECK(stats.pointerCaptureCount == 1u);
	FGUI_CHECK(stats.hasFocus);

	pChild->Dispose();
	root->CollectDisposedChildren();
	stats = context.GetRuntimeStats();
	router.AccumulateRuntimeStats(stats);
	FGUI_CHECK(stats.liveObjectCount == 1u);
	FGUI_CHECK(stats.listenerCount == 0u);
	FGUI_CHECK(stats.activeTweenCount == 0u);
	FGUI_CHECK(stats.activeTransitionCount == 0u);
	FGUI_CHECK(stats.activeTimerCount == 0u);
	FGUI_CHECK(stats.pendingAsyncLoadCount == 0u);
	FGUI_CHECK(stats.pointerCaptureCount == 0u);
	FGUI_CHECK(!stats.hasFocus);
	FGUI_CHECK(!stats.dragDropActive);
}

FGUI_TEST(ConstructionScopeRollsBackOrCommitsTheWholeObjectTree)
{
	CUIContext context({});
	{
		auto root = std::make_unique<CGComponent>(context, EObjectType::Component);
		FGUI_REQUIRE(root->AddChild(std::make_unique<CGImage>(context)));
		CConstructionScope construction(std::move(root));
		FGUI_CHECK(context.Objects().LiveCount() == 2u);
	}
	FGUI_CHECK(context.Objects().LiveCount() == 0u);

	std::unique_ptr<CGObject> committed;
	{
		auto root = std::make_unique<CGComponent>(context, EObjectType::Component);
		FGUI_REQUIRE(root->AddChild(std::make_unique<CGImage>(context)));
		CConstructionScope construction(std::move(root));
		committed = construction.Commit();
	}
	FGUI_CHECK(context.Objects().LiveCount() == 2u);
	committed.reset();
	FGUI_CHECK(context.Objects().LiveCount() == 0u);
}

FGUI_TEST(WireBlendModesUseThePinnedFairyGuiNumericContract)
{
	const std::string oracle = LoadTestText("Differential/blend_mode_v1.json");
	FGUI_REQUIRE(oracle.find("8cc8f214cca79685532eef13372d0a4f74acdf08") != std::string::npos);
	FGUI_REQUIRE(oracle.find("a367fa4b21a0de3c7704f2d5485676f0aff03ed3291334c164ccd7313d7e7a27")
		!= std::string::npos);
	FGUI_REQUIRE(oracle.find("\"Add\": 2") != std::string::npos);

	EBlendMode mode = EBlendMode::Replace;
	FGUI_REQUIRE(TryConvertWireBlendMode(0, mode));
	FGUI_CHECK(mode == EBlendMode::NormalPremultiplied);
	FGUI_REQUIRE(TryConvertWireBlendMode(1, mode));
	FGUI_CHECK(mode == EBlendMode::Add);
	FGUI_REQUIRE(TryConvertWireBlendMode(2, mode));
	FGUI_CHECK(mode == EBlendMode::Add);
	FGUI_REQUIRE(TryConvertWireBlendMode(3, mode));
	FGUI_CHECK(mode == EBlendMode::Multiply);
	FGUI_REQUIRE(TryConvertWireBlendMode(4, mode));
	FGUI_CHECK(mode == EBlendMode::Screen);
	FGUI_REQUIRE(TryConvertWireBlendMode(8, mode));
	FGUI_CHECK(mode == EBlendMode::Replace);
	FGUI_REQUIRE(TryConvertWireBlendMode(9, mode));
	FGUI_CHECK(mode == EBlendMode::NormalPremultiplied);
	for (uint8_t deferred : { uint8_t{ 5 }, uint8_t{ 6 }, uint8_t{ 7 },
		uint8_t{ 10 }, uint8_t{ 11 }, uint8_t{ 12 }, uint8_t{ 255 } })
	{
		FGUI_CHECK(!TryConvertWireBlendMode(deferred, mode));
	}
}

FGUI_TEST(CapturePhaseListenerCanRedirectPointerCapture)
{
	CUIContext context({});
	auto stage = std::make_shared<CStage>();
	auto root = std::make_unique<CGComponent>(context, EObjectType::Component, stage);
	root->SetSize(100.0f, 100.0f);
	auto child = std::make_unique<CGImage>(context);
	child->SetSize(40.0f, 40.0f);
	FGUI_REQUIRE(root->AddChild(std::move(child)));

	FPointerCaptureState state;
	root->AddEventListenerEx(EFairyGuiEventId::PointerDown,
		&CaptureEventPointer, &state, true, 0, false);
	root->AddEventListener(EFairyGuiEventId::PointerMove,
		&RecordCapturedMoveAndRelease, &state);

	CInputRouter router(context, *stage, *root);
	FPointerInput down;
	down.type = FPointerInput::EType::Down;
	down.pointerId = 10;
	down.screenPosition = { 10.0f, 10.0f };
	router.Queue(down);
	router.Update();
	FGUI_CHECK(state.downCalls == 1);
	FGUI_CHECK(state.captured);

	FPointerInput move = down;
	move.type = FPointerInput::EType::Move;
	move.screenPosition = { 150.0f, 150.0f };
	router.Queue(move);
	router.Update();
	FGUI_CHECK(state.moveCalls == 1);

	move.screenPosition = { 160.0f, 160.0f };
	router.Queue(move);
	router.Update();
	FGUI_CHECK(state.moveCalls == 1);
}

FGUI_TEST(DragDropUsesWeakHandlesAndRestoresVisualAgent)
{
	CUIContext context({});
	auto stage = std::make_shared<CStage>();
	auto root = std::make_unique<CGRoot>(context, stage);
	root->SetSize(300.0f, 100.0f);
	auto source = std::make_unique<CGImage>(context);
	source->SetPosition(10.0f, 10.0f);
	source->SetSize(40.0f, 40.0f);
	CGImage* pSource = source.get();
	FGUI_REQUIRE(root->AddChild(std::move(source)));
	auto target = std::make_unique<CGImage>(context);
	target->SetPosition(120.0f, 10.0f);
	target->SetSize(40.0f, 40.0f);
	CGImage* pTarget = target.get();
	FGUI_REQUIRE(root->AddChild(std::move(target)));
	auto agent = std::make_unique<CGImage>(context);
	agent->SetSize(20.0f, 20.0f);
	agent->SetVisible(false);
	CGImage* pAgent = agent.get();
	FGUI_REQUIRE(root->AddChild(std::move(agent)));

	FDropEventState state;
	pSource->AddEventListener(EFairyGuiEventId::DragEnd, &RecordDragEnd, &state);
	pTarget->AddEventListener(EFairyGuiEventId::Drop, &RecordDropEvent, &state);
	CInputRouter router(context, *stage, *root);
	FPointerInput down;
	down.type = FPointerInput::EType::Down;
	down.pointerId = 3;
	down.screenPosition = { 20.0f, 20.0f };
	router.Queue(down);
	router.Update();
	const SFairyGuiObjectHandle sourceHandle = pSource->GetHandle();
	FGUI_REQUIRE(router.DragDrop().StartDrag(sourceHandle, pAgent->GetHandle(), 3,
		down.screenPosition, { 5.0f, 5.0f }));
	FGUI_CHECK(pAgent->IsVisible());
	FGUI_CHECK(!pAgent->IsTouchable());

	FPointerInput move = down;
	move.type = FPointerInput::EType::Move;
	move.screenPosition = { 130.0f, 20.0f };
	router.Queue(move);
	FPointerInput up = move;
	up.type = FPointerInput::EType::Up;
	router.Queue(up);
	router.Update();
	FGUI_CHECK(state.dragEnds == 1);
	FGUI_CHECK(state.drops == 1);
	FGUI_CHECK(state.source == sourceHandle);
	FGUI_CHECK(!router.DragDrop().IsDragging());
	FGUI_CHECK(!pAgent->IsVisible());
	FGUI_CHECK(pAgent->IsTouchable());
	FGUI_CHECK(Near(pAgent->Position().x, 125.0f));
}

FGUI_TEST(InputRouterFocusesTextInputAndEditsUnicodeByCodepoint)
{
	CUIContext context({});
	auto stage = std::make_shared<CStage>();
	auto root = std::make_unique<CGRoot>(context, stage);
	root->SetSize(200.0f, 100.0f);
	auto input = std::make_unique<CGTextInput>(context);
	input->SetPosition(10.0f, 10.0f);
	input->SetSize(100.0f, 30.0f);
	CGTextInput* pInput = input.get();
	FGUI_REQUIRE(root->AddChild(std::move(input)));
	CInputRouter router(context, *stage, *root);
	FPointerInput down;
	down.type = FPointerInput::EType::Down;
	down.screenPosition = { 20.0f, 20.0f };
	router.Queue(down);
	router.Queue(FTextInput{ 0x4f60u });
	router.Queue(FTextInput{ static_cast<uint32_t>('A') });
	router.Update();
	FGUI_CHECK(context.Focus().FocusedObject() == pInput);
	FGUI_CHECK(pInput->GetText() == "你A");
	FGUI_CHECK(pInput->CaretPosition() == 2);
	FKeyInput backspace;
	backspace.key = EKeyCode::Backspace;
	router.Queue(backspace);
	router.Update();
	FGUI_CHECK(pInput->GetText() == "你");
	const SFairyGuiObjectHandle handle = pInput->GetHandle();
	pInput->Dispose();
	FGUI_CHECK(context.Focus().FocusedObject() == nullptr);
	FGUI_CHECK(context.Objects().Resolve(handle) == nullptr);
}

FGUI_TEST(TextInputImeCommitReplacesSelection)
{
	CUIContext context({});
	CGTextInput input(context);
	input.SetText("ab");
	input.SetSelection(1, 1);
	FGUI_REQUIRE(context.Focus().SetFocus(&input));
	FImeInput update;
	update.type = FImeInput::EType::Update;
	update.text = "中";
	input.HandleIme(update);
	FGUI_CHECK(input.GetText() == "ab");
	FImeInput commit = update;
	commit.type = FImeInput::EType::Commit;
	input.HandleIme(commit);
	FGUI_CHECK(input.GetText() == "a中");
	FGUI_CHECK(input.CaretPosition() == 2);
}

FGUI_TEST(InputMethodBridgeValidatesUtf8AndNormalizesCompositionState)
{
	CInputMethodBridge bridge;
	std::vector<FImeInput> delivered;
	bridge.SetConsumer([&delivered](const FImeInput& input) { delivered.push_back(input); });

	FImeInput update;
	update.type = FImeInput::EType::Update;
	update.text = "你好";
	update.selectionStart = 8;
	update.selectionLength = 4;
	FGUI_REQUIRE(bridge.Submit(update));
	FGUI_CHECK(bridge.IsComposing());
	FGUI_REQUIRE(delivered.size() == 2u);
	FGUI_CHECK(delivered[0].type == FImeInput::EType::Start);
	FGUI_CHECK(delivered[1].type == FImeInput::EType::Update);
	FGUI_CHECK(delivered[1].selectionStart == 2u);
	FGUI_CHECK(delivered[1].selectionLength == 0u);

	FImeInput malformed;
	malformed.type = FImeInput::EType::Update;
	malformed.text.assign("\xc0\xaf", 2);
	FGUI_CHECK(!bridge.Submit(malformed));
	FGUI_CHECK(delivered.size() == 2u);

	FImeInput commit;
	commit.type = FImeInput::EType::Commit;
	commit.text = "你";
	FGUI_REQUIRE(bridge.Submit(commit));
	FGUI_CHECK(!bridge.IsComposing());
	FGUI_CHECK(delivered.back().type == FImeInput::EType::Commit);
	const size_t deliveredAfterCommit = delivered.size();
	bridge.CancelComposition();
	FGUI_CHECK(delivered.size() == deliveredAfterCommit);

	FImeInput start;
	start.type = FImeInput::EType::Start;
	FGUI_REQUIRE(bridge.Submit(start));
	bridge.CancelComposition();
	FGUI_CHECK(!bridge.IsComposing());
	FGUI_CHECK(delivered.back().type == FImeInput::EType::Cancel);
}

FGUI_TEST(TextInputRendersSelectionCaretAndUnderlineAsUiGeometry)
{
	FFakeFontBackend font;
	FPlatformServices services;
	services.pFontBackend = &font;
	CUIContext context(services);
	CGTextInput input(context);
	input.SetSize(100.0f, 30.0f);
	input.SetTextFormat({}, 16.0f, { 1.0f, 1.0f, 1.0f, 1.0f },
		0, 0, 0.0f, 0.0f, false, false, true, true);
	input.SetText("AB");
	input.SetSelection(0, 1);
	FGUI_REQUIRE(context.Focus().SetFocus(&input));
	CDrawList drawList;
	input.DisplayObject()->Render(drawList);
	FGUI_CHECK(drawList.TextCommands().empty());
	FGUI_CHECK(drawList.Vertices().size() >= 24);
	const size_t solidCommands = static_cast<size_t>(std::count_if(drawList.Commands().begin(),
		drawList.Commands().end(), [](const FDrawCommand& command)
		{
			return command.state.shader == FDrawState::EShader::Rgba && command.state.texture == 0;
		}));
	FGUI_CHECK(solidCommands >= 3);
}

FGUI_TEST(TextFieldAppliesTemplateUbbAndAutoSizeFromRuntimeState)
{
	FFakeFontBackend font;
	FPlatformServices services;
	services.pFontBackend = &font;
	CUIContext context(services);
	CGTextField text(context);
	text.SetTextFormat({}, 16.0f, { 0.8f, 0.7f, 0.6f, 1.0f },
		0, 0, 0.0f, 0.0f, false, false, false, false);
	text.SetAutoSize(1);
	text.SetUBBEnabled(true);
	text.SetTemplateVariablesEnabled(true);
	text.SetTemplateVariable("name", "Cry");
	text.SetText("[b]{name=Guest}[/b]");
	FGUI_CHECK(text.Text() == "[b]{name=Guest}[/b]");
	FGUI_CHECK(text.UBBDocument().plainText == "Cry");
	FGUI_REQUIRE(text.UBBDocument().runs.size() == 1);
	FGUI_CHECK(text.UBBDocument().runs[0].style.bold);
	FGUI_CHECK(Near(text.Size().x, 27.0f));
	FGUI_CHECK(Near(text.Size().y, 12.0f));

	text.ClearTemplateVariables();
	FGUI_CHECK(text.UBBDocument().plainText == "Guest");
}

FGUI_TEST(TextFieldShrinkAutoSizeFitsFixedBoundsAndRestoresFullScale)
{
	FScalableFontBackend font;
	FPlatformServices services;
	services.pFontBackend = &font;
	CUIContext context(services);
	CGTextField text(context);
	text.SetSize(40.0f, 10.0f);
	text.SetTextFormat({}, 20.0f, { 1.0f, 1.0f, 1.0f, 1.0f },
		0, 0, 0.0f, 0.0f, false, false, false, true);
	text.SetAutoSize(3);
	text.SetText("AAAA");
	FGUI_CHECK(Near(text.Size().x, 40.0f));
	FGUI_CHECK(Near(text.Size().y, 10.0f));
	FGUI_CHECK(text.TextNode()->FontScale() > 0.49f);
	FGUI_CHECK(text.TextNode()->FontScale() <= 0.501f);
	FVec2 measured;
	FGUI_REQUIRE(text.TextNode()->Measure(text.Size().x, measured));
	FGUI_CHECK(measured.x <= text.Size().x + 0.01f);
	FGUI_CHECK(measured.y <= text.Size().y + 0.01f);

	text.SetSize(80.0f, 20.0f);
	FGUI_CHECK(Near(text.TextNode()->FontScale(), 1.0f));
}

FGUI_TEST(TextFieldOutlineAndShadowEmitDeterministicGlyphPasses)
{
	FFakeFontBackend font;
	FPlatformServices services;
	services.pFontBackend = &font;
	CUIContext context(services);
	CGTextField text(context);
	text.SetSize(50.0f, 20.0f);
	text.SetTextEffects(true, { 0.0f, 0.0f, 0.0f, 1.0f }, 1.0f,
		true, { 0.0f, 0.0f, 0.0f, 0.5f }, { 2.0f, 3.0f });
	text.SetText("A");
	CDrawList drawList;
	text.DisplayObject()->Render(drawList);
	FGUI_CHECK(drawList.TextCommands().empty());
	FGUI_CHECK(drawList.Vertices().size() == 40);
	FGUI_CHECK(drawList.Indices().size() == 60);
}

FGUI_TEST(ObjectEventsFollowCaptureTargetBubblePath)
{
	CUIContext context({});
	auto root = std::make_unique<CGComponent>(context);
	auto child = std::make_unique<CGImage>(context);
	CGImage* pChild = child.get();
	FGUI_REQUIRE(root->AddChild(std::move(child)));
	std::vector<int> order;
	std::pair<std::vector<int>*, int> capture = { &order, 1 };
	std::pair<std::vector<int>*, int> target = { &order, 2 };
	std::pair<std::vector<int>*, int> bubble = { &order, 3 };
	root->AddEventListenerEx(EFairyGuiEventId::Click, &PushEventCode, &capture, true, 0, false);
	pChild->AddEventListener(EFairyGuiEventId::Click, &PushEventCode, &target);
	root->AddEventListener(EFairyGuiEventId::Click, &PushEventCode, &bubble);
	pChild->DispatchEvent(EFairyGuiEventId::Click);
	FGUI_REQUIRE(order.size() == 3);
	FGUI_CHECK(order[0] == 1);
	FGUI_CHECK(order[1] == 2);
	FGUI_CHECK(order[2] == 3);
}

FGUI_TEST(ListenerAddedDuringDispatchRunsOnNextDispatch)
{
	CUIContext context({});
	CGImage object(context);
	FMutationState state;
	state.pObject = &object;
	object.AddEventListener(EFairyGuiEventId::Changed, &AddListenerDuringDispatch, &state);
	object.DispatchEvent(EFairyGuiEventId::Changed);
	FGUI_CHECK(state.primaryCalls == 1);
	FGUI_CHECK(state.addedCalls == 0);
	object.DispatchEvent(EFairyGuiEventId::Changed);
	FGUI_CHECK(state.primaryCalls == 2);
	FGUI_CHECK(state.addedCalls == 1);
}

FGUI_TEST(EventPriorityOnceAndPreventDefaultAreDeterministic)
{
	CUIContext context({});
	CGImage object(context);
	std::vector<int> order;
	FControlledEventRecord low{ &order, 1, false };
	FControlledEventRecord highOnce{ &order, 2, false };
	FControlledEventRecord prevent{ &order, 3, true };
	object.AddEventListenerEx(EFairyGuiEventId::Submit,
		&RecordControlledEvent, &low, false, 1, false);
	object.AddEventListenerEx(EFairyGuiEventId::Submit,
		&RecordControlledEvent, &highOnce, false, 10, true);
	object.AddEventListenerEx(EFairyGuiEventId::Submit,
		&RecordControlledEvent, &prevent, false, -1, false);
	FGUI_CHECK(object.DispatchEvent(EFairyGuiEventId::Submit));
	FGUI_REQUIRE(order.size() == 3);
	FGUI_CHECK(order[0] == 2 && order[1] == 1 && order[2] == 3);

	order.clear();
	FGUI_CHECK(object.DispatchEvent(EFairyGuiEventId::Submit));
	FGUI_REQUIRE(order.size() == 2);
	FGUI_CHECK(order[0] == 1 && order[1] == 3);
}

FGUI_TEST(DisposingTargetDuringCaptureSkipsInvalidTargetSafely)
{
	CUIContext context({});
	auto root = std::make_unique<CGComponent>(context);
	auto child = std::make_unique<CGImage>(context);
	CGImage* pChild = child.get();
	FGUI_REQUIRE(root->AddChild(std::move(child)));
	FDisposeDuringDispatchState state{ pChild, 0 };
	int targetCalls = 0;
	int bubbleCalls = 0;
	root->AddEventListenerEx(EFairyGuiEventId::Changed,
		&DisposeTargetDuringCapture, &state, true, 0, false);
	pChild->AddEventListener(EFairyGuiEventId::Changed,
		&IncrementEventCount, &targetCalls);
	root->AddEventListener(EFairyGuiEventId::Changed,
		&IncrementEventCount, &bubbleCalls);
	pChild->DispatchEvent(EFairyGuiEventId::Changed);
	FGUI_CHECK(state.captureCalls == 1);
	FGUI_CHECK(targetCalls == 0);
	FGUI_CHECK(bubbleCalls == 1);
	FGUI_CHECK(context.Objects().Resolve(pChild->GetHandle()) == nullptr);
}

FGUI_TEST(DisposedObjectInvalidatesGenerationHandle)
{
	CUIContext context({});
	auto object = std::make_unique<CGImage>(context);
	const SFairyGuiObjectHandle handle = object->GetHandle();
	FGUI_REQUIRE(context.Objects().Resolve(handle) == object.get());
	object->Dispose();
	FGUI_CHECK(context.Objects().Resolve(handle) == nullptr);
}

FGUI_TEST(DisplayTransformAppliesSkewWithoutChangingLogicalBounds)
{
	CUIContext context({});
	CGImage image(context);
	image.SetSize(20.0f, 10.0f);
	image.SetSkew(45.0f, 0.0f);
	const FVec2 topRight = image.DisplayObject()->LocalToGlobal({ 20.0f, 0.0f });
	const FVec2 bottomLeft = image.DisplayObject()->LocalToGlobal({ 0.0f, 10.0f });
	FGUI_CHECK(Near(topRight.x, 20.0f));
	FGUI_CHECK(Near(bottomLeft.x, 10.0f));
	FGUI_CHECK(Near(bottomLeft.y, 10.0f));
}

FGUI_TEST(ScrollBarIsAnOverlayAndDoesNotMoveWithContent)
{
	CUIContext context({});
	CGComponent component(context);
	component.SetSize(100.0f, 100.0f);
	CScrollPane pane(component);
	auto bar = std::make_unique<CGScrollBar>(context);
	bar->SetSize(10.0f, 100.0f);
	CGScrollBar* pBar = bar.get();
	FGUI_REQUIRE(pane.AttachScrollBar(std::move(bar), true));
	pane.SetContentSize(100.0f, 300.0f);
	pane.SetPosition(0.0f, 50.0f);
	FGUI_CHECK(Near(component.ContentContainer()->Position().y, -50.0f));
	FGUI_CHECK(Near(pBar->Position().y, 0.0f));
	FGUI_CHECK(pBar->DisplayObject()->Parent() == component.DisplayContainer());
}

FGUI_TEST(ScrollPaneUsesMarginAndNonFloatingBarsForEveryViewCalculation)
{
	CUIContext context({});
	CGComponent component(context);
	component.SetSize(100.0f, 100.0f);
	component.SetMargin({ 5.0f, 10.0f, 5.0f, 20.0f });
	CScrollPane pane(component);
	auto bar = std::make_unique<CGScrollBar>(context);
	bar->SetSize(100.0f, 10.0f);
	FGUI_REQUIRE(pane.AttachScrollBar(std::move(bar), false));
	FGUI_CHECK(Near(pane.ViewSize().x, 90.0f));
	FGUI_CHECK(Near(pane.ViewSize().y, 60.0f));
	pane.SetContentSize(90.0f, 170.0f);
	pane.SetPosition(0.0f, 1000.0f);
	FGUI_CHECK(Near(pane.Position().y, 110.0f));
	FGUI_CHECK(Near(pane.PercentY(), 1.0f));
	FGUI_CHECK(Near(component.ContentContainer()->Position().y, -100.0f));
	pane.ScrollToView({ 0.0f, 20.0f, 10.0f, 10.0f });
	FGUI_CHECK(Near(pane.Position().y, 20.0f));
}

FGUI_TEST(UBBParserPreservesStyleLinksImagesAndUnknownTags)
{
	FUBBStyle base;
	base.size = 12.0f;
	const FUBBDocument document = CUBBParser().Parse(
		"plain [b]bold[/b] [color=#00ff00]green[/color] [url=https://example.test]link[/url] "
		"[img]ui://Pkg/Icon[/img] [unknown]kept[/unknown]", base);
	FGUI_REQUIRE(document.runs.size() >= 7);
	FGUI_CHECK(document.plainText.find("plain bold green link") == 0);
	FGUI_CHECK(document.plainText.find("[unknown]kept[/unknown]") != std::string::npos);
	const auto bold = std::find_if(document.runs.begin(), document.runs.end(),
		[](const FUBBRun& run) { return run.text == "bold"; });
	FGUI_REQUIRE(bold != document.runs.end());
	FGUI_CHECK(bold->style.bold);
	const auto link = std::find_if(document.runs.begin(), document.runs.end(),
		[](const FUBBRun& run) { return run.text == "link"; });
	FGUI_REQUIRE(link != document.runs.end());
	FGUI_CHECK(link->link == "https://example.test");
	const auto image = std::find_if(document.runs.begin(), document.runs.end(),
		[](const FUBBRun& run) { return run.type == EUBBRunType::Image; });
	FGUI_REQUIRE(image != document.runs.end());
	FGUI_CHECK(image->text == "ui://Pkg/Icon");
}

FGUI_TEST(RichTextRendersInlineImageThroughTextureCache)
{
	FFakeFontBackend font;
	FFakeInlineTextureProvider textures;
	FPlatformServices services;
	services.pFontBackend = &font;
	services.pTextureProvider = &textures;
	CUIContext context(services);
	CGRichTextField rich(context);
	rich.SetSize(100.0f, 30.0f);
	rich.SetText("[img]ui/icons/star.png[/img]");
	CDrawList drawList;
	rich.DisplayObject()->Render(drawList);
	FGUI_REQUIRE(drawList.Commands().size() == 1);
	FGUI_CHECK(drawList.Commands()[0].state.texture == 501);
	FGUI_CHECK(drawList.Commands()[0].state.shader == FDrawState::EShader::Rgba);
	FGUI_REQUIRE(drawList.Vertices().size() == 4);
	FGUI_CHECK(drawList.Vertices()[0].color == 0xffffffffu);
	FGUI_CHECK(textures.path == "ui/icons/star.png");
	FGUI_CHECK(textures.requests == 1);
	rich.Dispose();
	FGUI_CHECK(textures.releases == 1);
}

FGUI_TEST(InlineImageCentersAgainstAdjacentTextVisualBounds)
{
	FMetricFontBackend font;
	CTextNode text(&font);
	text.SetSize({ 100.0f, 40.0f });
	text.SetText("\xef\xbf\xbc\x41");
	FTextLayoutRun imageRun;
	imageRun.text = "\xef\xbf\xbc";
	imageRun.style.fontSize = 24.0f;
	imageRun.inlineTexture = 501;
	imageRun.inlineSize = { 24.0f, 24.0f };
	FTextLayoutRun textRun;
	textRun.text = "A";
	textRun.style.fontSize = 24.0f;
	text.SetRichRuns({ imageRun, textRun });

	CDrawList drawList;
	text.Render(drawList);
	FGUI_REQUIRE(drawList.Vertices().size() == 8);
	const float imageCenter = (drawList.Vertices()[0].position.y
		+ drawList.Vertices()[2].position.y) * 0.5f;
	const float textCenter = (drawList.Vertices()[4].position.y
		+ drawList.Vertices()[6].position.y) * 0.5f;
	FGUI_CHECK(Near(imageCenter, textCenter));
	FGUI_CHECK(Near(drawList.Vertices()[0].position.y, 6.0f));
}

FGUI_TEST(RichTextRendersInlineMovieClipAndAdvancesFrames)
{
	FFakeFontBackend font;
	FFakeInlineTextureProvider textures;
	FPlatformServices services;
	services.pFontBackend = &font;
	services.pTextureProvider = &textures;
	CUIContext context(services);
	CPackageRegistry registry;

	std::vector<uint8_t> movieBytes;
	movieBytes.push_back(2); // Timing and frame blocks.
	movieBytes.push_back(1); // 16-bit offsets.
	AppendU16(movieBytes, 6);
	AppendU16(movieBytes, 15);
	AppendU32(movieBytes, 100); // 100 ms interval.
	movieBytes.push_back(0); // No swing.
	AppendU32(movieBytes, 0); // No repeat delay.
	AppendU16(movieBytes, 2); // Two frames.
	AppendU16(movieBytes, 22); // Five int32 fields and one string reference.
	AppendU32(movieBytes, 0); // X offset.
	AppendU32(movieBytes, 0); // Y offset.
	AppendU32(movieBytes, 24); // Packed width.
	AppendU32(movieBytes, 20); // Packed height.
	AppendU32(movieBytes, 0); // Additional delay.
	AppendU16(movieBytes, 0); // Sprite id string-table index.
	AppendU16(movieBytes, 22); // Second frame.
	AppendU32(movieBytes, 0); // X offset.
	AppendU32(movieBytes, 0); // Y offset.
	AppendU32(movieBytes, 24); // Packed width.
	AppendU32(movieBytes, 20); // Packed height.
	AppendU32(movieBytes, 0); // Additional delay.
	AppendU16(movieBytes, 1); // Sprite id string-table index.
	Format::FOwnedBuffer movieData(std::move(movieBytes));

	Format::FPackageData data;
	data.header.id = "EMOJI001";
	data.header.name = "Emoji";
	data.stringTable.push_back("FRAME001");
	data.stringTable.push_back("FRAME002");
	Format::FPackageItem movie;
	movie.type = Format::EWirePackageItemType::MovieClip;
	movie.objectType = Format::EWireObjectType::MovieClip;
	movie.id = "MOVIE001";
	movie.name = "smile";
	movie.width = 24;
	movie.height = 20;
	movie.rawData = movieData.View();
	Format::FPackageItem atlas;
	atlas.type = Format::EWirePackageItemType::Atlas;
	atlas.id = "ATLAS001";
	atlas.name = "Atlas";
	atlas.file = "emoji_atlas.png";
	atlas.width = 64;
	atlas.height = 32;
	data.items = { movie, atlas };
	data.itemById[movie.id] = 0;
	data.itemByName[movie.name] = 0;
	data.itemById[atlas.id] = 1;
	data.itemByName[atlas.name] = 1;
	Format::FAtlasSprite sprite;
	sprite.itemId = "FRAME001";
	sprite.atlasId = atlas.id;
	sprite.rect = { 8, 4, 24, 20 };
	sprite.originalSize = { 24, 20 };
	data.sprites.push_back(sprite);
	Format::FAtlasSprite secondSprite;
	secondSprite.itemId = "FRAME002";
	secondSprite.atlasId = atlas.id;
	secondSprite.rect = { 36, 4, 24, 20 };
	secondSprite.originalSize = { 24, 20 };
	data.sprites.push_back(secondSprite);
	const SFairyGuiPackageHandle packageHandle = registry.Add("ui/emoji.fui", std::move(data));
	std::shared_ptr<CUIPackage> package = registry.Acquire(packageHandle);
	FGUI_REQUIRE(package != nullptr);

	CGRichTextField rich(context);
	rich.SetPackageOwner(package);
	rich.SetSize(100.0f, 30.0f);
	rich.SetText("[img]ui://Emoji/smile[/img]");
	FGUI_CHECK(context.MovieClipCount() == 1);
	CDrawList drawList;
	rich.DisplayObject()->Render(drawList);
	FGUI_REQUIRE(drawList.Commands().size() == 1);
	FGUI_CHECK(drawList.Commands()[0].state.texture == 501);
	FGUI_CHECK(textures.path == "ui/emoji_atlas.png");
	FGUI_CHECK(Near(drawList.Vertices()[0].uv.x, 0.125f));
	FGUI_CHECK(Near(drawList.Vertices()[0].uv.y, 0.125f));
	FGUI_CHECK(drawList.Vertices()[0].color == 0xffffffffu);

	context.Update(0.11f);
	CDrawList advancedDrawList;
	rich.DisplayObject()->Render(advancedDrawList);
	FGUI_REQUIRE(advancedDrawList.Commands().size() == 1);
	FGUI_CHECK(advancedDrawList.Commands()[0].state.texture == 501);
	FGUI_CHECK(Near(advancedDrawList.Vertices()[0].uv.x, 0.5625f));
	FGUI_CHECK(Near(advancedDrawList.Vertices()[0].uv.y, 0.125f));

	rich.SetText("[img]ui://Emoji/missing[/img]");
	FGUI_CHECK(context.MovieClipCount() == 0);
	CDrawList missingDrawList;
	rich.DisplayObject()->Render(missingDrawList);
	FGUI_CHECK(missingDrawList.Commands().empty());
	FGUI_CHECK(textures.releases == 2);
}

FGUI_TEST(SerializedObjectPropertiesCoverColorOutlineFontAndAnimationState)
{
	CUIContext context({});
	CGTextField text(context);
	text.SetTextEffects(true, { 0.0f, 0.0f, 0.0f, 1.0f }, 2.0f,
		false, {}, {});
	FGUI_REQUIRE(ApplyObjectProperty(text, 2, "#80402010"));
	FGUI_CHECK(Near(text.Color().r, 64.0f / 255.0f));
	FGUI_CHECK(Near(text.Color().g, 32.0f / 255.0f));
	FGUI_CHECK(Near(text.Color().b, 16.0f / 255.0f));
	FGUI_CHECK(Near(text.Color().a, 128.0f / 255.0f));
	FGUI_REQUIRE(ApplyObjectProperty(text, 3, "#102030"));
	FGUI_CHECK(text.TextNode()->OutlineEnabled());
	FGUI_CHECK(Near(text.TextNode()->OutlineColor().r, 16.0f / 255.0f));
	FGUI_CHECK(Near(text.TextNode()->OutlineSize(), 2.0f));
	FGUI_REQUIRE(ApplyObjectProperty(text, 8, "27.5"));
	FGUI_CHECK(Near(text.TextNode()->FontSize(), 27.5f));

	CGMovieClip movieClip(context);
	FGUI_REQUIRE(ApplyObjectProperty(movieClip, 4, "false"));
	FGUI_REQUIRE(ApplyObjectProperty(movieClip, 5, "3"));
	FGUI_REQUIRE(ApplyObjectProperty(movieClip, 7, "0.25"));
	FGUI_CHECK(!movieClip.IsPlaying());
	FGUI_CHECK(movieClip.Frame() == 0);
	FGUI_CHECK(Near(movieClip.TimeScale(), 0.25f));

	CGLoader loader(context);
	FGUI_REQUIRE(ApplyObjectProperty(loader, 1, "ui://PackageImage"));
	FGUI_REQUIRE(ApplyObjectProperty(loader, 7, "2"));
	FGUI_CHECK(loader.Url() == "ui://PackageImage");
	FGUI_CHECK(Near(loader.TimeScale(), 2.0f));
}

FGUI_TEST(SerializedObjectPropertiesResolveComponentTitleAndRejectInvalidValues)
{
	CUIContext context({});
	CGComponent component(context);
	auto title = std::make_unique<CGTextField>(context);
	CGTextField* pTitle = title.get();
	title->SetName("title");
	FGUI_REQUIRE(component.AddChild(std::move(title)));
	FGUI_REQUIRE(ApplyObjectProperty(component, 2, "4278190335"));
	FGUI_CHECK(Near(pTitle->Color().r, 1.0f));
	FGUI_CHECK(Near(pTitle->Color().g, 0.0f));
	FGUI_CHECK(Near(pTitle->Color().b, 0.0f));
	FGUI_CHECK(Near(pTitle->Color().a, 1.0f));

	auto malformed = ApplyObjectProperty(*pTitle, 8, "not-a-number", 123);
	FGUI_CHECK(!malformed);
	FGUI_CHECK(malformed.Error().code == Format::EFuiErrorCode::MalformedRecord);
	FGUI_CHECK(malformed.Error().offset == 123);
	auto unsupported = ApplyObjectProperty(*pTitle, 42, "value", 456);
	FGUI_CHECK(!unsupported);
	FGUI_CHECK(unsupported.Error().code == Format::EFuiErrorCode::UnsupportedItemType);
	FGUI_CHECK(unsupported.Error().offset == 456);
}

FGUI_TEST(LoaderResolvesDynamicPackageImageUrlsAndReportsMissingContent)
{
	FFakeInlineTextureProvider textures;
	FPlatformServices services;
	services.pTextureProvider = &textures;
	CUIContext context(services);
	CPackageRegistry registry;
	Format::FPackageData data;
	data.header.id = "PKG00001";
	data.header.name = "LoaderPackage";
	Format::FPackageItem image;
	image.type = Format::EWirePackageItemType::Image;
	image.objectType = Format::EWireObjectType::Image;
	image.id = "IMG00001";
	image.name = "Icon";
	image.width = 16;
	image.height = 8;
	Format::FPackageItem atlas;
	atlas.type = Format::EWirePackageItemType::Atlas;
	atlas.id = "ATL00001";
	atlas.name = "Atlas";
	atlas.file = "atlas.png";
	atlas.width = 64;
	atlas.height = 32;
	data.items = { image, atlas };
	data.itemById[image.id] = 0;
	data.itemByName[image.name] = 0;
	data.itemById[atlas.id] = 1;
	data.itemByName[atlas.name] = 1;
	Format::FAtlasSprite sprite;
	sprite.itemId = image.id;
	sprite.atlasId = atlas.id;
	sprite.rect = { 8, 4, 16, 8 };
	sprite.originalSize = { 16, 8 };
	data.sprites.push_back(sprite);
	const SFairyGuiPackageHandle packageHandle = registry.Add("ui/loader.fui", std::move(data));
	std::shared_ptr<CUIPackage> package = registry.Acquire(packageHandle);
	FGUI_REQUIRE(package != nullptr);

	CGLoader loader(context);
	loader.SetPackageRegistry(&registry);
	loader.SetPackageOwner(package);
	loader.SetSize(32.0f, 16.0f);
	FGUI_REQUIRE(loader.SetUrl("ui://PKG00001IMG00001"));
	FGUI_CHECK(textures.path == "ui/atlas.png");
	FGUI_CHECK(textures.requests == 1);
	FGUI_CHECK(loader.ImageNode()->TextureRegion().texture == 501);
	FGUI_CHECK(Near(loader.ImageNode()->TextureRegion().uv.x, 0.125f));
	FGUI_CHECK(Near(loader.ImageNode()->TextureRegion().uv.y, 0.125f));

	auto missing = loader.SetUrl("ui://PKG00001MISSING1");
	FGUI_CHECK(!missing);
	FGUI_CHECK(missing.Error().code == Format::EFuiErrorCode::MissingReference);
	FGUI_CHECK(textures.releases == 1);
}

FGUI_TEST(RotatedAtlasSpriteUsesItsPhysicalAtlasFootprint)
{
	Format::FAtlasSprite sprite;
	sprite.rect = { 890, 257, 173, 74 };
	sprite.rotated = true;
	Format::FPackageItem atlas;
	atlas.width = 1024;
	atlas.height = 1024;
	const FRect uv = CPackageAssetProvider::CalculateAtlasUv(sprite, atlas);
	FGUI_CHECK(Near(uv.x, 890.0f / 1024.0f));
	FGUI_CHECK(Near(uv.y, 257.0f / 1024.0f));
	FGUI_CHECK(Near(uv.width, 74.0f / 1024.0f));
	FGUI_CHECK(Near(uv.height, 173.0f / 1024.0f));
}

FGUI_TEST(RotatedImageUsesFairyGuiOrientationAndLogicalFlipAxes)
{
	CImageNode image;
	image.SetSize({ 10.0f, 20.0f });
	FTextureRegion region;
	region.uv = { 0.1f, 0.2f, 0.3f, 0.4f };
	region.rotated = true;
	image.SetTextureRegion(region);

	auto render = [&image]()
	{
		CDrawList drawList;
		image.Render(drawList);
		return drawList.Vertices();
	};
	auto vertices = render();
	FGUI_REQUIRE(vertices.size() == 4);
	FGUI_CHECK(Near(vertices[0].uv.x, 0.4f) && Near(vertices[0].uv.y, 0.2f));
	FGUI_CHECK(Near(vertices[1].uv.x, 0.4f) && Near(vertices[1].uv.y, 0.6f));
	FGUI_CHECK(Near(vertices[2].uv.x, 0.1f) && Near(vertices[2].uv.y, 0.6f));
	FGUI_CHECK(Near(vertices[3].uv.x, 0.1f) && Near(vertices[3].uv.y, 0.2f));

	image.SetFlip(true, false);
	vertices = render();
	FGUI_REQUIRE(vertices.size() == 4);
	FGUI_CHECK(Near(vertices[0].uv.x, 0.4f) && Near(vertices[0].uv.y, 0.6f));
	FGUI_CHECK(Near(vertices[1].uv.x, 0.4f) && Near(vertices[1].uv.y, 0.2f));
	FGUI_CHECK(Near(vertices[2].uv.x, 0.1f) && Near(vertices[2].uv.y, 0.2f));
	FGUI_CHECK(Near(vertices[3].uv.x, 0.1f) && Near(vertices[3].uv.y, 0.6f));

	image.SetFlip(false, true);
	vertices = render();
	FGUI_REQUIRE(vertices.size() == 4);
	FGUI_CHECK(Near(vertices[0].uv.x, 0.1f) && Near(vertices[0].uv.y, 0.2f));
	FGUI_CHECK(Near(vertices[1].uv.x, 0.1f) && Near(vertices[1].uv.y, 0.6f));
	FGUI_CHECK(Near(vertices[2].uv.x, 0.4f) && Near(vertices[2].uv.y, 0.6f));
	FGUI_CHECK(Near(vertices[3].uv.x, 0.4f) && Near(vertices[3].uv.y, 0.2f));
}

FGUI_TEST(MultipleAtlasesProduceDistinctOrderedDrawCommandsAndReleaseBothTextures)
{
	FMultiAtlasTextureProvider textures;
	FPlatformServices services;
	services.pTextureProvider = &textures;
	CUIContext context(services);
	CPackageRegistry registry;
	Format::FPackageData data;
	data.header.id = "PKGATLAS";
	data.header.name = "MultiAtlas";
	for (uint32_t index = 0; index < 2; ++index)
	{
		Format::FPackageItem image;
		image.type = Format::EWirePackageItemType::Image;
		image.objectType = Format::EWireObjectType::Image;
		image.id = index == 0 ? "IMAGE001" : "IMAGE002";
		image.name = index == 0 ? "First" : "Second";
		image.width = 16;
		image.height = 16;
		data.itemById[image.id] = data.items.size();
		data.itemByName[image.name] = data.items.size();
		data.items.push_back(image);

		Format::FPackageItem atlas;
		atlas.type = Format::EWirePackageItemType::Atlas;
		atlas.id = index == 0 ? "ATLAS001" : "ATLAS002";
		atlas.name = index == 0 ? "AtlasA" : "AtlasB";
		atlas.file = index == 0 ? "atlas_a.png" : "atlas_b.png";
		atlas.width = 32;
		atlas.height = 32;
		data.itemById[atlas.id] = data.items.size();
		data.itemByName[atlas.name] = data.items.size();
		data.items.push_back(atlas);

		Format::FAtlasSprite sprite;
		sprite.itemId = image.id;
		sprite.atlasId = atlas.id;
		sprite.rect = { 0, 0, 16, 16 };
		sprite.originalSize = { 16, 16 };
		data.sprites.push_back(sprite);
	}
	const SFairyGuiPackageHandle packageHandle = registry.Add("ui/multi_atlas.fui", std::move(data));
	std::shared_ptr<CUIPackage> package = registry.Acquire(packageHandle);
	FGUI_REQUIRE(package != nullptr);
	CObjectFactory factory(context, registry);
	auto firstResult = factory.Create(*package, "First");
	auto secondResult = factory.Create(*package, "Second");
	FGUI_REQUIRE(firstResult && secondResult);
	std::unique_ptr<CGObject> first = firstResult.TakeValue();
	std::unique_ptr<CGObject> second = secondResult.TakeValue();
	second->SetPosition(20.0f, 0.0f);
	auto root = std::make_unique<CGComponent>(context);
	FGUI_REQUIRE(root->AddChild(std::move(first)));
	FGUI_REQUIRE(root->AddChild(std::move(second)));
	CDrawList drawList;
	root->DisplayObject()->Render(drawList);
	FGUI_REQUIRE(textures.paths.size() == 2);
	FGUI_CHECK(textures.paths[0] == "ui/atlas_a.png");
	FGUI_CHECK(textures.paths[1] == "ui/atlas_b.png");
	FGUI_REQUIRE(drawList.Commands().size() == 2);
	FGUI_CHECK(drawList.Commands()[0].state.texture == 601);
	FGUI_CHECK(drawList.Commands()[1].state.texture == 602);
	root->Dispose();
	root.reset();
	package.reset();
	FGUI_REQUIRE(registry.Remove(packageHandle));
	FGUI_CHECK(textures.releasedHandles.size() == 2);
	FGUI_CHECK(context.Objects().LiveCount() == 0);
}

FGUI_TEST(TwentyLevelNestedComponentsConstructAndDisposeAsOneTree)
{
	constexpr size_t kDepth = 20;
	CUIContext context({});
	CPackageRegistry registry;
	Format::FPackageData data;
	data.header.id = "PKGNEST1";
	data.header.name = "NestedComponents";
	std::vector<std::string> ids;
	ids.reserve(kDepth);
	for (size_t index = 0; index < kDepth; ++index)
	{
		char id[9] = {};
		std::snprintf(id, sizeof(id), "C%07u", static_cast<unsigned>(index));
		ids.emplace_back(id);
	}
	for (size_t index = 1; index < kDepth; ++index)
	{
		data.stringTable.push_back(ids[index]);
	}
	std::vector<Format::FOwnedBuffer> buffers;
	buffers.reserve(kDepth);
	for (size_t index = 0; index < kDepth; ++index)
	{
		if (index + 1 < kDepth)
		{
			const std::vector<uint8_t> child = MakeComponentChildRecord(
				static_cast<uint16_t>(index));
			buffers.push_back(MakeMinimalComponent(&child));
		}
		else
		{
			buffers.push_back(MakeMinimalComponent());
		}
		Format::FPackageItem component;
		component.type = Format::EWirePackageItemType::Component;
		component.objectType = Format::EWireObjectType::Component;
		component.id = ids[index];
		component.name = index == 0 ? "Root" : ("Nested" + std::to_string(index));
		component.width = 64;
		component.height = 32;
		component.rawData = buffers.back().View();
		data.itemById[component.id] = data.items.size();
		data.itemByName[component.name] = data.items.size();
		data.items.push_back(component);
	}
	const SFairyGuiPackageHandle packageHandle = registry.Add("ui/nested.fui", std::move(data));
	std::shared_ptr<CUIPackage> package = registry.Acquire(packageHandle);
	FGUI_REQUIRE(package != nullptr);
	CObjectFactory factory(context, registry);
	auto created = factory.Create(*package, "Root");
	FGUI_REQUIRE(created);
	std::unique_ptr<CGObject> root = created.TakeValue();
	CGComponent* current = dynamic_cast<CGComponent*>(root.get());
	for (size_t depth = 0; depth < kDepth; ++depth)
	{
		FGUI_REQUIRE(current != nullptr);
		if (depth + 1 == kDepth)
		{
			FGUI_CHECK(current->ChildCount() == 0);
		}
		else
		{
			FGUI_REQUIRE(current->ChildCount() == 1);
			current = dynamic_cast<CGComponent*>(current->ChildAt(0));
		}
	}
	FGUI_CHECK(context.Objects().LiveCount() == kDepth);
	root->Dispose();
	root.reset();

	CObjectFactory restrictedFactory(context, registry, static_cast<uint32_t>(kDepth - 1));
	auto rejected = restrictedFactory.Create(*package, "Root");
	FGUI_CHECK(!rejected);
	FGUI_CHECK(rejected.Error().code == Format::EFuiErrorCode::InvalidCount);
	FGUI_CHECK(rejected.Error().message.find("configured limit of 19 levels") != std::string::npos);
	FGUI_CHECK(context.Objects().LiveCount() == 0);

	package.reset();
	FGUI_REQUIRE(registry.Remove(packageHandle));
	FGUI_CHECK(context.Objects().LiveCount() == 0);
}

FGUI_TEST(LoaderCreatesPackageMovieClipAndComponentContent)
{
	CUIContext context({});
	CPackageRegistry registry;
	Format::FOwnedBuffer movieData = MakeEmptyMovieClipResource();
	Format::FOwnedBuffer componentData = MakeMinimalComponent();
	Format::FPackageData data;
	data.header.id = "PKG00002";
	data.header.name = "LoaderObjects";
	Format::FPackageItem movie;
	movie.type = Format::EWirePackageItemType::MovieClip;
	movie.objectType = Format::EWireObjectType::MovieClip;
	movie.id = "MOV00001";
	movie.name = "Spinner";
	movie.width = 20;
	movie.height = 10;
	movie.rawData = movieData.View();
	Format::FPackageItem component;
	component.type = Format::EWirePackageItemType::Component;
	component.objectType = Format::EWireObjectType::Component;
	component.id = "COM00001";
	component.name = "Panel";
	component.width = 64;
	component.height = 32;
	component.rawData = componentData.View();
	data.items = { movie, component };
	data.itemById[movie.id] = 0;
	data.itemByName[movie.name] = 0;
	data.itemById[component.id] = 1;
	data.itemByName[component.name] = 1;
	const SFairyGuiPackageHandle packageHandle = registry.Add("ui/loader_objects.fui", std::move(data));
	std::shared_ptr<CUIPackage> package = registry.Acquire(packageHandle);
	FGUI_REQUIRE(package != nullptr);

	CGLoader loader(context);
	loader.SetPackageRegistry(&registry);
	loader.SetPackageOwner(package);
	loader.SetSize(100.0f, 50.0f);
	loader.SetPlaying(false);
	loader.SetFrame(4);
	loader.SetTimeScale(0.5f);
	FGUI_REQUIRE(loader.SetUrl("ui://PKG00002MOV00001"));
	auto* pMovie = dynamic_cast<CGMovieClip*>(loader.Content());
	FGUI_REQUIRE(pMovie != nullptr);
	FGUI_CHECK(!pMovie->IsPlaying());
	FGUI_CHECK(pMovie->Frame() == 0);
	FGUI_CHECK(Near(pMovie->TimeScale(), 0.5f));
	FGUI_CHECK(!loader.ImageNode()->IsVisible());

	FGUI_REQUIRE(loader.SetUrl("ui://PKG00002COM00001"));
	auto* pComponent = dynamic_cast<CGComponent*>(loader.Content());
	FGUI_REQUIRE(pComponent != nullptr);
	FGUI_CHECK(Near(pComponent->Size().x, 64.0f));
	FGUI_CHECK(Near(pComponent->Size().y, 32.0f));
	FGUI_CHECK(!loader.ImageNode()->IsVisible());
	FGUI_CHECK(pComponent->DisplayObject()->Parent() != nullptr);
}

FGUI_TEST(LoaderRejectsRecursiveComponentContent)
{
	CUIContext context({});
	CPackageRegistry registry;
	std::vector<uint8_t> childRecord = MakeLoaderChildRecord(0);
	Format::FOwnedBuffer componentData = MakeMinimalComponent(&childRecord);
	Format::FPackageData data;
	data.header.id = "PKG00003";
	data.header.name = "RecursiveLoader";
	data.stringTable = { "ui://PKG00003COM00001" };
	Format::FPackageItem component;
	component.type = Format::EWirePackageItemType::Component;
	component.objectType = Format::EWireObjectType::Component;
	component.id = "COM00001";
	component.name = "RecursivePanel";
	component.width = 64;
	component.height = 32;
	component.rawData = componentData.View();
	data.items = { component };
	data.itemById[component.id] = 0;
	data.itemByName[component.name] = 0;
	const SFairyGuiPackageHandle packageHandle = registry.Add("ui/recursive_loader.fui", std::move(data));
	std::shared_ptr<CUIPackage> package = registry.Acquire(packageHandle);
	FGUI_REQUIRE(package != nullptr);

	CGLoader loader(context);
	loader.SetPackageRegistry(&registry);
	loader.SetPackageOwner(package);
	auto loaded = loader.SetUrl("ui://PKG00003COM00001");
	FGUI_CHECK(!loaded);
	FGUI_CHECK(loaded.Error().code == Format::EFuiErrorCode::MalformedRecord);
	FGUI_CHECK(loader.Content() == nullptr);
}

FGUI_TEST(TooltipExportFieldCreatesAndRemovesDefaultRootTooltip)
{
	CUIContext context({});
	auto stage = std::make_shared<CStage>();
	CGRoot root(context, stage);
	root.SetSize(320.0f, 200.0f);
	auto target = std::make_unique<CGGraph>(context);
	CGGraph* pTarget = target.get();
	target->SetPosition(20.0f, 30.0f);
	target->SetSize(40.0f, 20.0f);
	target->SetTooltip("Inventory item");
	FGUI_REQUIRE(root.AddChild(std::move(target)));
	pTarget->DispatchEvent(EFairyGuiEventId::PointerEnter);
	CGObject* pTooltip = root.TooltipsPane();
	FGUI_REQUIRE(pTooltip != nullptr);
	auto* pTooltipComponent = dynamic_cast<CGComponent*>(pTooltip);
	FGUI_REQUIRE(pTooltipComponent != nullptr);
	FGUI_REQUIRE(pTooltipComponent->ChildCount() == 2);
	FGUI_CHECK(pTooltipComponent->ChildAt(1)->GetText() == "Inventory item");
	FGUI_CHECK(pTooltip->Position().y >= pTarget->Position().y + pTarget->Size().y);
	pTarget->DispatchEvent(EFairyGuiEventId::PointerLeave);
	FGUI_CHECK(root.TooltipsPane() == nullptr);
}
}
namespace Cry::FairyGUI::Tests
{
FGUI_TEST(DrawListCoordinateTransformKeepsGeometryClipsAndTextAligned)
{
	CDrawList drawList;
	FRenderVertex vertices[3] = {
		{ { 10.0f, 20.0f }, { 0.0f, 0.0f }, 0xffffffffu },
		{ { 30.0f, 20.0f }, { 1.0f, 0.0f }, 0xffffffffu },
		{ { 10.0f, 40.0f }, { 0.0f, 1.0f }, 0xffffffffu }
	};
	const uint16_t indices[3] = { 0, 1, 2 };
	FDrawState state;
	state.clip.enabled = true;
	state.clip.rectangle = { 10.0f, 20.0f, 20.0f, 20.0f };
	state.clip.softness = { 1.0f, 2.0f, 3.0f, 4.0f };
	FGUI_REQUIRE(drawList.Append(state, vertices, 3, indices, 3));
	FTextCommand text;
	text.text = "surface";
	text.bounds = { 12.0f, 24.0f, 10.0f, 8.0f };
	text.fontSize = 10.0f;
	text.letterSpacing = 2.0f;
	text.lineSpacing = 3.0f;
	drawList.AppendText(text);

	drawList.TransformCoordinates(2.0f, { -15.0f, 5.0f });
	FGUI_CHECK(drawList.Vertices()[0].position.x == 5.0f);
	FGUI_CHECK(drawList.Vertices()[0].position.y == 45.0f);
	FGUI_CHECK(drawList.Commands()[0].state.clip.rectangle.x == 5.0f);
	FGUI_CHECK(drawList.Commands()[0].state.clip.rectangle.width == 40.0f);
	FGUI_CHECK(drawList.Commands()[0].state.clip.softness.bottom == 8.0f);
	FGUI_CHECK(drawList.TextCommands()[0].bounds.x == 9.0f);
	FGUI_CHECK(drawList.TextCommands()[0].bounds.y == 53.0f);
	FGUI_CHECK(drawList.TextCommands()[0].fontSize == 20.0f);
	FGUI_CHECK(drawList.TextCommands()[0].letterSpacing == 4.0f);
	FGUI_CHECK(drawList.TextCommands()[0].lineSpacing == 6.0f);
}

FGUI_TEST(KeyboardAndGamepadStyleNavigationMovesFocusAndActivatesControls)
{
	CUIContext context({});
	auto stage = std::make_shared<CStage>();
	auto root = std::make_unique<CGComponent>(context, EObjectType::Component, stage);
	root->SetSize(400.0f, 300.0f);

	auto first = std::make_unique<CGButton>(context);
	first->SetName("first");
	first->SetSize(80.0f, 40.0f);
	CGButton* const pFirst = first.get();
	FGUI_REQUIRE(root->AddChild(std::move(first)));
	auto second = std::make_unique<CGButton>(context);
	second->SetName("second");
	second->SetPosition(120.0f, 0.0f);
	second->SetSize(80.0f, 40.0f);
	CGButton* const pSecond = second.get();
	FGUI_REQUIRE(root->AddChild(std::move(second)));
	auto third = std::make_unique<CGButton>(context);
	third->SetName("third");
	third->SetPosition(0.0f, 100.0f);
	third->SetSize(80.0f, 40.0f);
	CGButton* const pThird = third.get();
	FGUI_REQUIRE(root->AddChild(std::move(third)));

	int clickCalls = 0;
	pThird->AddEventListener(EFairyGuiEventId::Click, &IncrementEventCount, &clickCalls);
	CInputRouter router(context, *stage, *root);
	FKeyInput key;
	key.type = FKeyInput::EType::Down;
	key.key = EKeyCode::Right;
	router.Queue(key);
	router.Update();
	FGUI_CHECK(context.Focus().FocusedObject() == pFirst);
	router.Queue(key);
	router.Update();
	FGUI_CHECK(context.Focus().FocusedObject() == pSecond);
	key.key = EKeyCode::Down;
	router.Queue(key);
	router.Update();
	FGUI_CHECK(context.Focus().FocusedObject() == pThird);
	key.key = EKeyCode::Enter;
	router.Queue(key);
	router.Update();
	FGUI_CHECK(clickCalls == 1);

	pSecond->SetVisible(false);
	FGUI_REQUIRE(context.Focus().SetFocus(pFirst));
	key.key = EKeyCode::Right;
	router.Queue(key);
	router.Update();
	FGUI_CHECK(context.Focus().FocusedObject() == pFirst);
	key.key = EKeyCode::Tab;
	router.Queue(key);
	router.Update();
	FGUI_CHECK(context.Focus().FocusedObject() == pThird);
}

FGUI_TEST(FocusedSliderConsumesDirectionalInputInsteadOfLosingFocus)
{
	CUIContext context({});
	auto stage = std::make_shared<CStage>();
	auto root = std::make_unique<CGComponent>(context, EObjectType::Component, stage);
	root->SetSize(300.0f, 100.0f);
	auto slider = std::make_unique<CGSlider>(context);
	slider->SetSize(100.0f, 20.0f);
	slider->SetMinimum(0.0);
	slider->SetMaximum(200.0);
	slider->SetValue(100.0);
	CGSlider* const pSlider = slider.get();
	FGUI_REQUIRE(root->AddChild(std::move(slider)));
	FGUI_REQUIRE(context.Focus().SetFocus(pSlider));

	CInputRouter router(context, *stage, *root);
	FKeyInput key;
	key.type = FKeyInput::EType::Down;
	key.key = EKeyCode::Right;
	router.Queue(key);
	router.Update();
	FGUI_CHECK(context.Focus().FocusedObject() == pSlider);
	FGUI_CHECK(std::fabs(pSlider->Value() - 102.0) < 0.001);
}

FGUI_TEST(LocalizationKeepsAuthoredSourceAndRefreshesOnLanguageOrDataChange)
{
	FTestLocalizationProvider localization;
	FPlatformServices services;
	services.pLocalization = &localization;
	CUIContext context(services);
	CGTextField text(context);
	text.SetText("@greeting");
	FGUI_CHECK(text.GetText() == "Hello");

	localization.language = "schinese";
	context.Update(0.0f);
	FGUI_CHECK(text.GetText() == "你好");

	localization.chineseText = "您好";
	context.Update(0.0f);
	FGUI_CHECK(text.GetText() == "你好");
	context.RefreshLocalization();
	FGUI_CHECK(text.GetText() == "您好");
}
}
