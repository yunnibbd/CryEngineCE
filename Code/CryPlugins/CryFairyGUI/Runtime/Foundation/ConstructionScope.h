#pragma once

#include "../Controls/GObject.h"

#include <memory>

namespace Cry::FairyGUI
{
// Owns a not-yet-published object tree. Component construction is transactional:
// returning through any error path disposes every registered object in the tree,
// while Commit transfers the completely initialized root to the caller.
class CConstructionScope final
{
public:
	explicit CConstructionScope(std::unique_ptr<CGObject> root)
		: m_root(std::move(root))
	{
	}

	~CConstructionScope()
	{
		Rollback();
	}

	CConstructionScope(const CConstructionScope&) = delete;
	CConstructionScope& operator=(const CConstructionScope&) = delete;
	CConstructionScope(CConstructionScope&&) = delete;
	CConstructionScope& operator=(CConstructionScope&&) = delete;

	std::unique_ptr<CGObject>& Object() { return m_root; }
	const std::unique_ptr<CGObject>& Object() const { return m_root; }

	std::unique_ptr<CGObject> Commit()
	{
		return std::move(m_root);
	}

	void Rollback()
	{
		if (m_root != nullptr)
		{
			m_root->Dispose();
			m_root.reset();
		}
	}

private:
	std::unique_ptr<CGObject> m_root;
};
}
