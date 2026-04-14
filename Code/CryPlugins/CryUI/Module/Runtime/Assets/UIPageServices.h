#pragma once

#include "Runtime/Assets/UIPageRepository.h"
#include "Runtime/Assets/UIPresenterRegistry.h"
#include "Runtime/Assets/UIPageBuilder.h"
#include "Runtime/Assets/UIPageInstance.h"

namespace CryUI
{

class CUIPageServices
{
public:
	using FAssetFactory = CUIPageAssetRepository::FAssetFactory;
	using FPresenterFactory = CUIPresenterRegistry::FPresenterFactory;

	void RegisterAssetFactory(const std::string& pageId, FAssetFactory factory)
	{
		m_assetRepository.RegisterFactory(pageId, std::move(factory));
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

private:
	CUIPageAssetRepository m_assetRepository;
	CUIPresenterRegistry m_presenterRegistry;
	CUIPageBuilder m_pageBuilder;
};

}