#pragma once

#include "Runtime/Assets/UIPageRepository.h"
#include "Runtime/Assets/UIPresenterRegistry.h"
#include "Runtime/Assets/UIPageBuilder.h"
#include "Runtime/Assets/UIPageInstance.h"
#include "Runtime/Assets/UIStaticPageAssetSource.h"
#include "Runtime/Assets/UIExternalPageAssetSource.h"

#include "Runtime/Assets/PauseMenuPresenter.h"
#include "Runtime/Assets/QuestPanelPresenter.h"

#include "Widgets/SDialog.h"

#include <memory>
#include <string>
#include <utility>

namespace CryUI
{

enum class EUIPageHostType
{
	Unknown,
	Dialog,
	HudPanel,
	Popup,
	FullScreen
};

class CUIPageServices
{
public:
	using FAssetFactory = CUIStaticPageAssetSource::FAssetFactory;
	using FPresenterFactory = CUIPresenterRegistry::FPresenterFactory;

	CUIPageServices()
	{
		m_assetRepository.AddSource(&m_staticAssetSource);
		m_assetRepository.AddSource(&m_externalAssetSource);
	}

	void AddAssetSource(const IUIPageAssetSource* source)
	{
		m_assetRepository.AddSource(source);
	}

	void RegisterAssetFactory(const std::string& pageId, FAssetFactory factory)
	{
		m_staticAssetSource.RegisterFactory(pageId, std::move(factory));
	}

	void RegisterExternalPageFile(
		const std::string& pageId,
		const std::string& filePath,
		const std::string& presenterId = std::string(),
		const std::string& pageType = std::string())
	{
		m_externalAssetSource.RegisterPageFile(pageId, filePath, presenterId, pageType);
	}

	bool LoadExternalPageManifest(const std::string& manifestPath, const std::string& assetRoot)
	{
		return m_externalAssetSource.LoadManifest(manifestPath, assetRoot);
	}

	void RegisterPresenterFactory(const std::string& presenterId, FPresenterFactory factory)
	{
		m_presenterRegistry.RegisterFactory(presenterId, std::move(factory));
	}

	bool BuildPageInstance(const std::string& pageId, CUIPageInstance& outInstance)
	{
		std::string presenterKey = pageId;

		FUIExternalPageDesc desc;
		if (m_externalAssetSource.GetPageDesc(pageId, desc) && !desc.presenterId.empty())
		{
			presenterKey = desc.presenterId;
		}

		return outInstance.Build(
			pageId,
			presenterKey,
			m_assetRepository,
			m_presenterRegistry,
			m_pageBuilder);
	}

	static EUIPageHostType ParsePageHostType(const std::string& pageType)
	{
		if (pageType == "Dialog")     return EUIPageHostType::Dialog;
		if (pageType == "HudPanel")   return EUIPageHostType::HudPanel;
		if (pageType == "Popup")      return EUIPageHostType::Popup;
		if (pageType == "FullScreen") return EUIPageHostType::FullScreen;

		return EUIPageHostType::Unknown;
	}

	EUIPageHostType GetPageHostType(const std::string& pageId) const
	{
		FUIExternalPageDesc desc;
		if (!m_externalAssetSource.GetPageDesc(pageId, desc))
		{
			return EUIPageHostType::Unknown;
		}

		return ParsePageHostType(desc.pageType);
	}

	bool CanEmbedInHud(const std::string& pageId) const
	{
		const EUIPageHostType hostType = GetPageHostType(pageId);
		return hostType == EUIPageHostType::HudPanel || hostType == EUIPageHostType::Unknown;
	}

	void ApplyDialogHostMeta(const FUIPageAsset& asset, const TSharedPtr<SDialog>& dialog) const
	{
		if (!dialog)
		{
			return;
		}

		const FUIDialogHostMeta& meta = asset.host.dialog;

		dialog->SetTitle(meta.title.empty() ? asset.pageId : meta.title);
		dialog->SetDesiredSize(meta.size);
		dialog->SetShowTitle(meta.showTitle);
		dialog->SetPadding(meta.padding);
		dialog->SetTitlePadding(meta.titlePadding);
	}

	bool BuildDialogHost(
		const std::string& pageId,
		CUIPageInstance& outInstance,
		TSharedPtr<SDialog>& outDialog)
	{
		outDialog.reset();

		if (!BuildPageInstance(pageId, outInstance))
		{
			return false;
		}

		const EUIPageHostType hostType = GetPageHostType(pageId);
		if (hostType != EUIPageHostType::Dialog && hostType != EUIPageHostType::Unknown)
		{
			outInstance.Reset();
			return false;
		}

		outDialog = MakeShared<SDialog>();
		ApplyDialogHostMeta(outInstance.GetAsset(), outDialog);
		outDialog->SetContent(outInstance.GetRootWidget());
		return outDialog != nullptr;
	}

	std::string GetPresenterIdForPage(const std::string& pageId) const
	{
		FUIExternalPageDesc desc;
		if (m_externalAssetSource.GetPageDesc(pageId, desc) && !desc.presenterId.empty())
		{
			return desc.presenterId;
		}

		return pageId;
	}

	void RegisterDefaultPresenters()
	{
		RegisterPresenterFactory("PauseMenu", []()
			{
				return std::unique_ptr<IUIPagePresenter>(new CPauseMenuPresenter());
			});

		RegisterPresenterFactory("QuestPanel", []()
			{
				return std::unique_ptr<IUIPagePresenter>(new CQuestPanelPresenter());
			});
	}

	CUIPageAssetRepository& GetAssetRepository()
	{
		return m_assetRepository;
	}

	const CUIPageAssetRepository& GetAssetRepository() const
	{
		return m_assetRepository;
	}

	CUIPresenterRegistry& GetPresenterRegistry()
	{
		return m_presenterRegistry;
	}

	const CUIPresenterRegistry& GetPresenterRegistry() const
	{
		return m_presenterRegistry;
	}

	CUIPageBuilder& GetPageBuilder()
	{
		return m_pageBuilder;
	}

	const CUIPageBuilder& GetPageBuilder() const
	{
		return m_pageBuilder;
	}

	CUIStaticPageAssetSource& GetStaticAssetSource()
	{
		return m_staticAssetSource;
	}

	const CUIStaticPageAssetSource& GetStaticAssetSource() const
	{
		return m_staticAssetSource;
	}

	CUIExternalPageAssetSource& GetExternalAssetSource()
	{
		return m_externalAssetSource;
	}

	const CUIExternalPageAssetSource& GetExternalAssetSource() const
	{
		return m_externalAssetSource;
	}

private:
	CUIStaticPageAssetSource m_staticAssetSource;
	CUIExternalPageAssetSource m_externalAssetSource;
	CUIPageAssetRepository m_assetRepository;
	CUIPresenterRegistry m_presenterRegistry;
	CUIPageBuilder m_pageBuilder;
};

}