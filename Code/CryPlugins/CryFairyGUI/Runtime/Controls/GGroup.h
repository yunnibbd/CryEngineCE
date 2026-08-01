#pragma once

#include "GObject.h"
#include "../../Format/PackageData.h"
#include "../../Format/Result.h"

namespace Cry::FairyGUI
{
class CGGroup final : public CGObject
{
public:
	explicit CGGroup(CUIContext& context);
	Format::TResult<void> SetupGroup(const Format::FBufferView& data,
		const Format::FPackageData& packageData);
	void SetVisible(bool visible) override;
	void SetAlpha(float alpha) override;
	void SetTouchable(bool touchable) override;
	void SetPosition(float x, float y) override;
	void SetSize(float width, float height) override;
	void LayoutMembers();
	void UpdateBounds();

private:
	void MoveMembers(float deltaX, float deltaY);
	uint8_t m_layout = 0;
	int32_t m_lineGap = 0;
	int32_t m_columnGap = 0;
	bool m_excludeInvisibles = false;
	bool m_autoSizeDisabled = false;
	int16_t m_mainGridIndex = -1;
	float m_mainGridMinSize = 10.0f;
	bool m_updating = false;
};
}
