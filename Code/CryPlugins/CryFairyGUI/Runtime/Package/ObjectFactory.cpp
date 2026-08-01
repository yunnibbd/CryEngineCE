#include "ObjectFactory.h"

#include "../../Format/ByteBuffer.h"
#include "../Controls/GButton.h"
#include "../Controls/GComboBox.h"
#include "../Controls/GComponent.h"
#include "../Controls/GGraph.h"
#include "../Controls/GGroup.h"
#include "../Controls/GImage.h"
#include "../Controls/GList.h"
#include "../Controls/GLabel.h"
#include "../Controls/GLoader.h"
#include "../Controls/GMovieClip.h"
#include "../Controls/ObjectProperty.h"
#include "../Controls/GProgressBar.h"
#include "../Controls/GRichTextField.h"
#include "../Controls/GScrollBar.h"
#include "../Controls/GSlider.h"
#include "../Controls/GTextField.h"
#include "../Controls/GTextInput.h"
#include "../Controls/GTree.h"
#include "../Controls/ScrollPane.h"
#include "../Controller/Controller.h"
#include "../Foundation/ConstructionScope.h"
#include "../Foundation/WireConversions.h"
#include "../Layout/Relations.h"
#include "../Gears/Gear.h"
#include "../Animation/Transition.h"
#include "../Resources/PackageAssetProvider.h"

#include <algorithm>

