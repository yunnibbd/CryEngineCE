#pragma once

namespace CryAnimation
{
// Semantic facial channels used by runtime importers. Bind a source morph to
// a channel when available, or supply a bind-space corrective for that channel.
// The weights are independent per character and can be combined with visemes.
enum class ERuntimeFacialAction : unsigned
{
	InnerBrowRaise, OuterBrowRaise, BrowLower, CheekRaise,
	LeftLidClose, RightLidClose, LeftSmile, RightSmile,
	LipCornerLower, LipPucker, JawDrop, Count
};

constexpr unsigned RuntimeFacialActionCount = unsigned(ERuntimeFacialAction::Count);

inline float ClampRuntimeFacialWeight(float weight)
{
	return weight > 0.f ? (weight < 1.f ? weight : 1.f) : 0.f;
}
}
