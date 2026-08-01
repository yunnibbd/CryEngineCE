#pragma once

#include "GObject.h"
#include "../Display/ShapeNode.h"
#include "../../Format/PackageData.h"
#include "../../Format/Result.h"

namespace Cry::FairyGUI
{
class CGGraph final : public CGObject
{
public:
	explicit CGGraph(CUIContext& context);
	Format::TResult<void> SetupGraph(const Format::FBufferView& data,
		const Format::FPackageData& packageData);
	CShapeNode* ShapeNode() const { return static_cast<CShapeNode*>(m_displayObject.get()); }
};
}