namespace Cry::FairyGUI
{
namespace
{
Format::FFuiError ConstructionError(const Format::FBufferView& data, const char* message)
{
	return Format::MakeFuiError(Format::EFuiErrorCode::MalformedRecord, data.Offset(), message);
}

Format::FFuiError UnsupportedObjectTypeError(const Format::FBufferView& data, uint8_t wireType)
{
	const std::string message = "object type " + std::to_string(static_cast<unsigned>(wireType))
		+ " is unsupported by the current runtime capability set";
	return Format::MakeFuiError(Format::EFuiErrorCode::UnsupportedItemType, data.Offset(), message.c_str());
}

Format::FFuiError UnsupportedPackageItemTypeError(const Format::FPackageItem& item)
{
	const std::string message = "package item type "
		+ std::to_string(static_cast<unsigned>(item.type))
		+ " is a resource or unsupported runtime capability and cannot be instantiated";
	return Format::MakeFuiError(Format::EFuiErrorCode::UnsupportedItemType,
		item.rawData.Offset(), message.c_str());
}

FColor DecodeWireColor(uint32_t value)
{
	return { ((value >> 24) & 0xffu) / 255.0f,
		((value >> 16) & 0xffu) / 255.0f,
		((value >> 8) & 0xffu) / 255.0f,
		(value & 0xffu) / 255.0f };
}

void DispatchConstructedTree(CGObject& object)
{
	if (auto* pComponent = dynamic_cast<CGComponent*>(&object))
	{
		for (size_t index = 0; index < pComponent->ChildCount(); ++index)
		{
			CGObject* pChild = pComponent->ChildAt(index);
			if (pChild != nullptr && !pChild->IsDisposed())
				DispatchConstructedTree(*pChild);
		}
	}
	if (!object.IsDisposed())
		object.DispatchEvent(EFairyGuiEventId::Constructed);
}
}

Format::TResult<std::unique_ptr<CGObject>> CObjectFactory::Create(
	CUIPackage& package, const Format::FPackageItem& item)
{
	std::vector<FConstructionKey> stack;
	auto created = CreateItem(package, item, stack);
	if (created)
		DispatchConstructedTree(*created.Value());
	return created;
}

Format::TResult<std::unique_ptr<CGObject>> CObjectFactory::Create(CUIPackage& package, const char* resourceName)
{
	const Format::FPackageItem* pItem = package.FindItemByName(resourceName);
	if (pItem == nullptr)
	{
		return Format::TResult<std::unique_ptr<CGObject>>::Failure(
			Format::MakeFuiError(Format::EFuiErrorCode::MissingReference, 0, "package resource was not found"));
	}
	return Create(package, *pItem);
}

Format::TResult<std::unique_ptr<CGObject>> CObjectFactory::CreateItem(CUIPackage& package,
	const Format::FPackageItem& item, std::vector<FConstructionKey>& stack)
{
	if (item.type != Format::EWirePackageItemType::Image
		&& item.type != Format::EWirePackageItemType::MovieClip
		&& item.type != Format::EWirePackageItemType::Component)
	{
		return Format::TResult<std::unique_ptr<CGObject>>::Failure(
			UnsupportedPackageItemTypeError(item));
	}
	if (stack.size() >= m_maximumNestedDepth)
	{
		const std::string message = "component nesting exceeds configured limit of "
			+ std::to_string(m_maximumNestedDepth) + " levels";
		return Format::TResult<std::unique_ptr<CGObject>>::Failure(
			Format::MakeFuiError(Format::EFuiErrorCode::InvalidCount,
				item.rawData.Offset(), message.c_str()));
	}
	const FConstructionKey key(package.Id(), item.id);
	if (std::find(stack.begin(), stack.end(), key) != stack.end())
	{
		return Format::TResult<std::unique_ptr<CGObject>>::Failure(
			Format::MakeFuiError(Format::EFuiErrorCode::MalformedRecord, item.rawData.Offset(), "recursive component reference"));
	}

	const EObjectType type = ToRuntimeType(item.objectType);
	std::unique_ptr<CGObject> createdObject = CreateByType(type);
	if (!createdObject)
	{
		return Format::TResult<std::unique_ptr<CGObject>>::Failure(
			UnsupportedObjectTypeError(item.rawData, static_cast<uint8_t>(item.objectType)));
	}
	CConstructionScope construction(std::move(createdObject));
	std::unique_ptr<CGObject>& object = construction.Object();
	object->SetPackageOwner(m_packages.Share(&package));
	object->SetId(item.id);
	object->SetName(item.name);
	object->SetResourceUrl("ui://" + package.Id() + item.id);
	object->SetInitialSize(static_cast<float>(item.width), static_cast<float>(item.height));
	object->SetSize(static_cast<float>(item.width), static_cast<float>(item.height));

	if (item.type == Format::EWirePackageItemType::Image && type == EObjectType::Image)
	{
		InitializeImage(static_cast<CGImage&>(*object), package, item);
	}
	else if (item.type == Format::EWirePackageItemType::MovieClip && type == EObjectType::MovieClip)
	{
		auto setup = static_cast<CGMovieClip&>(*object).SetupResource(package, item);
		if (!setup) return Format::TResult<std::unique_ptr<CGObject>>::Failure(setup.Error());
	}
	else if (item.type == Format::EWirePackageItemType::Component)
	{
		CGComponent* pComponent = dynamic_cast<CGComponent*>(object.get());
		if (pComponent == nullptr)
		{
			return Format::TResult<std::unique_ptr<CGObject>>::Failure(
				Format::MakeFuiError(Format::EFuiErrorCode::MalformedRecord, item.rawData.Offset(), "component item did not create a component object"));
		}
		stack.push_back(key);
		auto constructed = ConstructComponent(*pComponent, package, item, stack);
		stack.pop_back();
		if (!constructed)
		{
			return Format::TResult<std::unique_ptr<CGObject>>::Failure(constructed.Error());
		}
	}
	return Format::TResult<std::unique_ptr<CGObject>>::Success(construction.Commit());
}

std::unique_ptr<CGObject> CObjectFactory::CreateByType(EObjectType type)
{
	switch (type)
	{
	case EObjectType::Image:
		return std::make_unique<CGImage>(m_context);
	case EObjectType::Graph:
		return std::make_unique<CGGraph>(m_context);
	case EObjectType::Loader:
	{
		auto loader = std::make_unique<CGLoader>(m_context);
		loader->SetPackageRegistry(&m_packages);
		return loader;
	}
	case EObjectType::MovieClip:
		return std::make_unique<CGMovieClip>(m_context);
	case EObjectType::Group:
		return std::make_unique<CGGroup>(m_context);
	case EObjectType::Text:
		return std::make_unique<CGTextField>(m_context, type);
	case EObjectType::RichText:
		return std::make_unique<CGRichTextField>(m_context);
	case EObjectType::InputText:
		return std::make_unique<CGTextInput>(m_context);
	case EObjectType::Button:
		return std::make_unique<CGButton>(m_context);
	case EObjectType::Label:
		return std::make_unique<CGLabel>(m_context);
	case EObjectType::ComboBox:
		return std::make_unique<CGComboBox>(m_context);
	case EObjectType::ProgressBar:
		return std::make_unique<CGProgressBar>(m_context);
	case EObjectType::Slider:
		return std::make_unique<CGSlider>(m_context);
	case EObjectType::ScrollBar:
		return std::make_unique<CGScrollBar>(m_context);
	case EObjectType::Tree:
		return std::make_unique<CGTree>(m_context);
	case EObjectType::Component:
		return std::make_unique<CGComponent>(m_context, type);
	case EObjectType::List:
		return std::make_unique<CGList>(m_context);
	default:
		return {};
	}
}

Format::TResult<void> CObjectFactory::ConstructComponent(CGComponent& component, CUIPackage& package,
	const Format::FPackageItem& item, std::vector<FConstructionKey>& stack)
{
	auto blueprintResult = package.GetComponentBlueprint(item);
	if (!blueprintResult)
	{
		return Format::TResult<void>::Failure(blueprintResult.Error());
	}
	const Format::FComponentBlueprint& blueprint = *blueprintResult.Value();
	component.SetInitialSize(static_cast<float>(blueprint.sourceWidth), static_cast<float>(blueprint.sourceHeight));
	component.SetSize(static_cast<float>(blueprint.sourceWidth), static_cast<float>(blueprint.sourceHeight));
	component.DisplayContainer()->SetOpaque(blueprint.opaque);
	if (blueprint.hasMargin)
		component.SetMargin({ static_cast<float>(blueprint.marginLeft), static_cast<float>(blueprint.marginTop),
			static_cast<float>(blueprint.marginRight), static_cast<float>(blueprint.marginBottom) });
	if (blueprint.hasPivot)
	{
		component.SetPivot(blueprint.pivotX, blueprint.pivotY, blueprint.pivotAsAnchor);
	}
	if (blueprint.hasClipSoftness)
		component.SetClipSoftness({ blueprint.clipSoftnessX, blueprint.clipSoftnessY });
	if (blueprint.overflow == 1)
	{
		component.SetClipToBounds(true);
	}
	else if (blueprint.overflow == 2)
	{
		if (!blueprint.scrollData.IsValid())
			return Format::TResult<void>::Failure(ConstructionError(item.rawData,
				"scroll component is missing block 7"));
		Format::FFuiError error;
		if (!component.SetupScrollPane(blueprint.scrollData, package.Data(), error))
			return Format::TResult<void>::Failure(std::move(error));
	}

	for (const Format::FBufferView& controllerData : blueprint.controllers)
	{
		auto controller = std::make_unique<CController>(component);
		auto setup = controller->Setup(controllerData, package.Data());
		if (!setup)
		{
			return setup;
		}
		if (!component.AddController(std::move(controller)))
		{
			return Format::TResult<void>::Failure(
				ConstructionError(controllerData, "controller name is duplicated"));
		}
	}

	for (const Format::FChildBlueprint& childBlueprint : blueprint.children)
	{
		std::unique_ptr<CGObject> child;
		if (!childBlueprint.sourceId.empty())
		{
			CUIPackage* pSourcePackage = childBlueprint.packageId.empty()
				? &package : m_packages.FindById(childBlueprint.packageId);
			const Format::FPackageItem* pSourceItem = pSourcePackage != nullptr
				? pSourcePackage->FindItemById(childBlueprint.sourceId.c_str()) : nullptr;
			if (pSourcePackage == nullptr || pSourceItem == nullptr)
			{
				return Format::TResult<void>::Failure(
					ConstructionError(childBlueprint.setupData, "child source item was not found"));
			}
			auto childResult = CreateItem(*pSourcePackage, *pSourceItem, stack);
			if (!childResult)
			{
				childResult.Error().context.push_back("construct child " + childBlueprint.elementId
					+ " from " + childBlueprint.sourceId);
				return Format::TResult<void>::Failure(childResult.Error());
			}
			child = childResult.TakeValue();
		}
		else
		{
			child = CreateByType(ToRuntimeType(childBlueprint.objectType));
			if (!child)
			{
				return Format::TResult<void>::Failure(
					UnsupportedObjectTypeError(childBlueprint.setupData, childBlueprint.objectType));
			}
			child->SetPackageOwner(m_packages.Share(&package));
		}

		auto setupResult = ApplySetup(*child, childBlueprint.setupData, package.Data());
		if (!setupResult)
		{
			setupResult.Error().context.push_back("base setup for child " + childBlueprint.elementId);
			return setupResult;
		}
		setupResult = ApplyTypeSetup(*child, childBlueprint.setupData, package, stack);
		if (!setupResult)
		{
			setupResult.Error().context.push_back("type setup for child " + childBlueprint.elementId);
			return setupResult;
		}
		if (!component.AddChild(std::move(child)))
		{
			return Format::TResult<void>::Failure(
				ConstructionError(childBlueprint.setupData, "child could not be attached"));
		}
	}
	for (size_t index = 0; index < blueprint.children.size(); ++index)
	{
		auto setup = ApplyAfterSetup(*component.ChildAt(index), component,
			blueprint.children[index].setupData, package.Data());
		if (!setup)
		{
			CGObject* pFailedChild = component.ChildAt(index);
			setup.Error().context.push_back("after-add setup for child "
				+ pFailedChild->Name() + " [type "
				+ std::to_string(static_cast<unsigned>(pFailedChild->Type())) + "]");
			return setup;
		}
	}
	if (blueprint.maskChildIndex >= 0)
	{
		CGObject* pMask = component.ChildAt(static_cast<size_t>(blueprint.maskChildIndex));
		if (pMask == nullptr || !component.ContentContainer()->SetMask(
			pMask->DisplayObject(), blueprint.maskInverted))
		{
			return Format::TResult<void>::Failure(ConstructionError(blueprint.componentData,
				"component mask child index is invalid"));
		}
	}
	if (!blueprint.pixelHitTestId.empty())
	{
		const Format::FPackageItem* pHitTestItem = package.FindItemById(
			blueprint.pixelHitTestId.c_str());
		if (pHitTestItem == nullptr || !pHitTestItem->hitTestData.IsValid())
		{
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::MissingReference, blueprint.componentData.Offset(),
				"component pixel hit-test image or bitmap data was not found"));
		}
		auto pixelHitTest = FPixelHitTestData::Parse(pHitTestItem->hitTestData);
		if (!pixelHitTest)
		{
			pixelHitTest.Error().context.push_back("pixel hit-test item "
				+ blueprint.pixelHitTestId);
			return Format::TResult<void>::Failure(pixelHitTest.Error());
		}
		component.DisplayContainer()->SetPixelHitTest(pixelHitTest.TakeValue(),
			{ static_cast<float>(blueprint.pixelHitTestOffsetX),
				static_cast<float>(blueprint.pixelHitTestOffsetY) },
			{ static_cast<float>(blueprint.sourceWidth),
				static_cast<float>(blueprint.sourceHeight) });
	}
	else if (blueprint.shapeHitTestChildIndex >= 0)
	{
		CGObject* pShape = component.ChildAt(
			static_cast<size_t>(blueprint.shapeHitTestChildIndex));
		if (pShape == nullptr || !component.DisplayContainer()->SetShapeHitTest(
			pShape->DisplayObjectShared()))
		{
			return Format::TResult<void>::Failure(ConstructionError(
				blueprint.componentData, "component shape hit-test child index is invalid"));
		}
	}
	for (size_t index = 0; index < component.ChildCount(); ++index)
		if (CGGroup* pGroup = dynamic_cast<CGGroup*>(component.ChildAt(index))) pGroup->LayoutMembers();
	if (blueprint.relationData.IsValid())
	{
		auto relations = component.Relations().Setup(
			blueprint.relationData, package.Data(), false, true);
		if (!relations)
		{
			return relations;
		}
	}
	for (size_t index = 0; index < blueprint.children.size(); ++index)
	{
		CGObject* pChild = component.ChildAt(index);
		auto relations = pChild->Relations().Setup(
			blueprint.children[index].setupData, package.Data(), true, false);
		if (!relations)
		{
			return relations;
		}
		auto gears = ApplyGears(*pChild, blueprint.children[index].setupData, package.Data());
		if (!gears)
		{
			return gears;
		}
	}
	for (const Format::FBufferView& transitionData : blueprint.transitions)
	{
		auto transition = std::make_unique<CTransition>(component);
		auto setup = transition->Setup(transitionData, package.Data());
		if (!setup) return setup;
		if (!component.AddTransition(std::move(transition)))
		{
			return Format::TResult<void>::Failure(
				ConstructionError(transitionData, "transition name is duplicated"));
		}
	}
	auto extension = component.SetupComponentExtension(blueprint.extensionData, package.Data());
	if (!extension)
	{
		extension.Error().context.push_back("component extension " + item.id + " (" + item.name + ")");
		return extension;
	}
	if (auto* pCombo = dynamic_cast<CGComboBox*>(&component))
	{
		auto dropdown = BuildComboDropdown(*pCombo, package, stack);
		if (!dropdown)
		{
			dropdown.Error().context.push_back("combo box dropdown " + item.id + " (" + item.name + ")");
			return dropdown;
		}
	}
	if (component.ScrollPane() != nullptr)
	{
		auto scrollBars = BuildScrollBars(component, package, stack);
		if (!scrollBars)
		{
			scrollBars.Error().context.push_back("scroll bars " + item.id + " (" + item.name + ")");
			return scrollBars;
		}
	}
	component.ApplyAllControllers();
	component.ResolveRelations();
	component.StartAutoTransitions();
	return Format::TResult<void>::Success();
}

