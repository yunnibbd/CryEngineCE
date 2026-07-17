// Copyright 2004-2026 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "EditorCommonAPI.h"
#include "IEditorClassFactory.h"
#include "LevelEditor/Tools/EditTool.h"

#include <type_traits>

//! Typed class descriptor for edit tools.
//!
//! CreateEditTool returns a tool with a zero reference count. The caller must
//! immediately transfer it to CLevelEditorSharedState::SetEditTool (or otherwise
//! adopt it with the existing AddRef/Release contract). Release ultimately calls
//! the tool's virtual DeleteThis, so destruction stays in the implementing module.
//! The implementing module must remain loaded while any created tool is alive.
struct EDITOR_COMMON_API IEditToolClassDesc : IClassDesc
{
	ESystemClassID SystemClassID() override       { return ESYSTEM_CLASS_EDITTOOL; }
	void*          CreateObject() final override  { return CreateEditTool(); }

	virtual CEditTool* CreateEditTool() = 0;
	virtual bool       IsToolInstance(const CEditTool* pTool) const = 0;
};

//! Type-erased value used by UI/actions for edit tools that do not have a class
//! descriptor. Both callbacks execute in the module that instantiated the factory.
class SEditToolFactory
{
public:
	using CreateFunction = CEditTool* (*)();
	using IsInstanceFunction = bool (*)(const CEditTool*);

	constexpr SEditToolFactory() noexcept
		: m_create(nullptr)
		, m_isInstance(nullptr)
	{}

	constexpr SEditToolFactory(CreateFunction create, IsInstanceFunction isInstance) noexcept
		: m_create(create)
		, m_isInstance(isInstance)
	{}

	constexpr bool IsValid() const noexcept
	{
		return m_create != nullptr && m_isInstance != nullptr;
	}

	CEditTool* CreateEditTool() const
	{
		return IsValid() ? m_create() : nullptr;
	}

	bool IsToolInstance(const CEditTool* pTool) const
	{
		return IsValid() && m_isInstance(pTool);
	}

private:
	CreateFunction     m_create;
	IsInstanceFunction m_isInstance;
};

template<typename T>
struct TEditToolFactoryFunctions
{
	static_assert(std::is_base_of<CEditTool, T>::value, "T must derive from CEditTool");

	static CEditTool* Create()
	{
		return new T();
	}

	static bool IsInstance(const CEditTool* pTool)
	{
		return dynamic_cast<const T*>(pTool) != nullptr;
	}
};

template<typename T>
SEditToolFactory MakeEditToolFactory()
{
	return SEditToolFactory(&TEditToolFactoryFunctions<T>::Create, &TEditToolFactoryFunctions<T>::IsInstance);
}

//! Default typed factory implementation for a concrete edit-tool class.
template<typename T>
class TEditToolClassDesc : public IEditToolClassDesc
{
public:
	static_assert(std::is_base_of<CEditTool, T>::value, "T must derive from CEditTool");

	CEditTool* CreateEditTool() final override
	{
		return TEditToolFactoryFunctions<T>::Create();
	}

	bool IsToolInstance(const CEditTool* pTool) const final override
	{
		return TEditToolFactoryFunctions<T>::IsInstance(pTool);
	}
};

//! Returns the typed edit-tool descriptor for a registered edit tool.
inline IEditToolClassDesc* GetEditToolClassDesc(IClassDesc* pClassDesc)
{
	if (pClassDesc == nullptr || pClassDesc->SystemClassID() != ESYSTEM_CLASS_EDITTOOL)
		return nullptr;

	return dynamic_cast<IEditToolClassDesc*>(pClassDesc);
}
