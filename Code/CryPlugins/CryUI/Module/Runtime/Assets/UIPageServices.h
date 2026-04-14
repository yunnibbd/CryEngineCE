#pragma once

#include "Runtime/Assets/UIPageRepository.h"
#include "Runtime/Assets/UIPresenterRegistry.h"
#include "Runtime/Assets/UIPageBuilder.h"
#include "Runtime/Assets/UIPageInstance.h"
#include "Runtime/Assets/UIStaticPageAssetSource.h"
#include "Runtime/Assets/UIExternalPageAssetSource.h"

#include "Runtime/Assets/PauseMenuPresenter.h"
#include "Runtime/Assets/QuestPanelAsset.h"
#include "Runtime/Assets/QuestPanelPresenter.h"

#include <memory>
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

	void RegisterPresenterFactory(const std::string& pageId, FPresenterFactory factory)
	{
		m_presenterRegistry.RegisterFactory(pageId, std::move(factory));
	}

	bool BuildPageInstance(const std::string& pageId, CUIPageInstance& outInstance)
	{
		return outInstance.Build(
			pageId,
			m_assetRepository,
			m_presenterRegistry,
			m_pageBuilder);
	}

	// 只注册 presenter，不再注册 PauseMenu 的静态页面资产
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

	// 当前还没完全外部化的页面，暂时保留静态资产
	void RegisterBuiltinAssets()
	{
		RegisterAssetFactory("QuestPanel", []()
			{
				return CreateQuestPanelAsset();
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