Format::TResult<void> CObjectFactory::BuildScrollBars(CGComponent& component, CUIPackage& package,
	std::vector<FConstructionKey>& stack)
{
	CScrollPane* pPane = component.ScrollPane();
	if (pPane == nullptr) return Format::TResult<void>::Success();
	auto build = [&](const std::string& url, bool vertical) -> Format::TResult<void>
	{
		if (url.empty()) return Format::TResult<void>::Success();
		CUIPackage* pBarPackage = nullptr;
		const Format::FPackageItem* pBarItem = nullptr;
		if (!ResolvePackageUrl(url, package, pBarPackage, pBarItem))
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::MissingReference, 0, "scroll bar resource was not found"));
		auto objectResult = CreateItem(*pBarPackage, *pBarItem, stack);
		if (!objectResult) return Format::TResult<void>::Failure(objectResult.Error());
		std::unique_ptr<CGObject> object = objectResult.TakeValue();
		auto* pScrollBar = dynamic_cast<CGScrollBar*>(object.get());
		if (pScrollBar == nullptr)
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::MalformedRecord, pBarItem->rawData.Offset(),
				"scroll pane resource is not a scrollbar"));
		std::unique_ptr<CGScrollBar> scrollBar(static_cast<CGScrollBar*>(object.release()));
		if (!pPane->AttachScrollBar(std::move(scrollBar), vertical))
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::MalformedRecord, pBarItem->rawData.Offset(),
				"scrollbar could not be attached"));
		return Format::TResult<void>::Success();
	};
	if (auto result = build(pPane->VerticalScrollBarUrl(), true); !result) return result;
	if (auto result = build(pPane->HorizontalScrollBarUrl(), false); !result) return result;
	auto buildRefresh = [&](const std::string& url, bool header) -> Format::TResult<void>
	{
		if (url.empty()) return Format::TResult<void>::Success();
		CUIPackage* pRefreshPackage = nullptr;
		const Format::FPackageItem* pRefreshItem = nullptr;
		if (!ResolvePackageUrl(url, package, pRefreshPackage, pRefreshItem))
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::MissingReference, 0, "scroll refresh resource was not found"));
		auto objectResult = CreateItem(*pRefreshPackage, *pRefreshItem, stack);
		if (!objectResult) return Format::TResult<void>::Failure(objectResult.Error());
		std::unique_ptr<CGObject> object = objectResult.TakeValue();
		auto* pComponent = dynamic_cast<CGComponent*>(object.get());
		if (pComponent == nullptr)
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::MalformedRecord, pRefreshItem->rawData.Offset(),
				"scroll refresh resource is not a component"));
		std::unique_ptr<CGComponent> refresh(static_cast<CGComponent*>(object.release()));
		if (!pPane->AttachRefreshBar(std::move(refresh), header))
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::MalformedRecord, pRefreshItem->rawData.Offset(),
				"scroll refresh resource could not be attached"));
		return Format::TResult<void>::Success();
	};
	if (auto result = buildRefresh(pPane->HeaderUrl(), true); !result) return result;
	return buildRefresh(pPane->FooterUrl(), false);
}

