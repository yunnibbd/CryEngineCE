#include "GComponent.h"

#include "../Controller/Controller.h"
#include "../Layout/Relations.h"
#include "../Animation/Transition.h"
#include "../../Format/ByteBuffer.h"
#include "ScrollPane.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <unordered_map>

namespace Cry::FairyGUI
{
CGComponent::CGComponent(CUIContext& context, EObjectType type)
	: CGComponent(context, type, std::make_shared<CContainer>())
{
}

CGComponent::CGComponent(CUIContext& context, EObjectType type, std::shared_ptr<CContainer> displayContainer)
	: CGObject(context, type, std::move(displayContainer))
{
	m_contentContainer = std::make_shared<CContainer>();
	m_contentContainer->SetOpaque(false);
	DisplayContainer()->AddChild(m_contentContainer);
}

CGComponent::~CGComponent()
{
	Dispose();
}

bool CGComponent::AddChild(std::unique_ptr<CGObject> child)
{
	return AddChildAt(std::move(child), m_children.size());
}

bool CGComponent::AddChildAt(std::unique_ptr<CGObject> child, size_t index)
{
	if (!child || child.get() == this || child->m_pParent != nullptr || child->IsDisposed()
		|| index > m_children.size() || !ContentContainer()->AddChildAt(child->DisplayObjectShared(), index))
	{
		return false;
	}
	child->m_pParent = this;
	m_children.insert(m_children.begin() + index, std::move(child));
	CGObject* pInserted = m_children[index].get();
	RebuildChildIdEntry(pInserted->Id());
	RebuildDisplayOrder();
	return true;
}

bool CGComponent::AddOverlay(std::unique_ptr<CGObject> child)
{
	if (!child || child.get() == this || child->m_pParent != nullptr || child->IsDisposed()
		|| !DisplayContainer()->AddChild(child->DisplayObjectShared())) return false;
	child->m_pParent = this;
	m_overlays.push_back(std::move(child));
	return true;
}

int32_t CGComponent::ChildIndex(const CGObject* pChild) const
{
	const auto iterator = std::find_if(m_children.begin(), m_children.end(),
		[pChild](const std::unique_ptr<CGObject>& child) { return child.get() == pChild; });
	return iterator != m_children.end() ? static_cast<int32_t>(iterator - m_children.begin()) : -1;
}

bool CGComponent::SetChildIndex(CGObject* pChild, size_t index)
{
	const int32_t oldIndex = ChildIndex(pChild);
	if (oldIndex < 0 || index >= m_children.size()) return false;
	if (static_cast<size_t>(oldIndex) == index) return true;
	std::unique_ptr<CGObject> child = std::move(m_children[static_cast<size_t>(oldIndex)]);
	m_children.erase(m_children.begin() + oldIndex);
	if (index > m_children.size()) index = m_children.size();
	m_children.insert(m_children.begin() + index, std::move(child));
	if (!m_children[index]->Id().empty())
		RebuildChildIdEntry(m_children[index]->Id());
	RebuildDisplayOrder();
	return true;
}

void CGComponent::SetChildrenRenderOrder(EChildrenRenderOrder order)
{
	if (m_childrenRenderOrder == order) return;
	m_childrenRenderOrder = order;
	RebuildDisplayOrder();
}

void CGComponent::SetApexIndex(int32_t index)
{
	const int32_t clamped = std::max(0, std::min(index, static_cast<int32_t>(m_children.size())));
	if (m_apexIndex == clamped) return;
	m_apexIndex = clamped;
	if (m_childrenRenderOrder == EChildrenRenderOrder::Arch) RebuildDisplayOrder();
}

void CGComponent::RebuildDisplayOrder()
{
	size_t displayIndex = 0;
	auto moveChild = [this, &displayIndex](CGObject* pChild)
	{
		if (pChild != nullptr && pChild->DisplayObject()->Parent() == ContentContainer())
			ContentContainer()->SetChildIndex(pChild->DisplayObject(), displayIndex++);
	};
	if (m_childrenRenderOrder == EChildrenRenderOrder::Ascent)
	{
		for (const std::unique_ptr<CGObject>& child : m_children) moveChild(child.get());
	}
	else if (m_childrenRenderOrder == EChildrenRenderOrder::Descent)
	{
		for (auto iterator = m_children.rbegin(); iterator != m_children.rend(); ++iterator)
			moveChild(iterator->get());
	}
	else
	{
		const size_t apex = std::min(static_cast<size_t>(std::max(0, m_apexIndex)), m_children.size());
		for (size_t index = 0; index < apex; ++index) moveChild(m_children[index].get());
		for (size_t index = m_children.size(); index > apex; --index) moveChild(m_children[index - 1].get());
	}
}

std::unique_ptr<CGObject> CGComponent::RemoveChild(CGObject* pChild)
{
	const auto iterator = std::find_if(m_children.begin(), m_children.end(),
		[pChild](const std::unique_ptr<CGObject>& child) { return child.get() == pChild; });
	if (iterator == m_children.end())
	{
		return {};
	}
	std::unique_ptr<CGObject> result = std::move(*iterator);
	const std::string removedId = result->Id();
	const SFairyGuiObjectHandle removedHandle = result->GetHandle();
	m_children.erase(iterator);
	RemoveChildIdHandle(removedHandle);
	RebuildChildIdEntry(removedId);
	ContentContainer()->RemoveChild(result->DisplayObject());
	result->m_pParent = nullptr;
	RebuildDisplayOrder();
	return result;
}

void CGComponent::DetachChild(CGObject* pChild)
{
	const auto iterator = std::find_if(m_children.begin(), m_children.end(),
		[pChild](const std::unique_ptr<CGObject>& child) { return child.get() == pChild; });
	if (iterator != m_children.end())
	{
		ContentContainer()->RemoveChild(pChild->DisplayObject());
		pChild->m_pParent = nullptr;
	}
}

CGObject* CGComponent::ChildAt(size_t index) const
{
	return index < m_children.size() ? m_children[index].get() : nullptr;
}

CGObject* CGComponent::FindChildByName(const char* name) const
{
	if (name == nullptr)
	{
		return nullptr;
	}
	for (const std::unique_ptr<CGObject>& child : m_children)
	{
		if (child->Name() == name)
		{
			return child.get();
		}
	}
	return nullptr;
}

SFairyGuiObjectHandle CGComponent::GetChild(const char* name) const
{
	CGObject* const pChild = FindChildByName(name);
	return pChild != nullptr ? pChild->GetHandle() : SFairyGuiObjectHandle{};
}

CGObject* CGComponent::FindChildById(const char* id) const
{
	if (id == nullptr)
	{
		return nullptr;
	}
	const uint64_t hash = HashChildId(id);
	const auto indexed = std::lower_bound(m_childById.begin(), m_childById.end(), hash,
		[](const FChildIdEntry& entry, uint64_t value) { return entry.hash < value; });
	for (auto iterator = indexed; iterator != m_childById.end() && iterator->hash == hash; ++iterator)
	{
		CGObject* pObject = m_context.Objects().ResolveAs<CGObject>(iterator->handle);
		if (pObject != nullptr && pObject->Parent() == this && pObject->Id() == id)
			return pObject;
	}
	for (const std::unique_ptr<CGObject>& child : m_children)
	{
		if (child->Id() == id)
		{
			return child.get();
		}
	}
	return nullptr;
}

void CGComponent::OnChildIdChanged(CGObject& child, const std::string& previousId)
{
	RemoveChildIdHandle(child.GetHandle());
	RebuildChildIdEntry(previousId);
	RebuildChildIdEntry(child.Id());
}

void CGComponent::RebuildChildIdEntry(const std::string& id)
{
	if (id.empty())
		return;
	const uint64_t hash = HashChildId(id.c_str());
	for (auto iterator = m_childById.begin(); iterator != m_childById.end();)
	{
		CGObject* pIndexed = m_context.Objects().ResolveAs<CGObject>(iterator->handle);
		if (iterator->hash == hash && (pIndexed == nullptr || pIndexed->Id() == id))
			iterator = m_childById.erase(iterator);
		else
			++iterator;
	}
	for (const std::unique_ptr<CGObject>& child : m_children)
	{
		if (child->Id() == id)
		{
			const auto insertion = std::upper_bound(m_childById.begin(), m_childById.end(), hash,
				[](uint64_t value, const FChildIdEntry& entry) { return value < entry.hash; });
			m_childById.insert(insertion, { hash, child->GetHandle() });
			return;
		}
	}
}

void CGComponent::RemoveChildIdHandle(SFairyGuiObjectHandle handle)
{
	m_childById.erase(std::remove_if(m_childById.begin(), m_childById.end(),
		[handle](const FChildIdEntry& entry) { return entry.handle == handle; }), m_childById.end());
}

uint64_t CGComponent::HashChildId(const char* id)
{
	uint64_t hash = UINT64_C(14695981039346656037);
	if (id == nullptr)
		return hash;
	for (const unsigned char* pCharacter = reinterpret_cast<const unsigned char*>(id);
		*pCharacter != 0; ++pCharacter)
	{
		hash ^= *pCharacter;
		hash *= UINT64_C(1099511628211);
	}
	return hash;
}

size_t CGComponent::CollectDisposedChildren()
{
	size_t removed = 0;
	for (auto iterator = m_children.begin(); iterator != m_children.end();)
	{
		if (CGComponent* pComponent = dynamic_cast<CGComponent*>(iterator->get()))
		{
			removed += pComponent->CollectDisposedChildren();
		}
		if ((*iterator)->IsDisposed())
		{
			const std::string removedId = (*iterator)->Id();
			const SFairyGuiObjectHandle removedHandle = (*iterator)->GetHandle();
			iterator = m_children.erase(iterator);
			RemoveChildIdHandle(removedHandle);
			RebuildChildIdEntry(removedId);
			++removed;
		}
		else
		{
			++iterator;
		}
	}
	return removed;
}

CController* CGComponent::ControllerAt(size_t index) const
{
	return index < m_controllers.size() ? m_controllers[index].get() : nullptr;
}

CController* CGComponent::FindController(const char* name) const
{
	if (name == nullptr)
	{
		return nullptr;
	}
	for (const std::unique_ptr<CController>& controller : m_controllers)
	{
		if (controller->Name() == name)
		{
			return controller.get();
		}
	}
	return nullptr;
}

bool CGComponent::AddController(std::unique_ptr<CController> controller)
{
	if (!controller || FindController(controller->Name().c_str()) != nullptr)
	{
		return false;
	}
	m_controllers.push_back(std::move(controller));
	return true;
}

void CGComponent::ApplyController(CController& controller)
{
	for (const std::unique_ptr<CGObject>& child : m_children)
	{
		child->HandleControllerChanged(controller);
	}
}

void CGComponent::ApplyAllControllers()
{
	for (const std::unique_ptr<CController>& controller : m_controllers)
	{
		ApplyController(*controller);
	}
}

void CGComponent::HandleControllerChanged(CController& controller)
{
	CGObject::HandleControllerChanged(controller);
	if (m_scrollPane != nullptr)
		m_scrollPane->HandleControllerChanged(controller);
}

bool CGComponent::SetControllerPage(const char* controller, const char* page)
{
	CController* pController = FindController(controller);
	return pController != nullptr && pController->SetSelectedPage(page);
}

bool CGComponent::SetControllerIndex(const char* controller, int32_t index)
{
	CController* const pController = FindController(controller);
	return pController != nullptr && pController->SetSelectedIndex(index);
}

int32_t CGComponent::GetControllerIndex(const char* controller) const
{
	CController* const pController = FindController(controller);
	return pController != nullptr ? pController->SelectedIndex() : -1;
}

bool CGComponent::SetScrollPosition(float x, float y)
{
	if (m_scrollPane == nullptr) return false;
	m_scrollPane->SetPosition(x, y);
	return true;
}

bool CGComponent::GetScrollPosition(float& outX, float& outY) const
{
	if (m_scrollPane == nullptr)
	{
		outX = 0.0f;
		outY = 0.0f;
		return false;
	}
	outX = m_scrollPane->Position().x;
	outY = m_scrollPane->Position().y;
	return true;
}

bool CGComponent::SetScrollBouncebackEnabled(bool enabled)
{
	if (m_scrollPane == nullptr) return false;
	m_scrollPane->SetBouncebackEffect(enabled);
	return true;
}

bool CGComponent::ScrollToTop()
{
	if (m_scrollPane == nullptr) return false;
	m_scrollPane->SetPercentY(0.0f);
	return true;
}

bool CGComponent::ScrollToBottom()
{
	if (m_scrollPane == nullptr) return false;
	m_scrollPane->SetPercentY(1.0f);
	return true;
}

SFairyGuiObjectHandle CGComponent::GetRefreshHeader() const
{
	CGComponent* const pHeader = m_scrollPane != nullptr ? m_scrollPane->Header() : nullptr;
	return pHeader != nullptr ? pHeader->GetHandle() : SFairyGuiObjectHandle{};
}

SFairyGuiObjectHandle CGComponent::GetRefreshFooter() const
{
	CGComponent* const pFooter = m_scrollPane != nullptr ? m_scrollPane->Footer() : nullptr;
	return pFooter != nullptr ? pFooter->GetHandle() : SFairyGuiObjectHandle{};
}

bool CGComponent::LockRefreshHeader(float size)
{
	if (m_scrollPane == nullptr) return false;
	m_scrollPane->LockHeader(size);
	return true;
}

bool CGComponent::LockRefreshFooter(float size)
{
	if (m_scrollPane == nullptr) return false;
	m_scrollPane->LockFooter(size);
	return true;
}

bool CGComponent::SetupScrollPane(const Format::FBufferView& data,
	const Format::FPackageData& packageData, Format::FFuiError& outError)
{
	auto pane = std::make_unique<CScrollPane>(*this);
	auto setup = pane->Setup(data, packageData);
	if (!setup)
	{
		outError = setup.Error();
		return false;
	}
	m_scrollPane = std::move(pane);
	// Upstream ScrollPane::hitTest returns its owner for every point inside the
	// viewport, even when the authored component is not opaque.  Make the
	// display container provide the same fallback so empty list/pane regions
	// can begin a drag instead of passing input to a sibling behind them.
	DisplayContainer()->SetOpaque(true);
	m_clipToBounds = m_scrollPane->IsClippingEnabled();
	UpdateClipRectangle();
	RefreshContentBounds();
	return true;
}

void CGComponent::SetSize(float width, float height)
{
	CGObject::SetSize(width, height);
	UpdateClipRectangle();
	if (m_scrollPane != nullptr)
		m_scrollPane->SetContentSize(m_scrollPane->ContentSize().x, m_scrollPane->ContentSize().y);
}

void CGComponent::SetMargin(const FInsets& margin)
{
	m_margin.left = std::max(0.0f, margin.left);
	m_margin.top = std::max(0.0f, margin.top);
	m_margin.right = std::max(0.0f, margin.right);
	m_margin.bottom = std::max(0.0f, margin.bottom);
	if (m_scrollPane != nullptr)
		m_scrollPane->SetPosition(m_scrollPane->Position().x, m_scrollPane->Position().y, false);
	else
		ContentContainer()->SetPosition({ m_margin.left, m_margin.top });
	UpdateClipRectangle();
}

FVec2 CGComponent::ViewSize() const
{
	if (m_scrollPane != nullptr) return m_scrollPane->ViewSize();
	return { std::max(0.0f, Size().x - m_margin.left - m_margin.right),
		std::max(0.0f, Size().y - m_margin.top - m_margin.bottom) };
}

void CGComponent::SetClipToBounds(bool enabled)
{
	m_clipToBounds = enabled;
	UpdateClipRectangle();
}

void CGComponent::SetClipSoftness(const FVec2& softness)
{
	const FVec2 sanitized = {
		std::isfinite(softness.x) ? std::max(0.0f, softness.x) : 0.0f,
		std::isfinite(softness.y) ? std::max(0.0f, softness.y) : 0.0f
	};
	if (m_clipSoftness.x == sanitized.x && m_clipSoftness.y == sanitized.y) return;
	m_clipSoftness = sanitized;
	UpdateClipRectangle();
}

void CGComponent::UpdateClipRectangle()
{
	if (!m_clipToBounds)
	{
		DisplayContainer()->ClearClipRectangle();
		return;
	}
	if (m_scrollPane != nullptr)
	{
		DisplayContainer()->SetClipRectangle(m_scrollPane->ClipRectangle(), m_clipSoftness);
		return;
	}
	DisplayContainer()->SetClipRectangle({ m_margin.left, m_margin.top,
		std::max(0.0f, Size().x - m_margin.left - m_margin.right),
		std::max(0.0f, Size().y - m_margin.top - m_margin.bottom) }, m_clipSoftness);
}

Format::TResult<void> CGComponent::SetupComponentExtension(const Format::FBufferView& data,
	const Format::FPackageData& packageData)
{
	(void)data;
	(void)packageData;
	return Format::TResult<void>::Success();
}

Format::TResult<void> CGComponent::SetupComponentAfterAdd(const Format::FBufferView& data,
	const Format::FPackageData& packageData)
{
	Format::CByteBuffer buffer(data);
	buffer.SetVersion(packageData.header.version);
	buffer.SetStringTable(&packageData.stringTable);
	auto found = buffer.SeekBlock(0, 4);
	if (!found) return Format::TResult<void>::Failure(found.Error());
	if (!found.Value()) return Format::TResult<void>::Success();

	auto pageController = buffer.ReadI16();
	auto controllerCount = buffer.ReadI16();
	if (!pageController || !controllerCount || controllerCount.Value() < 0 || controllerCount.Value() > 1024)
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::MalformedRecord, data.Offset(), "component after-add controller data is invalid"));
	if (pageController.Value() >= 0)
	{
		// Match upstream FairyGUI: the serialized index is meaningful only for
		// a component that actually owns a page-mode scroll pane.  Exporters
		// may retain a non-negative value on ordinary components and lists.
		if (m_scrollPane != nullptr && m_scrollPane->IsPageMode())
		{
			if (Parent() == nullptr)
				return Format::TResult<void>::Failure(Format::MakeFuiError(
					Format::EFuiErrorCode::MissingReference, data.Offset(),
					"page-mode scroll pane controller requires a parent component"));
			CController* pPageController = Parent()->ControllerAt(
				static_cast<size_t>(pageController.Value()));
			if (pPageController == nullptr)
				return Format::TResult<void>::Failure(Format::MakeFuiError(
					Format::EFuiErrorCode::MissingReference, data.Offset(),
					"page controller index is outside the parent controller list"));
			m_scrollPane->SetPageController(pPageController);
		}
	}
	for (int32_t index = 0; index < controllerCount.Value(); ++index)
	{
		auto controllerName = buffer.ReadStringRef();
		auto pageId = buffer.ReadStringRef();
		if (!controllerName || !pageId)
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "component controller state is truncated"));
		if (CController* pController = FindController(controllerName.Value().c_str()))
			pController->SetSelectedPageId(pageId.Value().c_str(), false);
	}
	if (packageData.header.version >= 2)
	{
		auto propertyCount = buffer.ReadI16();
		if (!propertyCount || propertyCount.Value() < 0 || propertyCount.Value() > 4096)
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::MalformedRecord, buffer.AbsoluteOffset(), "component property count is invalid"));
		for (int32_t index = 0; index < propertyCount.Value(); ++index)
		{
			auto target = buffer.ReadStringRef();
			auto property = buffer.ReadI16();
			auto value = buffer.ReadStringRef();
			if (!target || !property || !value)
				return Format::TResult<void>::Failure(Format::MakeFuiError(
					Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "component property is truncated"));
			CGObject* pTarget = target.Value().empty() ? this : FindChildByName(target.Value().c_str());
			if (pTarget == nullptr) continue;
			if (property.Value() == 0) pTarget->SetText(value.Value().c_str());
			else if (property.Value() == 1) pTarget->SetIcon(value.Value().c_str());
			else if (property.Value() == 9)
				pTarget->SetSelected(value.Value() == "true" || value.Value() == "1");
		}
	}
	return Format::TResult<void>::Success();
}

