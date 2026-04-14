#pragma once

#include "Runtime/Assets/UIPageRepository.h"
#include "Runtime/Assets/UIPresenterRegistry.h"
#include "Runtime/Assets/UIPageBuilder.h"
#include "Runtime/Assets/UIPageInstance.h"
#include "Runtime/Assets/UIStaticPageAssetSource.h"
#include "Runtime/Assets/UIExternalPageAssetSource.h"

#include "Runtime/Assets/PauseMenuPresenter.h"
#include "Runtime/Assets/QuestPanelPresenter.h"

#include <memory>
#include <string>
#include <utility>

namespace CryUI
{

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

	void RegisterExternalPageFile(const std::string& pageId, const std::string& filePath)
	{
		m_externalAssetSource.RegisterPageFile(pageId, filePath);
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
		FUIExternalPageDesc desc;
		std::string presenterKey = pageId;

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

	std::string GetPageType(const std::string& pageId) const
	{
		FUIExternalPageDesc desc;
		if (m_externalAssetSource.GetPageDesc(pageId, desc))
		{
			return desc.pageType;
		}

		return std::string();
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