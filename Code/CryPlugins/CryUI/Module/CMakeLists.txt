if (WINDOWS AND OPTION_ENGINE AND NOT OPTION_DEDICATED_SERVER)
	option(PLUGIN_CryUI "Enable CryUI plug-in for gui" ON)
else()
	option(PLUGIN_CryUI "Enable CryUI plug-in for gui" OFF)
endif()
	
if (NOT PLUGIN_CryUI)
	return()
endif()

start_sources()

sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Interface"
		"../Interface/ICryUIPlugin.h"
		"../Interface/ICryUISystem.h"
    SOURCE_GROUP "Root"
		"CryUIPlugin.cpp"
		"CryUIPlugin.h"
		"StdAfx.cpp"
		"StdAfx.h"
		"CryUISystem.cpp"
		"CryUISystem.h"
	SOURCE_GROUP "Runtime"
		"Runtime/ScreenLayoutManager.h"
		"Runtime/CCryUIRuntime.h"
		"Runtime/CCryUIRuntime.cpp"
		"Runtime/UIEventBus.h"
		"Runtime/UIActionMap.h"
	SOURCE_GROUP "Runtime/Pages"
		"Runtime/Pages/SHUDPage.h"
		"Runtime/Pages/SPauseMenuPage.h"
		"Runtime/Pages/SMenuPageBase.h"
	SOURCE_GROUP "Runtime/Assets"
		"Runtime/Assets/IUIPagePresenter.h"
		"Runtime/Assets/UIBuiltPage.h"
		"Runtime/Assets/UIPageAsset.h"
		"Runtime/Assets/UIPageBuilder.h"
		"Runtime/Assets/UIPageBuilder.cpp"
		"Runtime/Assets/PauseMenuPresenter.h"
		"Runtime/Assets/PauseMenuAsset.h"
		"Runtime/Assets/QuestPanelAsset.h"
		"Runtime/Assets/QuestPanelPresenter.h"
		"Runtime/Assets/UIPageRepository.h"
		"Runtime/Assets/UIPresenterRegistry.h"
		"Runtime/Assets/UIPageInstance.h"
		"Runtime/Assets/UIPageInstance.cpp"
		"Runtime/Assets/UIPageServices.h"
		"Runtime/Assets/UIPageContext.h"
		"Runtime/Assets/QuestPanelContract.h"
		"Runtime/Assets/PauseMenuContract.h"
		"Runtime/Assets/IUIPageAssetSource.h"
		"Runtime/Assets/UIStaticPageAssetSource.h"
		"Runtime/Assets/UIExternalPageAssetSource.h"
		"Runtime/Assets/UIExternalPageAssetSource.cpp"
	SOURCE_GROUP "Core"
		"Core/UIDrawElement.h"
		"Core/UIDrawList.h"
		"Core/UIEvents.h"
		"Core/UIGeometry.h"
		"Core/UIReply.h"
		"Core/UITypes.h"
		"Core/UIStyle.h"
	SOURCE_GROUP "Framework"
		"Framework/SCompoundWidget.h"
		"Framework/SLeafWidget.h"
		"Framework/SPanel.h"
		"Framework/SWidget.h"
		"Framework/UIApplication.h"
		"Framework/UIWindow.h"
		"Framework/UIWindow.cpp"
	SOURCE_GROUP "Input"
		"Input/UIInputRouter.h"
	SOURCE_GROUP "Rendering"
		"Rendering/IUIRenderer.h"
		"Rendering/CrySimpleUIRenderer.h"
		"Rendering/CrySimpleUIRenderer.cpp"
		"Rendering/UIFontService.h"
		"Rendering/UIFontService.cpp"
		"Rendering/CryUIRenderer2D.h"
		"Rendering/CryUIRenderer2D.cpp"
		"Rendering/UIFontDebugFT.h"
		"Rendering/UIFontDebugFT.cpp"
	SOURCE_GROUP "Widgets"
		"Widgets/SImage.h"
		"Widgets/SBorder.h"
		"Widgets/SButton.h"
		"Widgets/SSlider.h"
		"Widgets/SCanvas.h"
		"Widgets/STabBar.h"
		"Widgets/SDialog.h"
		"Widgets/SListView.h"
		"Widgets/STreeView.h"
		"Widgets/SSplitter.h"
		"Widgets/SCheckBox.h"
		"Widgets/STabButton.h"
		"Widgets/SScrollBox.h"
		"Widgets/STextBlock.h"
		"Widgets/SPopupLayer.h"
		"Widgets/SProgressBar.h"
		"Widgets/SVerticalBox.h"
		"Widgets/SEditableText.h"
		"Widgets/SHorizontalBox.h"
		"Widgets/SPropertyInspector.h"
)

end_sources()

CryEngineModule(CryUI FORCE_SHARED PCH "StdAfx.cpp" SOLUTION_FOLDER "CryPlugins")

target_link_libraries(${THIS_PROJECT} PRIVATE freetype)

target_include_directories(${THIS_PROJECT} 
	PRIVATE 
		"${CRYENGINE_DIR}/Code/CryEngine/CryCommon"
		"${CRYENGINE_DIR}/Code/CryEngine/CryAction"
		"${CRYENGINE_DIR}/Code/CryEngine/CrySystem"
		"${CRYENGINE_DIR}/Code/CryEngine/CrySchematyc/Core/Interface"
	PUBLIC
		../Interface
)