Format::TResult<void> CObjectFactory::BuildComboDropdown(CGComboBox& combo, CUIPackage& package,
	std::vector<FConstructionKey>& stack)
{
	if (combo.DropdownUrl().empty()) return Format::TResult<void>::Success();
	CUIPackage* pDropdownPackage = nullptr;
	const Format::FPackageItem* pDropdownItem = nullptr;
	if (!ResolvePackageUrl(combo.DropdownUrl(), package, pDropdownPackage, pDropdownItem))
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::MissingReference, 0, "combo box dropdown resource was not found"));
	auto dropdownResult = CreateItem(*pDropdownPackage, *pDropdownItem, stack);
	if (!dropdownResult) return Format::TResult<void>::Failure(dropdownResult.Error());
	std::unique_ptr<CGObject> dropdown = dropdownResult.TakeValue();
	auto* pDropdownComponent = dynamic_cast<CGComponent*>(dropdown.get());
	CGList* pList = pDropdownComponent != nullptr
		? dynamic_cast<CGList*>(pDropdownComponent->FindChildByName("list")) : nullptr;
	if (pList == nullptr)
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::MalformedRecord, pDropdownItem->rawData.Offset(),
			"combo box dropdown must contain a list named 'list'"));
	while (pList->ChildCount() > 0) pList->RemoveChild(pList->ChildAt(pList->ChildCount() - 1));
	CUIPackage* pItemPackage = nullptr;
	const Format::FPackageItem* pItem = nullptr;
	if (!pList->DefaultItemUrl().empty()
		&& !ResolvePackageUrl(pList->DefaultItemUrl(), package, pItemPackage, pItem))
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::MissingReference, pDropdownItem->rawData.Offset(),
			"combo box list default item was not found"));
	CGComboBox::FDropdownItemFactory itemFactory;
	if (pItem != nullptr)
	{
		std::shared_ptr<CUIPackage> itemPackage = m_packages.Share(pItemPackage);
		const std::string itemId = pItem->id;
		CUIContext* const pContext = &m_context;
		CPackageRegistry* const pPackages = &m_packages;
		const uint32_t maximumNestedDepth = m_maximumNestedDepth;
		itemFactory = [itemPackage = std::move(itemPackage), itemId, pContext, pPackages,
			maximumNestedDepth]() -> std::unique_ptr<CGObject>
		{
			if (!itemPackage || pContext == nullptr || pPackages == nullptr) return {};
			const Format::FPackageItem* pSourceItem = itemPackage->FindItemById(itemId.c_str());
			if (pSourceItem == nullptr) return {};
			CObjectFactory factory(*pContext, *pPackages, maximumNestedDepth);
			auto result = factory.Create(*itemPackage, *pSourceItem);
			return result ? result.TakeValue() : std::unique_ptr<CGObject>{};
		};
	}
	combo.SetDropdown(std::move(dropdown), pList, std::move(itemFactory));
	return Format::TResult<void>::Success();
}

Format::TResult<void> CObjectFactory::ApplyGears(CGObject& object,
	const Format::FBufferView& setupData, const Format::FPackageData& packageData)
{
	Format::CByteBuffer buffer(setupData);
	buffer.SetVersion(packageData.header.version);
	buffer.SetStringTable(&packageData.stringTable);
	auto found = buffer.SeekBlock(0, 2);
	if (!found)
	{
		return Format::TResult<void>::Failure(found.Error());
	}
	if (!found.Value())
	{
		return Format::TResult<void>::Success();
	}
	auto count = buffer.ReadI16();
	if (!count || count.Value() < 0)
	{
		return Format::TResult<void>::Failure(!count ? count.Error() : Format::MakeFuiError(
			Format::EFuiErrorCode::InvalidCount, buffer.AbsoluteOffset() - 2, "gear count is invalid"));
	}
	for (int32_t index = 0; index < count.Value(); ++index)
	{
		auto recordSize = buffer.ReadU16();
		if (!recordSize || recordSize.Value() > buffer.Remaining())
		{
			return Format::TResult<void>::Failure(!recordSize ? recordSize.Error() : Format::MakeFuiError(
				Format::EFuiErrorCode::InvalidLength, buffer.AbsoluteOffset() - 2, "gear record exceeds child data"));
		}
		const size_t recordEnd = buffer.Position() + recordSize.Value();
		auto type = buffer.ReadU8();
		if (!type || type.Value() > 9)
		{
			return Format::TResult<void>::Failure(!type ? type.Error() : Format::MakeFuiError(
				Format::EFuiErrorCode::MalformedRecord, buffer.AbsoluteOffset() - 1, "gear type is invalid"));
		}
		auto gear = std::make_unique<CGear>(object, type.Value());
		auto setup = gear->Setup(buffer, packageData);
		if (!setup)
		{
			return setup;
		}
		if (!object.AddGear(std::move(gear)))
		{
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::MalformedRecord, buffer.AbsoluteOffset(), "gear type is duplicated"));
		}
		auto seek = buffer.SetPosition(recordEnd);
		if (!seek)
		{
			return seek;
		}
	}
	return Format::TResult<void>::Success();
}

Format::TResult<void> CObjectFactory::ApplyAfterSetup(CGObject& object, CGComponent& parent,
	const Format::FBufferView& setupData, const Format::FPackageData& packageData)
{
	Format::CByteBuffer buffer(setupData);
	buffer.SetVersion(packageData.header.version);
	buffer.SetStringTable(&packageData.stringTable);
	auto found = buffer.SeekBlock(0, 1);
	if (!found) return Format::TResult<void>::Failure(found.Error());
	if (found.Value())
	{
		auto tooltip = buffer.ReadStringRef();
		auto groupIndex = buffer.ReadI16();
		if (!tooltip || !groupIndex)
			return Format::TResult<void>::Failure(ConstructionError(setupData, "child after-add setup is truncated"));
		object.SetTooltip(tooltip.TakeValue());
		if (groupIndex.Value() >= 0)
		{
			CGObject* pCandidate = parent.ChildAt(static_cast<size_t>(groupIndex.Value()));
			CGGroup* pGroup = dynamic_cast<CGGroup*>(pCandidate);
			if (pGroup == nullptr)
				return Format::TResult<void>::Failure(ConstructionError(setupData, "child group index is invalid"));
			object.SetGroup(pGroup);
		}
	}
	if (CGComponent* pComponent = dynamic_cast<CGComponent*>(&object))
		return pComponent->SetupComponentAfterAdd(setupData, packageData);
	return Format::TResult<void>::Success();
}

