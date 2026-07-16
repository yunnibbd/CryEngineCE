// Copyright 2001-2026 Crytek GmbH / Crytek Group. All rights reserved.

#include "EditorRuntimeType.h"

#include <cstddef>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>

namespace EditorCommon
{
namespace
{

struct SEditorRuntimeTypeIdHasher
{
	std::size_t operator()(SEditorRuntimeTypeId id) const noexcept
	{
		const std::size_t high = static_cast<std::size_t>(id.high ^ (id.high >> 32));
		const std::size_t low = static_cast<std::size_t>(id.low ^ (id.low >> 32));
		return high ^ (low + static_cast<std::size_t>(0x9e3779b9U) + (high << 6) + (high >> 2));
	}
};

struct SRegisteredEditorRuntimeType
{
	SEditorRuntimeTypeId parentId;
	std::string          stableName;
	const void*          ownerIdentity;
};

class CEditorRuntimeTypeRegistry final : public IEditorRuntimeTypeRegistry
{
public:
	EEditorRuntimeTypeRegistrationResult RegisterType(const SEditorRuntimeTypeDesc& type) override
	{
		const SEditorRuntimeTypeId id = type.GetId();
		const SEditorRuntimeTypeId parentId = type.GetParentId();
		const char* const stableName = type.GetStableName();

		if (id.IsNull())
			return EEditorRuntimeTypeRegistrationResult::InvalidId;
		if (stableName == nullptr || stableName[0] == '\0')
			return EEditorRuntimeTypeRegistrationResult::InvalidName;
		if (id == parentId)
			return EEditorRuntimeTypeRegistrationResult::ParentCycle;

		try
		{
			// Copy all plugin-owned values before publishing either index entry.
			std::string stableNameCopy(stableName);
			std::lock_guard<std::mutex> lock(m_mutex);

			if (m_typesById.find(id) != m_typesById.end())
				return EEditorRuntimeTypeRegistrationResult::DuplicateId;
			if (m_typeIdsByName.find(stableNameCopy) != m_typeIdsByName.end())
				return EEditorRuntimeTypeRegistrationResult::DuplicateName;
			if (!parentId.IsNull() && m_typesById.find(parentId) == m_typesById.end())
				return EEditorRuntimeTypeRegistrationResult::MissingParent;

			SRegisteredEditorRuntimeType snapshot = {
				parentId,
				std::move(stableNameCopy),
				static_cast<const void*>(&type)
			};
			const auto idInsert = m_typesById.emplace(id, std::move(snapshot));
			if (!idInsert.second)
				return EEditorRuntimeTypeRegistrationResult::DuplicateId;

			try
			{
				const auto nameInsert = m_typeIdsByName.emplace(idInsert.first->second.stableName, id);
				if (!nameInsert.second)
				{
					m_typesById.erase(idInsert.first);
					return EEditorRuntimeTypeRegistrationResult::DuplicateName;
				}
			}
			catch (...)
			{
				// The ID index was already published; roll it back before reporting failure.
				m_typesById.erase(idInsert.first);
				return EEditorRuntimeTypeRegistrationResult::StorageFailure;
			}

			return EEditorRuntimeTypeRegistrationResult::Success;
		}
		catch (...)
		{
			// String copy, locking, or the first index insertion failed before publication.
			return EEditorRuntimeTypeRegistrationResult::StorageFailure;
		}
	}

	bool UnregisterType(const SEditorRuntimeTypeDesc& type) override
	{
		const SEditorRuntimeTypeId id = type.GetId();
		const void* const ownerIdentity = static_cast<const void*>(&type);

		try
		{
			std::lock_guard<std::mutex> lock(m_mutex);

			const auto typeIt = m_typesById.find(id);
			if (typeIt == m_typesById.end() || typeIt->second.ownerIdentity != ownerIdentity)
				return false;

			for (const auto& registeredType : m_typesById)
			{
				if (registeredType.second.parentId == id)
					return false;
			}

			const auto nameIt = m_typeIdsByName.find(typeIt->second.stableName);
			if (nameIt == m_typeIdsByName.end() || nameIt->second != id)
				return false;

			m_typeIdsByName.erase(nameIt);
			m_typesById.erase(typeIt);
			return true;
		}
		catch (...)
		{
			return false;
		}
	}

	bool IsRegistered(SEditorRuntimeTypeId typeId) const override
	{
		if (typeId.IsNull())
			return false;

		try
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			return m_typesById.find(typeId) != m_typesById.end();
		}
		catch (...)
		{
			return false;
		}
	}

	bool FindTypeByName(const char* stableName, SEditorRuntimeTypeId& typeId) const override
	{
		typeId = SEditorRuntimeTypeId();
		if (stableName == nullptr || stableName[0] == '\0')
			return false;

		try
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			const auto typeIt = m_typeIdsByName.find(stableName);
			if (typeIt == m_typeIdsByName.end())
				return false;

			typeId = typeIt->second;
			return true;
		}
		catch (...)
		{
			return false;
		}
	}

	bool GetParent(SEditorRuntimeTypeId typeId, SEditorRuntimeTypeId& parentTypeId) const override
	{
		parentTypeId = SEditorRuntimeTypeId();
		if (typeId.IsNull())
			return false;

		try
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			const auto typeIt = m_typesById.find(typeId);
			if (typeIt == m_typesById.end() || typeIt->second.parentId.IsNull())
				return false;
			if (m_typesById.find(typeIt->second.parentId) == m_typesById.end())
				return false;

			parentTypeId = typeIt->second.parentId;
			return true;
		}
		catch (...)
		{
			return false;
		}
	}

	bool IsDerivedFrom(SEditorRuntimeTypeId typeId, SEditorRuntimeTypeId baseTypeId) const override
	{
		if (typeId.IsNull() || baseTypeId.IsNull())
			return false;

		try
		{
			std::lock_guard<std::mutex> lock(m_mutex);

			auto currentType = m_typesById.find(typeId);
			std::size_t remainingHops = m_typesById.size();
			while (currentType != m_typesById.end() && remainingHops-- > 0)
			{
				if (currentType->first == baseTypeId)
					return true;

				const SEditorRuntimeTypeId parentId = currentType->second.parentId;
				currentType = parentId.IsNull() ? m_typesById.end() : m_typesById.find(parentId);
			}

			return false;
		}
		catch (...)
		{
			return false;
		}
	}

private:
	using TypeById = std::unordered_map<SEditorRuntimeTypeId, SRegisteredEditorRuntimeType, SEditorRuntimeTypeIdHasher>;
	using TypeIdByName = std::unordered_map<std::string, SEditorRuntimeTypeId>;

	mutable std::mutex m_mutex;
	TypeById           m_typesById;
	TypeIdByName       m_typeIdsByName;
};

} // namespace

IEditorRuntimeTypeRegistry& GetEditorRuntimeTypeRegistry()
{
	static CEditorRuntimeTypeRegistry registry;
	return registry;
}

} // namespace EditorCommon
