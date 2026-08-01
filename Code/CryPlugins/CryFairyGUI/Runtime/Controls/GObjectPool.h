#pragma once

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace Cry::FairyGUI
{
class CGObject;

class CGObjectPool
{
public:
	using FCreateObject = std::function<std::unique_ptr<CGObject>()>;

	std::unique_ptr<CGObject> Acquire(const std::string& resourceUrl, const FCreateObject& createObject);
	void Return(std::unique_ptr<CGObject> object, const std::string& fallbackResourceUrl = {});
	void Clear();
	size_t Count() const { return m_count; }

private:
	std::unordered_map<std::string, std::vector<std::unique_ptr<CGObject>>> m_objects;
	size_t m_count = 0;
};
}