Format::TResult<void> CObjectFactory::ApplySetup(CGObject& object, const Format::FBufferView& setupData,
	const Format::FPackageData& packageData)
{
	Format::CByteBuffer buffer(setupData);
	buffer.SetVersion(packageData.header.version);
	buffer.SetStringTable(&packageData.stringTable);
	auto found = buffer.SeekBlock(0, 0);
	if (!found || !found.Value() || !buffer.Skip(5))
	{
		return Format::TResult<void>::Failure(ConstructionError(setupData, "child setup block 0 is missing"));
	}
	auto id = buffer.ReadStringRef();
	auto name = buffer.ReadStringRef();
	auto x = buffer.ReadI32();
	auto y = buffer.ReadI32();
	if (!id || !name || !x || !y)
	{
		return Format::TResult<void>::Failure(ConstructionError(setupData, "child identity or position is truncated"));
	}
	object.SetId(id.TakeValue());
	object.SetName(name.TakeValue());
	object.SetPosition(static_cast<float>(x.Value()), static_cast<float>(y.Value()));

	auto hasSize = buffer.ReadBool();
	if (!hasSize)
	{
		return Format::TResult<void>::Failure(hasSize.Error());
	}
	if (hasSize.Value())
	{
		auto width = buffer.ReadI32();
		auto height = buffer.ReadI32();
		if (!width || !height)
		{
			return Format::TResult<void>::Failure(ConstructionError(setupData, "child size is truncated"));
		}
		object.SetInitialSize(static_cast<float>(width.Value()), static_cast<float>(height.Value()));
		object.SetSize(static_cast<float>(width.Value()), static_cast<float>(height.Value()));
	}

	auto hasLimits = buffer.ReadBool();
	if (!hasLimits)
	{
		return Format::TResult<void>::Failure(hasLimits.Error());
	}
	if (hasLimits.Value())
	{
		auto minWidth = buffer.ReadI32();
		auto maxWidth = buffer.ReadI32();
		auto minHeight = buffer.ReadI32();
		auto maxHeight = buffer.ReadI32();
		if (!minWidth || !maxWidth || !minHeight || !maxHeight)
			return Format::TResult<void>::Failure(ConstructionError(setupData, "child size limits are truncated"));
		if (minWidth.Value() < 0 || minHeight.Value() < 0 || maxWidth.Value() < 0
			|| maxHeight.Value() < 0
			|| (maxWidth.Value() != 0 && maxWidth.Value() < minWidth.Value())
			|| (maxHeight.Value() != 0 && maxHeight.Value() < minHeight.Value()))
		{
			return Format::TResult<void>::Failure(
				ConstructionError(setupData, "child size limits are invalid"));
		}
		object.SetSizeLimits(static_cast<float>(minWidth.Value()),
			static_cast<float>(maxWidth.Value()), static_cast<float>(minHeight.Value()),
			static_cast<float>(maxHeight.Value()));
	}

	auto hasScale = buffer.ReadBool();
	if (!hasScale)
	{
		return Format::TResult<void>::Failure(hasScale.Error());
	}
	if (hasScale.Value())
	{
		auto scaleX = buffer.ReadF32();
		auto scaleY = buffer.ReadF32();
		if (!scaleX || !scaleY)
		{
			return Format::TResult<void>::Failure(ConstructionError(setupData, "child scale is truncated"));
		}
		object.SetScale(scaleX.Value(), scaleY.Value());
	}

	auto hasSkew = buffer.ReadBool();
	if (!hasSkew)
	{
		return Format::TResult<void>::Failure(hasSkew.Error());
	}
	if (hasSkew.Value())
	{
		auto skewX = buffer.ReadF32();
		auto skewY = buffer.ReadF32();
		if (!skewX || !skewY)
			return Format::TResult<void>::Failure(ConstructionError(setupData, "child skew is truncated"));
		object.SetSkew(skewX.Value(), skewY.Value());
	}

	auto hasPivot = buffer.ReadBool();
	if (!hasPivot)
	{
		return Format::TResult<void>::Failure(hasPivot.Error());
	}
	if (hasPivot.Value())
	{
		auto pivotX = buffer.ReadF32();
		auto pivotY = buffer.ReadF32();
		auto asAnchor = buffer.ReadBool();
		if (!pivotX || !pivotY || !asAnchor)
		{
			return Format::TResult<void>::Failure(ConstructionError(setupData, "child pivot is truncated"));
		}
		object.SetPivot(pivotX.Value(), pivotY.Value(), asAnchor.Value());
	}

	auto alpha = buffer.ReadF32();
	auto rotation = buffer.ReadF32();
	auto visible = buffer.ReadBool();
	auto touchable = buffer.ReadBool();
	auto grayed = buffer.ReadBool();
	auto blendMode = buffer.ReadU8();
	auto filter = buffer.ReadU8();
	if (!alpha || !rotation || !visible || !touchable || !grayed || !blendMode || !filter)
	{
		return Format::TResult<void>::Failure(ConstructionError(setupData, "child visual properties are truncated"));
	}
	EBlendMode decodedBlend = EBlendMode::NormalPremultiplied;
	if (!TryConvertWireBlendMode(blendMode.Value(), decodedBlend))
	{
		const std::string message = "blend mode "
			+ std::to_string(static_cast<unsigned>(blendMode.Value()))
			+ " requires an unsupported offscreen composite capability";
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::UnsupportedItemType, setupData.Offset(), message.c_str()));
	}
	if (filter.Value() != 0)
	{
		const std::string message = "filter "
			+ std::to_string(static_cast<unsigned>(filter.Value()))
			+ " requires an unsupported complex filter capability";
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::UnsupportedItemType, setupData.Offset(), message.c_str()));
	}
	auto customData = buffer.ReadStringRef();
	if (!customData)
		return Format::TResult<void>::Failure(ConstructionError(setupData, "child custom data is truncated"));
	object.SetAlpha(alpha.Value());
	object.SetRotation(rotation.Value());
	object.SetVisible(visible.Value());
	object.SetTouchable(touchable.Value());
	object.SetGrayed(grayed.Value());
	object.SetBlendMode(decodedBlend);
	object.SetCustomData(customData.TakeValue());
	return Format::TResult<void>::Success();
}

