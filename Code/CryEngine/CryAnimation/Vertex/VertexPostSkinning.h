#pragma once

#include <CryAnimation/IVertexPostSkinning.h>

class CVertexCommandBuffer;

namespace VertexPostSkinning
{
VertexPostSkinningBindingPtr Bind(IVertexPostSkinningModifier& modifier, uint32 phase = 0);
uint32 GetPhase(const IVertexPostSkinningBinding& binding);
void Append(IVertexPostSkinningBinding& binding, CVertexCommandBuffer& buffer, uint32 skinningFrameId = 0);
}
