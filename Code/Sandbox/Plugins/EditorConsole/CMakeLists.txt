start_sources()
sources_platform(ALL)
add_sources("EditorConsole_uber.cpp"
	SOURCE_GROUP "Code"
		"AutoCompletePopup.h"
		"AutoCompletePopup.cpp"
		"ConsolePlugin.h"
		"ConsolePlugin.cpp"
		"ConsoleWindow.h"
		"ConsoleWindow.cpp"
		"CVarWindow.h"
		"CVarWindow.cpp"
		"EngineListener.h"
		"EngineListener.cpp"
		"Messages.h"
		"StdAfx.cpp"
		"StdAfx.h"
		"TabLineEdit.h"
		"TabLineEdit.cpp"
	SOURCE_GROUP "Resources"
		"Resources.qrc"
		"float.png"
		"function.png"
		"int.png"
		"string.png"
)

end_sources()

CryEditorPlugin(EditorConsole PCH "StdAfx.cpp" SOLUTION_FOLDER "Sandbox/Plugins" MFC_FREE)

# _SILENCE_CXX17_ITERATOR_BASE_CLASS_DEPRECATION_WARNING define is needed as this module makes use of boost and as of version 1.68.0 this warning still appears.
target_compile_definitions( ${THIS_PROJECT} PRIVATE
	-D_SILENCE_CXX17_ITERATOR_BASE_CLASS_DEPRECATION_WARNING
)