Format::TResult<void> CObjectFactory::ApplyTypeSetup(CGObject& object,
	const Format::FBufferView& setupData, CUIPackage& package, std::vector<FConstructionKey>& stack)
{
	const Format::FPackageData& packageData = package.Data();
	if (CGImage* pImage = dynamic_cast<CGImage*>(&object))
	{
		auto setup = pImage->SetupImage(setupData, packageData);
		if (!setup) return setup;
	}
	if (CGGraph* pGraph = dynamic_cast<CGGraph*>(&object))
	{
		auto setup = pGraph->SetupGraph(setupData, packageData);
		if (!setup) return setup;
	}
	if (CGLoader* pLoader = dynamic_cast<CGLoader*>(&object))
	{
		auto setup = pLoader->SetupLoader(setupData, packageData);
		if (!setup) return setup;
		auto initialized = InitializeLoader(*pLoader);
		if (!initialized) return initialized;
	}
	if (CGMovieClip* pMovieClip = dynamic_cast<CGMovieClip*>(&object))
	{
		auto setup = pMovieClip->SetupMovieClip(setupData, packageData);
		if (!setup) return setup;
	}
	if (CGGroup* pGroup = dynamic_cast<CGGroup*>(&object))
	{
		auto setup = pGroup->SetupGroup(setupData, packageData);
		if (!setup) return setup;
	}
	CGTextField* pText = dynamic_cast<CGTextField*>(&object);
	if (auto* pInput = dynamic_cast<CGTextInput*>(&object))
	{
		auto setup = pInput->SetupInput(setupData, packageData);
		if (!setup) return setup;
	}
	if (CGTree* pTree = dynamic_cast<CGTree*>(&object))
	{
		CScrollPane* const pOriginalScrollPane = pTree->ScrollPane();
		auto setup = pTree->SetupList(setupData, packageData);
		if (!setup) return setup;
		if (pOriginalScrollPane == nullptr && pTree->ScrollPane() != nullptr)
		{
			setup = BuildScrollBars(*pTree, package, stack);
			if (!setup) return setup;
		}
		setup = pTree->SetupTree(setupData, packageData);
		if (!setup) return setup;
		setup = PopulateTree(*pTree, setupData, package, stack);
		if (!setup) return setup;
	}
	else if (CGList* pList = dynamic_cast<CGList*>(&object))
	{
		CScrollPane* const pOriginalScrollPane = pList->ScrollPane();
		auto setup = pList->SetupList(setupData, packageData);
		if (!setup) return setup;
		if (pOriginalScrollPane == nullptr && pList->ScrollPane() != nullptr)
		{
			setup = BuildScrollBars(*pList, package, stack);
			if (!setup) return setup;
		}
		setup = PopulateList(*pList, setupData, package, stack);
		if (!setup) return setup;
	}
	if (pText == nullptr) return Format::TResult<void>::Success();
	Format::CByteBuffer buffer(setupData);
	buffer.SetVersion(packageData.header.version);
	buffer.SetStringTable(&packageData.stringTable);
	auto found = buffer.SeekBlock(0, 5);
	if (!found) return Format::TResult<void>::Failure(found.Error());
	if (!found.Value()) return Format::TResult<void>::Success();
	auto face = buffer.ReadStringRef();
	auto fontSize = buffer.ReadI16();
	auto color = buffer.ReadU32();
	auto horizontalAlign = buffer.ReadU8();
	auto verticalAlign = buffer.ReadU8();
	auto lineSpacing = buffer.ReadI16();
	auto letterSpacing = buffer.ReadI16();
	auto ubbEnabled = buffer.ReadBool();
	auto autoSize = buffer.ReadU8();
	auto underline = buffer.ReadBool();
	auto italic = buffer.ReadBool();
	auto bold = buffer.ReadBool();
	auto singleLine = buffer.ReadBool();
	if (!face || !fontSize || !color || !horizontalAlign || !verticalAlign
		|| !lineSpacing || !letterSpacing || !ubbEnabled || !autoSize
		|| !underline || !italic || !bold || !singleLine)
		return Format::TResult<void>::Failure(ConstructionError(setupData, "text format block is truncated"));
	if (fontSize.Value() <= 0 || horizontalAlign.Value() > 2 || verticalAlign.Value() > 2
		|| autoSize.Value() > 3)
		return Format::TResult<void>::Failure(ConstructionError(setupData, "text format values are invalid"));
	bool hasOutline = false;
	FColor outlineColor;
	float outlineSize = 0.0f;
	auto outline = buffer.ReadBool();
	if (!outline) return Format::TResult<void>::Failure(outline.Error());
	if (outline.Value())
	{
		auto effectColor = buffer.ReadU32();
		auto effectSize = buffer.ReadF32();
		if (!effectColor || !effectSize)
			return Format::TResult<void>::Failure(ConstructionError(setupData, "text outline is truncated"));
		if (effectSize.Value() <= 0.0f)
			return Format::TResult<void>::Failure(ConstructionError(setupData, "text outline size is invalid"));
		hasOutline = true;
		outlineColor = DecodeWireColor(effectColor.Value());
		outlineSize = effectSize.Value();
	}
	bool hasShadow = false;
	FColor shadowColor;
	FVec2 shadowOffset;
	auto shadow = buffer.ReadBool();
	if (!shadow) return Format::TResult<void>::Failure(shadow.Error());
	if (shadow.Value())
	{
		auto effectColor = buffer.ReadU32();
		auto offsetX = buffer.ReadF32();
		auto offsetY = buffer.ReadF32();
		if (!effectColor || !offsetX || !offsetY)
			return Format::TResult<void>::Failure(ConstructionError(setupData, "text shadow is truncated"));
		hasShadow = true;
		shadowColor = DecodeWireColor(effectColor.Value());
		shadowOffset = { offsetX.Value(), offsetY.Value() };
	}
	auto templateVariables = buffer.ReadBool();
	if (!templateVariables) return Format::TResult<void>::Failure(templateVariables.Error());
	const FColor decodedColor = DecodeWireColor(color.Value());
	pText->SetTextFormat(face.TakeValue(), static_cast<float>(fontSize.Value()), decodedColor,
		horizontalAlign.Value(), verticalAlign.Value(), static_cast<float>(letterSpacing.Value()),
		static_cast<float>(lineSpacing.Value()), bold.Value(), italic.Value(), underline.Value(),
		singleLine.Value());
	pText->SetTextEffects(hasOutline, outlineColor, outlineSize,
		hasShadow, shadowColor, shadowOffset);
	if (pText->Type() != EObjectType::RichText) pText->SetUBBEnabled(ubbEnabled.Value());
	pText->SetTemplateVariablesEnabled(templateVariables.Value());
	pText->SetAutoSize(autoSize.Value());
	found = buffer.SeekBlock(0, 6);
	if (!found) return Format::TResult<void>::Failure(found.Error());
	if (found.Value())
	{
		auto text = buffer.ReadStringRef();
		if (!text) return Format::TResult<void>::Failure(text.Error());
		if (!text.Value().empty()) pText->SetText(text.Value().c_str());
	}
	return Format::TResult<void>::Success();
}

bool CObjectFactory::ResolvePackageUrl(const std::string& url, CUIPackage& currentPackage,
	CUIPackage*& outPackage, const Format::FPackageItem*& outItem) const
{
	return CPackageAssetProvider(&m_packages).ResolveUrl(url, currentPackage, outPackage, outItem);
}

Format::TResult<std::unique_ptr<CGObject>> CObjectFactory::CreateFromUrl(
	CUIPackage& currentPackage, const char* packageUrl)
{
	if (packageUrl == nullptr || *packageUrl == '\0')
	{
		return Format::TResult<std::unique_ptr<CGObject>>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::MalformedRecord, 0, "object package URL is empty"));
	}
	CUIPackage* pPackage = nullptr;
	const Format::FPackageItem* pItem = nullptr;
	if (!ResolvePackageUrl(packageUrl, currentPackage, pPackage, pItem)
		|| pPackage == nullptr || pItem == nullptr)
	{
		return Format::TResult<std::unique_ptr<CGObject>>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::MissingReference, 0, "object package URL cannot be resolved"));
	}
	return Create(*pPackage, *pItem);
}

bool CObjectFactory::CanonicalizeUrl(CUIPackage& currentPackage, const char* packageUrl,
	std::string& outCanonicalUrl) const
{
	outCanonicalUrl.clear();
	if (packageUrl == nullptr || *packageUrl == '\0') return false;
	CUIPackage* pPackage = nullptr;
	const Format::FPackageItem* pItem = nullptr;
	if (!ResolvePackageUrl(packageUrl, currentPackage, pPackage, pItem)
		|| pPackage == nullptr || pItem == nullptr)
	{
		return false;
	}
	outCanonicalUrl = "ui://" + pPackage->Id() + pItem->id;
	return true;
}