void CGComponent::RefreshContentBounds()
{
	if (m_scrollPane == nullptr) return;
	const FVec2 viewSize = ViewSize();
	float maximumX = viewSize.x;
	float maximumY = viewSize.y;
	for (const std::unique_ptr<CGObject>& child : m_children)
	{
		maximumX = std::max(maximumX, child->Position().x + child->Size().x);
		maximumY = std::max(maximumY, child->Position().y + child->Size().y);
	}
	m_scrollPane->SetContentSize(maximumX, maximumY);
}

CTransition* CGComponent::FindTransition(const char* name) const
{
	if (name == nullptr) return nullptr;
	for (const std::unique_ptr<CTransition>& transition : m_transitions)
	{
		if (transition->Name() == name) return transition.get();
	}
	return nullptr;
}

bool CGComponent::AddTransition(std::unique_ptr<CTransition> transition)
{
	if (!transition || FindTransition(transition->Name().c_str()) != nullptr) return false;
	m_transitions.push_back(std::move(transition));
	return true;
}

void CGComponent::StartAutoTransitions()
{
	for (const std::unique_ptr<CTransition>& transition : m_transitions)
		transition->StartAutoPlay();
}

SFairyGuiTransitionHandle CGComponent::PlayTransition(const char* name, uint32_t repeatCount)
{
	CTransition* pTransition = FindTransition(name);
	return pTransition != nullptr ? pTransition->Play(repeatCount) : SFairyGuiTransitionHandle{};
}

