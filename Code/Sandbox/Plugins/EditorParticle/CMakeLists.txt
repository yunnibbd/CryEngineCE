start_sources()
sources_platform(ALL)
add_sources("NoUberFile"
	SOURCE_GROUP "Plugin"
		"main.cpp"
		"StdAfx.cpp"
		"StdAfx.h"
)

add_sources("Uber_ParticleLibrary.cpp"
	SOURCE_GROUP "Editor"
		"MainEditorWindow.h"
		"MainEditorWindow.cpp"
		"ParticleAssetType.h"
		"ParticleAssetType.cpp"
		"Undo.h"
		"Undo.cpp"
		"EntityObjectWithParticleComponent.cpp"
		"EntityObjectWithParticleComponent.h"
	SOURCE_GROUP "Models"
		"Models/ClipboardItems.h"
		"Models/ClipboardItems.cpp"
		"Models/EffectAssetModel.h"
		"Models/EffectAssetModel.cpp"
		"Models/ParticleGraphItems.h"
		"Models/ParticleGraphItems.cpp"
		"Models/ParticleGraphModel.h"
		"Models/ParticleGraphModel.cpp"
		"Models/ParticleNodeTreeModel.h"
		"Models/ParticleNodeTreeModel.cpp"
	SOURCE_GROUP "Widgets"
		"Widgets/AsyncNodeGraphView.h"
		"Widgets/AsyncNodeGraphView.cpp"
		"Widgets/ViewWidget.h"
		"Widgets/ViewWidget.cpp"
		"Widgets/EffectViewWidget.h"
		"Widgets/EffectViewWidget.cpp"
		"Widgets/EffectPanel.h"
		"Widgets/EffectPanel.cpp"
	SOURCE_GROUP "Widgets\\\\View"
		"Widgets/FeatureGridNodeContentWidget.h"
		"Widgets/FeatureGridNodeContentWidget.cpp"
		"Widgets/NodeIcons.h"
		"Widgets/NodeIcons.cpp"
)

end_sources()

CryEditorPlugin(EditorParticle PCH "StdAfx.cpp" SOLUTION_FOLDER "Sandbox/Plugins" DISABLE_MFC)

target_include_directories(${THIS_PROJECT} PRIVATE ../../EditorQt)
target_include_directories(${THIS_PROJECT} PRIVATE ../../EditorQt/Include)

target_link_libraries(${THIS_PROJECT} PRIVATE Sandbox)