Format::TResult<void> CObjectFactory::PopulateList(CGList& list,
	const Format::FBufferView& setupData, CUIPackage& package, std::vector<FConstructionKey>& stack)
{
	Format::CByteBuffer buffer(setupData);
	buffer.SetVersion(package.Data().header.version);
	buffer.SetStringTable(&package.Data().stringTable);
	auto found = buffer.SeekBlock(0, 8);
	if (!found) return Format::TResult<void>::Failure(found.Error());
	if (!found.Value()) return Format::TResult<void>::Success();
	auto defaultItem = buffer.ReadStringRef();
	auto itemCount = buffer.ReadI16();
	if (!defaultItem || !itemCount || itemCount.Value() < 0 || itemCount.Value() > 10000)
		return Format::TResult<void>::Failure(ConstructionError(setupData, "list item block is invalid"));
	list.SetDefaultItemUrl(defaultItem.Value());
	for (int32_t itemIndex = 0; itemIndex < itemCount.Value(); ++itemIndex)
	{
		auto recordSize = buffer.ReadU16();
		if (!recordSize || recordSize.Value() > buffer.Remaining())
			return Format::TResult<void>::Failure(ConstructionError(setupData, "list item record exceeds its block"));
		const size_t recordEnd = buffer.Position() + recordSize.Value();
		auto itemUrl = buffer.ReadStringRef();
		if (!itemUrl) return Format::TResult<void>::Failure(itemUrl.Error());
		const std::string& effectiveUrl = itemUrl.Value().empty() ? defaultItem.Value() : itemUrl.Value();
		CUIPackage* pSourcePackage = nullptr;
		const Format::FPackageItem* pSourceItem = nullptr;
		if (!effectiveUrl.empty() && ResolvePackageUrl(effectiveUrl, package, pSourcePackage, pSourceItem))
		{
			auto itemResult = CreateItem(*pSourcePackage, *pSourceItem, stack);
			if (!itemResult) return Format::TResult<void>::Failure(itemResult.Error());
			std::unique_ptr<CGObject> object = itemResult.TakeValue();
			auto text = buffer.ReadStringRef();
			auto selectedText = buffer.ReadStringRef();
			auto icon = buffer.ReadStringRef();
			auto selectedIcon = buffer.ReadStringRef();
			auto name = buffer.ReadStringRef();
			if (!text || !selectedText || !icon || !selectedIcon || !name)
				return Format::TResult<void>::Failure(ConstructionError(setupData, "list item properties are truncated"));
			if (!text.Value().empty()) object->SetText(text.Value().c_str());
			if (!icon.Value().empty()) object->SetIcon(icon.Value().c_str());
			if (auto* pButton = dynamic_cast<CGButton*>(object.get()))
			{
				if (!selectedText.Value().empty()) pButton->SetSelectedText(selectedText.Value().c_str());
				if (!selectedIcon.Value().empty()) pButton->SetSelectedIcon(selectedIcon.Value().c_str());
			}
			if (!name.Value().empty()) object->SetName(name.TakeValue());
			if (CGComponent* pComponent = dynamic_cast<CGComponent*>(object.get()))
			{
				auto controllerCount = buffer.ReadI16();
				if (!controllerCount || controllerCount.Value() < 0 || controllerCount.Value() > 1024)
					return Format::TResult<void>::Failure(ConstructionError(setupData, "list item controller count is invalid"));
				for (int32_t controllerIndex = 0; controllerIndex < controllerCount.Value(); ++controllerIndex)
				{
					auto controllerName = buffer.ReadStringRef(); auto pageId = buffer.ReadStringRef();
					if (!controllerName || !pageId)
						return Format::TResult<void>::Failure(ConstructionError(setupData, "list item controller state is truncated"));
					CController* pController = pComponent->FindController(controllerName.Value().c_str());
					if (pController != nullptr) pController->SetSelectedPageId(pageId.Value().c_str(), false);
				}
				if (package.Data().header.version >= 2)
				{
					auto propertyCount = buffer.ReadI16();
					if (!propertyCount || propertyCount.Value() < 0 || propertyCount.Value() > 4096)
						return Format::TResult<void>::Failure(ConstructionError(setupData, "list item property count is invalid"));
					for (int32_t propertyIndex = 0; propertyIndex < propertyCount.Value(); ++propertyIndex)
					{
						auto target = buffer.ReadStringRef(); auto property = buffer.ReadI16(); auto value = buffer.ReadStringRef();
						if (!target || !property || !value)
							return Format::TResult<void>::Failure(ConstructionError(setupData, "list item property is truncated"));
						CGObject* pTarget = target.Value().empty() ? pComponent
							: pComponent->FindChildByName(target.Value().c_str());
						if (pTarget != nullptr)
						{
							auto applied = ApplyObjectProperty(*pTarget, property.Value(), value.Value(),
								buffer.AbsoluteOffset());
							if (!applied) return applied;
						}
					}
				}
			}
			if (!list.AddChild(std::move(object)))
				return Format::TResult<void>::Failure(ConstructionError(setupData, "list item could not be attached"));
		}
		auto positioned = buffer.SetPosition(recordEnd);
		if (!positioned) return positioned;
	}
	list.LayoutItems();
	return Format::TResult<void>::Success();
}

