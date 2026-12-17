#pragma once

namespace compute_skinning
{
// Capacity of sh_maskBitIndices and sh_weights in ComputeSkinning.cfx.
// The number of joints and the number of authored targets are independent.
constexpr unsigned int MaxActiveMorphs = 768;
}
