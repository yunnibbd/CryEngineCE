#include "Controller.h"

#include "../Controls/GComponent.h"
#include "../Animation/Transition.h"
#include "../../Format/ByteBuffer.h"

#include <cstring>
#include <algorithm>

namespace Cry::FairyGUI
{
namespace
{
const std::string& EmptyString()
{
	static const std::string value;
	return value;
}
}

CController::CController(CGComponent& parent)
	: m_parent(parent)
{
}

Format::TResult<void> CController::Setup(const Format::FBufferView& data,
	const Format::FPackageData& packageData)
{
	Format::CByteBuffer buffer(data);
	buffer.SetVersion(packageData.header.version);
	buffer.SetStringTable(&packageData.stringTable);
	auto block = buffer.SeekBlock(0, 0);
	if (!block || !block.Value())
	{
		return Format::TResult<void>::Failure(block ? Format::MakeFuiError(
			Format::EFuiErrorCode::InvalidOffset, data.Offset(), "controller block 0 is missing") : block.Error());
	}
	auto name = buffer.ReadStringRef();
	auto autoDepth = buffer.ReadBool();
	if (!name || !autoDepth)
	{
		return Format::TResult<void>::Failure(!name ? name.Error() : autoDepth.Error());
	}
	m_name = name.TakeValue();
	m_autoRadioGroupDepth = autoDepth.Value();

	block = buffer.SeekBlock(0, 1);
	if (!block || !block.Value())
	{
		return Format::TResult<void>::Failure(block ? Format::MakeFuiError(
			Format::EFuiErrorCode::InvalidOffset, data.Offset(), "controller block 1 is missing") : block.Error());
	}
	auto count = buffer.ReadI16();
	if (!count || count.Value() < 0)
	{
		return Format::TResult<void>::Failure(!count ? count.Error() : Format::MakeFuiError(
			Format::EFuiErrorCode::InvalidCount, buffer.AbsoluteOffset() - 2, "controller page count is invalid"));
	}
	m_pageIds.reserve(static_cast<size_t>(count.Value()));
	m_pageNames.reserve(static_cast<size_t>(count.Value()));
	for (int32_t index = 0; index < count.Value(); ++index)
	{
		auto id = buffer.ReadStringRef();
		auto pageName = buffer.ReadStringRef();
		if (!id || !pageName)
		{
			return Format::TResult<void>::Failure(!id ? id.Error() : pageName.Error());
		}
		m_pageIds.push_back(id.TakeValue());
		m_pageNames.push_back(pageName.TakeValue());
	}
	int32_t homePage = 0;
	if (packageData.header.version >= 2)
	{
		auto homeType = buffer.ReadU8();
		if (!homeType)
		{
			return Format::TResult<void>::Failure(homeType.Error());
		}
		if (homeType.Value() == 1)
		{
			auto selected = buffer.ReadI16();
			if (!selected)
			{
				return Format::TResult<void>::Failure(selected.Error());
			}
			homePage = selected.Value();
		}
		else if (homeType.Value() == 3)
		{
			auto variableName = buffer.ReadStringRef();
			if (!variableName)
			{
				return Format::TResult<void>::Failure(variableName.Error());
			}
		}
	}
	if (!m_pageIds.empty())
	{
		m_selectedIndex = homePage >= 0 && static_cast<size_t>(homePage) < m_pageIds.size() ? homePage : 0;
	}

	block = buffer.SeekBlock(0, 2);
	if (!block) return Format::TResult<void>::Failure(block.Error());
	if (block.Value())
	{
		auto actionCount = buffer.ReadI16();
		if (!actionCount || actionCount.Value() < 0 || actionCount.Value() > 4096)
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::InvalidCount, buffer.AbsoluteOffset(), "controller action count is invalid"));
		m_actions.reserve(static_cast<size_t>(actionCount.Value()));
		for (int32_t actionIndex = 0; actionIndex < actionCount.Value(); ++actionIndex)
		{
			auto recordSize = buffer.ReadU16();
			if (!recordSize || recordSize.Value() > buffer.Remaining())
				return Format::TResult<void>::Failure(Format::MakeFuiError(
					Format::EFuiErrorCode::InvalidLength, buffer.AbsoluteOffset(), "controller action exceeds its block"));
			const size_t recordEnd = buffer.Position() + recordSize.Value();
			auto type = buffer.ReadU8();
			if (!type || type.Value() > 1)
				return Format::TResult<void>::Failure(Format::MakeFuiError(
					Format::EFuiErrorCode::MalformedRecord, buffer.AbsoluteOffset(), "controller action type is invalid"));
			FAction action;
			action.type = type.Value();
			auto readPageSet = [&](std::vector<std::string>& pages) -> Format::TResult<void>
			{
				auto pageCount = buffer.ReadI16();
				if (!pageCount || pageCount.Value() < 0 || pageCount.Value() > 4096)
					return Format::TResult<void>::Failure(Format::MakeFuiError(
						Format::EFuiErrorCode::InvalidCount, buffer.AbsoluteOffset(), "controller action page count is invalid"));
				pages.reserve(static_cast<size_t>(pageCount.Value()));
				for (int32_t pageIndex = 0; pageIndex < pageCount.Value(); ++pageIndex)
				{
					auto page = buffer.ReadStringRef();
					if (!page) return Format::TResult<void>::Failure(page.Error());
					pages.push_back(page.TakeValue());
				}
				return Format::TResult<void>::Success();
			};
			auto from = readPageSet(action.fromPages); if (!from) return from;
			auto to = readPageSet(action.toPages); if (!to) return to;
			if (action.type == 0)
			{
				auto name = buffer.ReadStringRef(); auto playTimes = buffer.ReadI32();
				auto delay = buffer.ReadF32(); auto stopOnExit = buffer.ReadBool();
				if (!name || !playTimes || !delay || !stopOnExit)
					return Format::TResult<void>::Failure(Format::MakeFuiError(
						Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "play-transition action is truncated"));
				action.transitionName = name.TakeValue();
				action.playTimes = std::max(1, playTimes.Value());
				action.delay = std::max(0.0f, delay.Value());
				action.stopOnExit = stopOnExit.Value();
			}
			else
			{
				auto objectId = buffer.ReadStringRef(); auto controllerName = buffer.ReadStringRef();
				auto targetPage = buffer.ReadStringRef();
				if (!objectId || !controllerName || !targetPage)
					return Format::TResult<void>::Failure(Format::MakeFuiError(
						Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "change-page action is truncated"));
				action.objectId = objectId.TakeValue();
				action.controllerName = controllerName.TakeValue();
				action.targetPage = targetPage.TakeValue();
			}
			m_actions.push_back(std::move(action));
			auto positioned = buffer.SetPosition(recordEnd);
			if (!positioned) return positioned;
		}
	}
	return Format::TResult<void>::Success();
}

