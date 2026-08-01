#include "GObjectPool.h"

#include "GObject.h"

namespace Cry::FairyGUI
{
std::unique_ptr<CGObject> CGObjectPool::Acquire(const std::string& resourceUrl,
	const FCreateObject& createObject)
{
	auto iterator = m_objects.find(resourceUrl);
	if (iterator != m_objects.end() && !iterator->second.empty())
	{
		std::unique_ptr<CGObject> result = std::move(iterator->second.back());
		iterator->second.pop_back();
		--m_count;
		if (iterator->second.empty()) m_objects.erase(iterator);
		result->SetVisible(true);
		return result;
	}
	return createObject ? createObject() : std::unique_ptr<CGObject>{};
}

void CGObjectPool::Return(std::unique_ptr<CGObject> object, const std::string& fallbackResourceUrl)
{
	if (!object || object->IsDisposed()) return;
	const std::string key = object->ResourceUrl().empty() ? fallbackResourceUrl : object->ResourceUrl();
	if (key.empty()) return;
	object->SetVisible(false);
	m_objects[key].push_back(std::move(object));
	++m_count;
}

void CGObjectPool::Clear()
{
	m_objects.clear();
	m_count = 0;
}
}
