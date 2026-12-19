#pragma once

#include <CryAnimation/IVertexPostSkinning.h>

class CVertexCommandBuffer;

namespace VertexPostSkinning
{
VertexPostSkinningBindingPtr Bind(IVertexPostSkinningModifier& modifier);
void Append(IVertexPostSkinningBinding& binding, CVertexCommandBuffer& buffer);
}