void CGComponent::StopTransition(SFairyGuiTransitionHandle transition)
{
	for (const std::unique_ptr<CTransition>& candidate : m_transitions)
	{
		candidate->Stop(transition);
		if (!Context().Transitions().IsActive(transition)) break;
	}
}

bool CGComponent::ApplyRelationsPass(bool includeSelf)
{
	if (IsDisposed())
	{
		return false;
	}
	bool changed = includeSelf && Relations().Apply();
	for (const std::unique_ptr<CGObject>& child : m_children)
	{
		if (child->IsDisposed())
		{
			continue;
		}
		changed |= child->Relations().Apply();
		if (CGComponent* pComponent = dynamic_cast<CGComponent*>(child.get()))
		{
			changed |= pComponent->ApplyRelationsPass(false);
		}
	}
	return changed;
}

bool CGComponent::HasRelationCycle() const
{
	auto hasAxisCycle = [&](bool horizontal)
	{
		std::unordered_map<uint64_t, uint8_t> marks;
		std::function<bool(const CGObject&)> visit = [&](const CGObject& object)
		{
			if (object.IsDisposed())
			{
				return false;
			}
			const SFairyGuiObjectHandle handle = object.GetHandle();
			const uint64_t key = (static_cast<uint64_t>(handle.generation) << 32u) | handle.index;
			const auto existing = marks.find(key);
			if (existing != marks.end())
			{
				return existing->second == 1;
			}
			marks[key] = 1;
			std::vector<SFairyGuiObjectHandle> targets;
			object.Relations().TargetHandlesForAxis(horizontal, targets);
			for (SFairyGuiObjectHandle targetHandle : targets)
			{
				CGObject* pTarget = Context().Objects().ResolveAs<CGObject>(targetHandle);
				if (pTarget != nullptr && visit(*pTarget))
				{
					return true;
				}
			}
			marks[key] = 2;
			return false;
		};
		std::function<bool(const CGObject&)> scanTree = [&](const CGObject& object)
		{
			if (object.IsDisposed())
			{
				return false;
			}
			if (visit(object))
			{
				return true;
			}
			const auto* pComponent = dynamic_cast<const CGComponent*>(&object);
			if (pComponent == nullptr)
			{
				return false;
			}
			for (size_t index = 0; index < pComponent->ChildCount(); ++index)
			{
				const CGObject* pChild = pComponent->ChildAt(index);
				if (pChild != nullptr && scanTree(*pChild))
				{
					return true;
				}
			}
			return false;
		};
		return scanTree(*this);
	};
	return hasAxisCycle(true) || hasAxisCycle(false);
}

bool CGComponent::ResolveRelations(uint32_t maximumIterations)
{
	if (IsDisposed() || maximumIterations == 0 || HasRelationCycle())
	{
		return false;
	}
	for (uint32_t iteration = 0; iteration < maximumIterations; ++iteration)
	{
		if (!ApplyRelationsPass())
		{
			RefreshContentBounds();
			return true;
		}
	}
	return false;
}

void CGComponent::OnDispose()
{
	m_transitions.clear();
	m_scrollPane.reset();
	m_childById.clear();
	while (!m_overlays.empty())
	{
		std::unique_ptr<CGObject> child = std::move(m_overlays.back());
		m_overlays.pop_back();
		DisplayContainer()->RemoveChild(child->DisplayObject());
		child->m_pParent = nullptr;
		child->Dispose();
	}
	while (!m_children.empty())
	{
		std::unique_ptr<CGObject> child = std::move(m_children.back());
		m_children.pop_back();
		ContentContainer()->RemoveChild(child->DisplayObject());
		child->m_pParent = nullptr;
		child->Dispose();
	}
	m_controllers.clear();
}
}