Format::TResult<void> CObjectFactory::PopulateTree(CGTree& tree,
	const Format::FBufferView& setupData, CUIPackage& package, std::vector<FConstructionKey>& stack)
{
	Format::CByteBuffer buffer(setupData);
	buffer.SetVersion(package.Data().header.version);
	buffer.SetStringTable(&package.Data().stringTable);
	auto found = buffer.SeekBlock(0, 8);
	if (!found) return Format::TResult<void>::Failure(found.Error());
	if (!found.Value()) return Format::TResult<void>::Success();
	auto defaultItem = buffer.ReadStringRef();
	auto itemCount = buffer.ReadI16();
	if (!defaultItem || !itemCount || itemCount.Value() < 0 || itemCount.Value() > 10000)
		return Format::TResult<void>::Failure(ConstructionError(setupData, "tree item block is invalid"));
	tree.SetDefaultItemUrl(defaultItem.Value());
	std::vector<CGTreeNode*> lastAtLevel;
	for (int32_t itemIndex = 0; itemIndex < itemCount.Value(); ++itemIndex)
	{
		auto recordSize = buffer.ReadU16();
		if (!recordSize || recordSize.Value() > buffer.Remaining())
			return Format::TResult<void>::Failure(ConstructionError(setupData, "tree item record exceeds its block"));
		const size_t recordEnd = buffer.Position() + recordSize.Value();
		auto itemUrl = buffer.ReadStringRef();
		auto folder = buffer.ReadBool();
		auto level = buffer.ReadU8();
		if (!itemUrl || !folder || !level || level.Value() > 127)
			return Format::TResult<void>::Failure(ConstructionError(setupData, "tree item header is invalid"));
		const std::string effectiveUrl = itemUrl.Value().empty() ? defaultItem.Value() : itemUrl.Value();
		CUIPackage* pSourcePackage = nullptr;
		const Format::FPackageItem* pSourceItem = nullptr;
		if (effectiveUrl.empty() || !ResolvePackageUrl(effectiveUrl, package, pSourcePackage, pSourceItem))
		{
			auto seek = buffer.SetPosition(recordEnd);
			if (!seek) return seek;
			continue;
		}
		auto itemResult = CreateItem(*pSourcePackage, *pSourceItem, stack);
		if (!itemResult) return Format::TResult<void>::Failure(itemResult.Error());
		std::unique_ptr<CGObject> cell = itemResult.TakeValue();
		auto text = buffer.ReadStringRef();
		auto selectedText = buffer.ReadStringRef();
		auto icon = buffer.ReadStringRef();
		auto selectedIcon = buffer.ReadStringRef();
		auto name = buffer.ReadStringRef();
		if (!text || !selectedText || !icon || !selectedIcon || !name)
			return Format::TResult<void>::Failure(ConstructionError(setupData, "tree item properties are truncated"));
		if (!text.Value().empty()) cell->SetText(text.Value().c_str());
		if (!icon.Value().empty()) cell->SetIcon(icon.Value().c_str());
		if (auto* pButton = dynamic_cast<CGButton*>(cell.get()))
		{
			if (!selectedText.Value().empty()) pButton->SetSelectedText(selectedText.Value().c_str());
			if (!selectedIcon.Value().empty()) pButton->SetSelectedIcon(selectedIcon.Value().c_str());
		}
		if (!name.Value().empty()) cell->SetName(name.TakeValue());
		if (CGComponent* pComponent = dynamic_cast<CGComponent*>(cell.get()))
		{
			auto controllerCount = buffer.ReadI16();
			if (!controllerCount || controllerCount.Value() < 0 || controllerCount.Value() > 1024)
				return Format::TResult<void>::Failure(ConstructionError(setupData, "tree item controller count is invalid"));
			for (int32_t index = 0; index < controllerCount.Value(); ++index)
			{
				auto controllerName = buffer.ReadStringRef();
				auto pageId = buffer.ReadStringRef();
				if (!controllerName || !pageId)
					return Format::TResult<void>::Failure(ConstructionError(setupData, "tree item controller state is truncated"));
				if (CController* pController = pComponent->FindController(controllerName.Value().c_str()))
					pController->SetSelectedPageId(pageId.Value().c_str(), false);
			}
			if (package.Data().header.version >= 2)
			{
				auto propertyCount = buffer.ReadI16();
				if (!propertyCount || propertyCount.Value() < 0 || propertyCount.Value() > 4096)
					return Format::TResult<void>::Failure(ConstructionError(setupData, "tree item property count is invalid"));
				for (int32_t index = 0; index < propertyCount.Value(); ++index)
				{
					auto target = buffer.ReadStringRef();
					auto property = buffer.ReadI16();
					auto value = buffer.ReadStringRef();
					if (!target || !property || !value)
						return Format::TResult<void>::Failure(ConstructionError(setupData, "tree item property is truncated"));
					CGObject* pTarget = target.Value().empty() ? pComponent
						: pComponent->FindChildByName(target.Value().c_str());
					if (pTarget != nullptr)
					{
						auto applied = ApplyObjectProperty(*pTarget, property.Value(), value.Value(),
							buffer.AbsoluteOffset());
						if (!applied) return applied;
					}
				}
			}
		}
		CGTreeNode* pParent = &tree.RootNode();
		if (level.Value() > 0)
		{
			const size_t parentLevel = static_cast<size_t>(level.Value() - 1);
			if (parentLevel >= lastAtLevel.size() || lastAtLevel[parentLevel] == nullptr
				|| !lastAtLevel[parentLevel]->IsFolder())
				return Format::TResult<void>::Failure(ConstructionError(setupData, "tree item level has no folder parent"));
			pParent = lastAtLevel[parentLevel];
		}
		auto node = std::make_unique<CGTreeNode>(folder.Value(), effectiveUrl);
		node->SetExpanded(folder.Value());
		CGTreeNode* pNode = tree.AddNode(*pParent, std::move(node), std::move(cell));
		if (pNode == nullptr)
			return Format::TResult<void>::Failure(ConstructionError(setupData, "tree node could not be attached"));
		if (lastAtLevel.size() <= level.Value()) lastAtLevel.resize(level.Value() + 1, nullptr);
		lastAtLevel[level.Value()] = pNode;
		for (size_t deeper = static_cast<size_t>(level.Value()) + 1; deeper < lastAtLevel.size(); ++deeper)
			lastAtLevel[deeper] = nullptr;
		auto seek = buffer.SetPosition(recordEnd);
		if (!seek) return seek;
	}
	tree.RefreshTree();
	return Format::TResult<void>::Success();
}

void CObjectFactory::InitializeImage(CGImage& image, const CUIPackage& package, const Format::FPackageItem& item)
{
	std::string texturePath;
	InitializeImageRegion(*image.ImageNode(), package, item, texturePath);
	if (!texturePath.empty()) image.SetTexturePath(texturePath.c_str());
}

void CObjectFactory::InitializeImageRegion(CImageNode& imageNode, const CUIPackage& package,
	const Format::FPackageItem& item, std::string& outTexturePath) const
{
	FTextureRegion region;
	region.originalSize = { static_cast<float>(item.width), static_cast<float>(item.height) };
	region.packedSize = region.originalSize;
	region.hasScale9Grid = item.hasScale9Grid;
	region.scale9Grid = { static_cast<float>(item.scale9Grid.x), static_cast<float>(item.scale9Grid.y),
		static_cast<float>(item.scale9Grid.width), static_cast<float>(item.scale9Grid.height) };
	region.tiled = item.scaleByTile;
	const Format::FAtlasSprite* pSprite = nullptr;
	const Format::FPackageItem* pAtlas = nullptr;
	if (CPackageAssetProvider(&m_packages).ResolveAtlas(package, item, pSprite, pAtlas, outTexturePath))
	{
		const Format::FAtlasSprite& sprite = *pSprite;
		region.rotated = sprite.rotated;
		region.offset = { static_cast<float>(sprite.offset.x), static_cast<float>(sprite.offset.y) };
		region.originalSize = { static_cast<float>(sprite.originalSize.width), static_cast<float>(sprite.originalSize.height) };
		region.packedSize = { static_cast<float>(sprite.rect.width), static_cast<float>(sprite.rect.height) };
		region.trimmed = sprite.offset.x != 0 || sprite.offset.y != 0
			|| sprite.originalSize.width != sprite.rect.width || sprite.originalSize.height != sprite.rect.height;
		if (pAtlas != nullptr && pAtlas->width > 0 && pAtlas->height > 0)
		{
			region.uv = CPackageAssetProvider::CalculateAtlasUv(sprite, *pAtlas);
		}
	}
	imageNode.SetTextureRegion(region);
}

Format::TResult<void> CObjectFactory::InitializeLoader(CGLoader& loader)
{
	return loader.RefreshContent();
}

EObjectType CObjectFactory::ToRuntimeType(Format::EWireObjectType type)
{
	return ToRuntimeType(static_cast<uint8_t>(type));
}

EObjectType CObjectFactory::ToRuntimeType(uint8_t type)
{
	switch (static_cast<Format::EWireObjectType>(type))
	{
	case Format::EWireObjectType::Image: return EObjectType::Image;
	case Format::EWireObjectType::MovieClip: return EObjectType::MovieClip;
	case Format::EWireObjectType::Graph: return EObjectType::Graph;
	case Format::EWireObjectType::Loader: return EObjectType::Loader;
	case Format::EWireObjectType::Group: return EObjectType::Group;
	case Format::EWireObjectType::Text: return EObjectType::Text;
	case Format::EWireObjectType::RichText: return EObjectType::RichText;
	case Format::EWireObjectType::InputText: return EObjectType::InputText;
	case Format::EWireObjectType::Component: return EObjectType::Component;
	case Format::EWireObjectType::List: return EObjectType::List;
	case Format::EWireObjectType::Label: return EObjectType::Label;
	case Format::EWireObjectType::Button: return EObjectType::Button;
	case Format::EWireObjectType::ComboBox: return EObjectType::ComboBox;
	case Format::EWireObjectType::ProgressBar: return EObjectType::ProgressBar;
	case Format::EWireObjectType::Slider: return EObjectType::Slider;
	case Format::EWireObjectType::ScrollBar: return EObjectType::ScrollBar;
	case Format::EWireObjectType::Tree: return EObjectType::Tree;
	case Format::EWireObjectType::Loader3D: return EObjectType::Loader3D;
	default: return EObjectType::Unknown;
	}
}
}