const std::string& CController::SelectedPageId() const
{
	return m_selectedIndex >= 0 && static_cast<size_t>(m_selectedIndex) < m_pageIds.size()
		? m_pageIds[m_selectedIndex] : EmptyString();
}

const std::string& CController::SelectedPageName() const
{
	return m_selectedIndex >= 0 && static_cast<size_t>(m_selectedIndex) < m_pageNames.size()
		? m_pageNames[m_selectedIndex] : EmptyString();
}

const std::string& CController::PreviousPageId() const
{
	return m_previousIndex >= 0 && static_cast<size_t>(m_previousIndex) < m_pageIds.size()
		? m_pageIds[m_previousIndex] : EmptyString();
}

int32_t CController::PageIndexById(const char* pageId) const
{
	if (pageId == nullptr)
	{
		return -1;
	}
	for (size_t index = 0; index < m_pageIds.size(); ++index)
	{
		if (m_pageIds[index] == pageId)
		{
			return static_cast<int32_t>(index);
		}
	}
	return -1;
}

int32_t CController::PageIndexByName(const char* pageName) const
{
	if (pageName == nullptr)
	{
		return -1;
	}
	for (size_t index = 0; index < m_pageNames.size(); ++index)
	{
		if (m_pageNames[index] == pageName)
		{
			return static_cast<int32_t>(index);
		}
	}
	return -1;
}

bool CController::SetSelectedIndex(int32_t index, bool dispatchEvent)
{
	if (index < 0 || static_cast<size_t>(index) >= m_pageIds.size())
	{
		return false;
	}
	if (index == m_selectedIndex)
	{
		return true;
	}
	m_changing = true;
	m_previousIndex = m_selectedIndex;
	const std::string previousPage = PreviousPageId();
	m_selectedIndex = index;
	m_parent.ApplyController(*this);
	RunActions(previousPage, SelectedPageId());
	m_changing = false;
	if (dispatchEvent)
	{
		m_parent.DispatchEvent(EFairyGuiEventId::Changed);
	}
	return true;
}

void CController::RunActions(const std::string& previousPage, const std::string& currentPage)
{
	for (FAction& action : m_actions)
	{
		const bool fromMatches = action.fromPages.empty()
			|| std::find(action.fromPages.begin(), action.fromPages.end(), previousPage) != action.fromPages.end();
		const bool toMatches = action.toPages.empty()
			|| std::find(action.toPages.begin(), action.toPages.end(), currentPage) != action.toPages.end();
		if (fromMatches && toMatches) EnterAction(action); else LeaveAction(action);
	}
}

void CController::EnterAction(FAction& action)
{
	if (action.type == 0)
	{
		CTransition* pTransition = m_parent.FindTransition(action.transitionName.c_str());
		if (pTransition != nullptr)
			action.activeTransition = pTransition->Play(static_cast<uint32_t>(action.playTimes), action.delay);
		return;
	}
	CGComponent* pTarget = &m_parent;
	if (!action.objectId.empty())
		pTarget = dynamic_cast<CGComponent*>(m_parent.FindChildById(action.objectId.c_str()));
	if (pTarget == nullptr || action.controllerName.empty()) return;
	CController* pController = pTarget->FindController(action.controllerName.c_str());
	if (pController == nullptr || pController == this || pController->IsChanging()) return;
	if (action.targetPage == "~1")
	{
		if (SelectedIndex() < static_cast<int32_t>(pController->PageCount()))
			pController->SetSelectedIndex(SelectedIndex());
	}
	else if (action.targetPage == "~2") pController->SetSelectedPage(SelectedPageName().c_str());
	else pController->SetSelectedPageId(action.targetPage.c_str());
}

void CController::LeaveAction(FAction& action)
{
	if (action.type == 0 && action.stopOnExit && action.activeTransition.IsValid())
	{
		m_parent.StopTransition(action.activeTransition);
		action.activeTransition.Reset();
	}
}

bool CController::SetSelectedPage(const char* page, bool dispatchEvent)
{
	int32_t index = PageIndexByName(page);
	if (index < 0)
	{
		index = PageIndexById(page);
	}
	return SetSelectedIndex(index, dispatchEvent);
}

bool CController::SetSelectedPageId(const char* pageId, bool dispatchEvent)
{
	return SetSelectedIndex(PageIndexById(pageId), dispatchEvent);
}
}
