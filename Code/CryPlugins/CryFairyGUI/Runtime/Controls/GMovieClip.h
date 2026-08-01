#pragma once

#include "GObject.h"
#include "../Display/ImageNode.h"
#include "../../Format/PackageData.h"
#include "../../Format/Result.h"

#include <vector>

namespace Cry::FairyGUI
{
class CUIPackage;

class CGMovieClip final : public CGObject
{
public:
	explicit CGMovieClip(CUIContext& context);
	~CGMovieClip() override { Dispose(); }

	Format::TResult<void> SetupResource(const CUIPackage& package,
		const Format::FPackageItem& item);
	Format::TResult<void> SetupMovieClip(const Format::FBufferView& data,
		const Format::FPackageData& packageData);
	void Advance(float deltaTime);
	void SetPlaying(bool playing) { m_playing = playing; }
	bool IsPlaying() const { return m_playing; }
	void SetTimeScale(float timeScale) { m_timeScale = timeScale; }
	float TimeScale() const { return m_timeScale; }
	void SetFrame(int32_t frame);
	int32_t Frame() const { return m_frame; }
	void SetColor(const FColor& color) { ImageNode()->SetColor(color); }
	CImageNode* ImageNode() const { return static_cast<CImageNode*>(m_displayObject.get()); }

protected:
	void OnDispose() override;

private:
	struct FFrame
	{
		FTextureRegion region;
		float additionalDelay = 0.0f;
	};
	void ApplyFrame();
	std::vector<FFrame> m_frames;
	std::vector<FTextureHandle> m_ownedTextures;
	float m_interval = 0.1f;
	float m_repeatDelay = 0.0f;
	float m_elapsed = 0.0f;
	float m_timeScale = 1.0f;
	int32_t m_frame = 0;
	int32_t m_direction = 1;
	uint32_t m_repeatedCount = 0;
	bool m_swing = false;
	bool m_playing = true;
};
}
