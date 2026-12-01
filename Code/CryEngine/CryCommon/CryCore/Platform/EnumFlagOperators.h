// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <type_traits>

// General overloads of bitwise operators for enum types.
// This makes the type of expressions like "eFoo_Flag1 | eFoo_Flag2" to be of type EFoo, instead of int.

namespace Detail
{
	template<typename T>
	struct SIsFlagEnum : std::false_type {};
}

#define DEFINE_ENUM_FLAG_OPERATORS(TEnum) \
  namespace Detail { template<> struct SIsFlagEnum<TEnum> : std::true_type {}; }

template<typename TEnum>
inline constexpr typename std::enable_if<Detail::SIsFlagEnum<TEnum>::value, TEnum>::type operator~(TEnum rhs)
{
	return static_cast<TEnum>(~static_cast<typename std::underlying_type<TEnum>::type>(rhs));
}

template<typename TEnum>
inline constexpr typename std::enable_if<Detail::SIsFlagEnum<TEnum>::value, TEnum>::type operator|(TEnum lhs, TEnum rhs)
{
	return static_cast<TEnum>(static_cast<typename std::underlying_type<TEnum>::type>(lhs) | static_cast<typename std::underlying_type<TEnum>::type>(rhs));
}

template<typename TEnum>
inline constexpr typename std::enable_if<Detail::SIsFlagEnum<TEnum>::value, TEnum>::type operator&(TEnum lhs, TEnum rhs)
{
	return static_cast<TEnum>(static_cast<typename std::underlying_type<TEnum>::type>(lhs) & static_cast<typename std::underlying_type<TEnum>::type>(rhs));
}

template<typename TEnum>
inline constexpr typename std::enable_if<Detail::SIsFlagEnum<TEnum>::value, TEnum>::type operator^(TEnum lhs, TEnum rhs)
{
	return static_cast<TEnum>(static_cast<typename std::underlying_type<TEnum>::type>(lhs) ^ static_cast<typename std::underlying_type<TEnum>::type>(rhs));
}

template<typename TEnum>
inline constexpr typename std::enable_if<Detail::SIsFlagEnum<TEnum>::value, TEnum&>::type operator|=(TEnum& lhs, TEnum rhs)
{
	return (lhs = static_cast<TEnum>(static_cast<typename std::underlying_type<TEnum>::type>(lhs) | static_cast<typename std::underlying_type<TEnum>::type>(rhs)));
}

template<typename TEnum>
inline constexpr typename std::enable_if<Detail::SIsFlagEnum<TEnum>::value, TEnum&>::type operator&=(TEnum& lhs, TEnum rhs)
{
	return (lhs = static_cast<TEnum>(static_cast<typename std::underlying_type<TEnum>::type>(lhs) & static_cast<typename std::underlying_type<TEnum>::type>(rhs)));
}

template<typename TEnum>
inline constexpr typename std::enable_if<Detail::SIsFlagEnum<TEnum>::value, TEnum&>::type operator^=(TEnum& lhs, TEnum rhs)
{
	return (lhs = static_cast<TEnum>(static_cast<typename std::underlying_type<TEnum>::type>(lhs) ^ static_cast<typename std::underlying_type<TEnum>::type>(rhs)));
}
