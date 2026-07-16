// Copyright 2001-2026 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <cstdint>

#if defined(EDITOR_COMMON_EXPORTS) && defined(EDITOR_COMMON_IMPORTS)
	#error EDITOR_COMMON_EXPORTS and EDITOR_COMMON_IMPORTS cannot be defined at the same time
#endif

// Keep this foundation self-contained: EditorCommonAPI.h expects platform.h (normally
// supplied by the module PCH), while this header must also compile without that PCH.
#if defined(EDITOR_COMMON_EXPORTS)
	#if defined(_MSC_VER)
		#define EDITOR_RUNTIME_TYPE_API __declspec(dllexport)
	#elif defined(__GNUC__) || defined(__clang__)
		#define EDITOR_RUNTIME_TYPE_API __attribute__((visibility("default")))
	#else
		#define EDITOR_RUNTIME_TYPE_API
	#endif
#elif defined(EDITOR_COMMON_IMPORTS)
	#if defined(_MSC_VER)
		#define EDITOR_RUNTIME_TYPE_API __declspec(dllimport)
	#elif defined(__GNUC__) || defined(__clang__)
		#define EDITOR_RUNTIME_TYPE_API __attribute__((visibility("default")))
	#else
		#define EDITOR_RUNTIME_TYPE_API
	#endif
#else
	#define EDITOR_RUNTIME_TYPE_API
#endif

namespace EditorCommon
{

//! A compiler-independent, explicitly assigned identifier for an editor runtime type.
//!
//! IDs are deliberately not derived from typeid, a C++ symbol name, or a DLL address.
//! Once persisted or published by a plugin, both 64-bit words must remain unchanged.
struct SEditorRuntimeTypeId
{
	constexpr SEditorRuntimeTypeId() noexcept
		: high(0)
		, low(0)
	{}

	constexpr SEditorRuntimeTypeId(std::uint64_t highWord, std::uint64_t lowWord) noexcept
		: high(highWord)
		, low(lowWord)
	{}

	constexpr bool IsNull() const noexcept { return high == 0 && low == 0; }

	std::uint64_t high;
	std::uint64_t low;
};

static_assert(sizeof(SEditorRuntimeTypeId) == 16, "Editor runtime type IDs must keep their cross-DLL layout");

constexpr bool operator==(SEditorRuntimeTypeId lhs, SEditorRuntimeTypeId rhs) noexcept
{
	return lhs.high == rhs.high && lhs.low == rhs.low;
}

constexpr bool operator!=(SEditorRuntimeTypeId lhs, SEditorRuntimeTypeId rhs) noexcept
{
	return !(lhs == rhs);
}

//! Registration metadata owned by the module that implements the described type.
//!
//! Registration synchronously copies the ID, parent ID, and stable name into
//! EditorCommon. The descriptor object itself must remain alive until it is
//! unregistered because its address is used as the registration-owner identity.
class SEditorRuntimeTypeDesc
{
public:
	constexpr SEditorRuntimeTypeDesc(
		SEditorRuntimeTypeId id,
		const char* stableName,
		SEditorRuntimeTypeId parentId = SEditorRuntimeTypeId()) noexcept
		: m_id(id)
		, m_parentId(parentId)
		, m_stableName(stableName)
	{}

	constexpr SEditorRuntimeTypeId GetId() const noexcept       { return m_id; }
	constexpr SEditorRuntimeTypeId GetParentId() const noexcept { return m_parentId; }
	constexpr const char* GetStableName() const noexcept        { return m_stableName; }

private:
	const SEditorRuntimeTypeId m_id;
	const SEditorRuntimeTypeId m_parentId;
	const char* const          m_stableName;
};

enum class EEditorRuntimeTypeRegistrationResult : std::uint8_t
{
	Success,
	InvalidId,
	InvalidName,
	DuplicateId,
	DuplicateName,
	MissingParent,
	ParentCycle,
	StorageFailure
};

//! Process-wide metadata registry implemented by EditorCommon and shared with plugins.
//!
//! Query methods expose only copied fixed-width values. They never return a pointer
//! to plugin-owned registration metadata, so callers cannot retain one across unload.
//! STL containers and copied strings remain private to the implementation.
class IEditorRuntimeTypeRegistry
{
public:
	virtual EEditorRuntimeTypeRegistrationResult RegisterType(const SEditorRuntimeTypeDesc& type) = 0;

	//! Unregisters exactly the descriptor instance passed to RegisterType.
	//! Returns false if it is unknown, has a different owner identity, or still has
	//! registered children. Stored owner identities are compared but never dereferenced.
	virtual bool UnregisterType(const SEditorRuntimeTypeDesc& type) = 0;

	virtual bool IsRegistered(SEditorRuntimeTypeId typeId) const = 0;

	//! Resolves a stable name to an ID. On failure, typeId is reset to the null ID.
	virtual bool FindTypeByName(const char* stableName, SEditorRuntimeTypeId& typeId) const = 0;

	//! Resolves the registered parent ID. Root or unknown types return false and reset parentTypeId.
	virtual bool GetParent(SEditorRuntimeTypeId typeId, SEditorRuntimeTypeId& parentTypeId) const = 0;

	//! Returns true for the same registered type as well as for a descendant.
	virtual bool IsDerivedFrom(SEditorRuntimeTypeId typeId, SEditorRuntimeTypeId baseTypeId) const = 0;

protected:
	virtual ~IEditorRuntimeTypeRegistry() = default;
};

//! Returns the registry whose lifetime is owned by the EditorCommon module.
EDITOR_RUNTIME_TYPE_API IEditorRuntimeTypeRegistry& GetEditorRuntimeTypeRegistry();

} // namespace EditorCommon

#undef EDITOR_RUNTIME_TYPE_API
