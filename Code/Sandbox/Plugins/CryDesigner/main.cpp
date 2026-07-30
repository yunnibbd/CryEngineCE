// Copyright 2014-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include <CryCore/Platform/platform_impl.inl>
#include "IPlugin.h"
#include "Objects/DesignerObject.h"
#include "Objects/AreaSolidObject.h"
#include "Objects/ClipVolumeObject.h"
#include "Tools/AreaSolidTool.h"
#include "DesignerEditor.h"
#include "Tools/ClipVolumeTool.h"
#include "Util/Converter.h"
#include "Util/Exporter.h"
#include <IEditorMfcFree.h>
#include <Util/PakFile.h>
#include "Util/BoostPythonHelpers.h"
#include "Core/Helper.h"
#include "UVMappingEditor/UVMappingEditor.h"
#include <CrySerialization/Enum.h>
#include "QtViewPane.h"
#include "UIs/DesignerDockable.h"

DECLARE_PYTHON_MODULE(designer);
DECLARE_PYTHON_MODULE(uvmapping);

using namespace Designer;

namespace Designer
{
namespace UVMapping
{
REGISTER_VIEWPANE_FACTORY_AND_MENU(UVMappingEditor, "UV Mapping", "Designer Tool", true, "Designer Tool")
REGISTER_VIEWPANE_FACTORY_AND_MENU(DesignerDockable, "Modeling", "Designer Tool", true, "Designer Tool")
}
}

class EditorDesigner : public IPlugin, public IAutoEditorNotifyListener
{
public:

	int32       GetPluginVersion() override { return 1; }
	const char* GetPluginName() override    { return "CryDesigner"; }
	const char* GetPluginDescription() override { return "Cryengine modeling and UV mapping tool"; }

	void        OnEditorNotifyEvent(EEditorNotifyEvent aEventId) override
	{
		// Notify the session and tool
		DesignerSession::GetInstance()->OnEditorNotifyEvent(aEventId);
		if (GetDesigner())
			GetDesigner()->OnEditorNotifyEvent(aEventId);

		switch (aEventId)
		{
		case eNotify_OnBeginExportToGame:
		case eNotify_OnBeginSceneSave:
			{
				DesignerSession::GetInstance()->EndSession();
				RemoveAllEmptyDesignerObjects();
			}
			break;

		case eNotify_OnExportBrushes:
			{
				string levelPakPath;
				CPakFile* pLevelPak = nullptr;
				if (EditorMfcFree::TryGetCurrentGameExportContext(levelPakPath, pLevelPak))
				{
					Exporter designerExporter;
					string path = PathUtil::RemoveSlash(PathUtil::GetPathWithoutFilename(levelPakPath)).c_str();
					designerExporter.ExportBrushes(path, *pLevelPak);
				}
			}
			break;
		}
	}
};


REGISTER_PLUGIN(EditorDesigner);
