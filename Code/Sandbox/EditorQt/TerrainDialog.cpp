// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "TerrainDialog.h"

#include "Export/ExportManager.h"
#include "Objects/SelectionGroup.h"
#include "Terrain/Dialogs/ResizeTerrainTextureDialog.h"
#include "Terrain/Dialogs/ResizeTerrainDialog.h"
#include "Terrain/GenerationParam.h"
#include "Terrain/Heightmap.h"
#include "Terrain/TerrainManager.h"
#include "Terrain/Noise.h"
#include "CryEditDoc.h"
#include "GameEngine.h"
#include "GameExporter.h"
#include "LogFile.h"
#include "TerrainLighting.h"
#include "TerrainTextureExport.h"

#include <Util/ImageUtil.h>

#include <Controls/QuestionDialog.h>
#include <Dialogs/QNumericBoxDialog.h>
#include <FileDialogs/SystemFileDialog.h>
#include <IObjectManager.h>
#include <LevelEditor/LevelEditorSharedState.h>
#include <Objects/ObjectLoader.h>
#include <Preferences/GeneralPreferences.h>

#include <CrySandbox/ScopedVariableSetter.h>
#include <CrySystem/IProjectManager.h>
#include <QApplication>
#include <QDir>

CTerrainDialog::CTerrainDialog()
{
	// We don't have valid recent terrain generation parameters yet
	m_sLastParam = new SNoiseParams;
	m_sLastParam->bValid = false;

	m_pHeightmap = GetIEditorImpl()->GetHeightmap();
	if (m_pHeightmap)
		m_pHeightmap->signalWaterLevelChanged.Connect(this, &CTerrainDialog::InvalidateTerrain);

	GetIEditorImpl()->RegisterNotifyListener(this);
}

CTerrainDialog::~CTerrainDialog()
{
	if (m_pHeightmap)
		m_pHeightmap->signalWaterLevelChanged.DisconnectObject(this);

	GetIEditorImpl()->UnregisterNotifyListener(this);
	GetIEditorImpl()->GetLevelEditorSharedState()->SetEditTool(nullptr);
	delete m_sLastParam;
}

void CTerrainDialog::OnTerrainLoad()
{
	////////////////////////////////////////////////////////////////////////
	// Load a heightmap from a file
	////////////////////////////////////////////////////////////////////////
	const QDir dir = QDir::cleanPath(gEnv->pSystem->GetIProjectManager()->GetCurrentAssetDirectoryAbsolute());
	CSystemFileDialog::RunParams runParams;
	runParams.initialDir = dir.absolutePath();
	runParams.title = QObject::tr("Import Heightmap");
	runParams.extensionFilters << CExtensionFilter(QObject::tr("All Image Files (bmp, tif, pgm, raw, r16)"), QStringList() << "bmp" << "tif" << "pgm" << "raw" << "r16");
	runParams.extensionFilters << CExtensionFilter(QObject::tr("8-bit Bitmap Files (bmp)"), "bmp");
	runParams.extensionFilters << CExtensionFilter(QObject::tr("TIFF Files (tif)"), "tif");
	runParams.extensionFilters << CExtensionFilter(QObject::tr("16-bit PGM Files (pgm)"), "pgm");
	runParams.extensionFilters << CExtensionFilter(QObject::tr("16-bit RAW Files (raw)"), "raw");
	runParams.extensionFilters << CExtensionFilter(QObject::tr("16-bit RAW Files (r16)"), "r16");
	runParams.extensionFilters << CExtensionFilter(QObject::tr("All files (*.*)"), "*");

	QString fileName = CSystemFileDialog::RunImportFile(runParams, nullptr);
	string path = fileName.toStdString().c_str();

	if (!fileName.isEmpty())
	{
		char ext[_MAX_EXT];
		_splitpath(path, NULL, NULL, NULL, ext);

		CScopedWaitCursor wait;

		if (stricmp(ext, ".pgm") == 0)
		{
			m_pHeightmap->LoadPGM(path);
		}
		else if (stricmp(ext, ".raw") == 0 || stricmp(ext, ".r16") == 0)
		{
			m_pHeightmap->LoadRAW(path);
		}
		else
		{
			// Load the heightmap
			m_pHeightmap->LoadImage(path);
		}

		InvalidateTerrain();
		GetIEditorImpl()->UpdateViews(eUpdateHeightmap);
	}
}

void CTerrainDialog::OnTerrainErase()
{
	////////////////////////////////////////////////////////////////////////
	// Erase the heightmap
	////////////////////////////////////////////////////////////////////////

	// Ask first
	if (QDialogButtonBox::StandardButton::Yes != CQuestionDialog::SQuestion(QObject::tr(""), QObject::tr("Really erase the heightmap ?")))
	{
		return;
	}

	// Erase it
	CUndo undo("Erase Terrain");
	m_pHeightmap->Clear(false);

	InvalidateTerrain();

	// All layers need to be generated from scratch
	GetIEditorImpl()->GetTerrainManager()->InvalidateLayers();
}

void CTerrainDialog::OnTerrainInvert()
{
	////////////////////////////////////////////////////////////////////////
	// Invert the heightmap
	////////////////////////////////////////////////////////////////////////
	CUndo undo("Invert Terrain");
	CScopedWaitCursor wait;

	m_pHeightmap->Invert();

	InvalidateTerrain();
}

void CTerrainDialog::OnTerrainGenerate()
{
	////////////////////////////////////////////////////////////////////////
	// Generate a terrain
	////////////////////////////////////////////////////////////////////////

	STerrainGenerationParameters parameters;

	if (GetLastParam()->bValid)
	{
		const SNoiseParams* pLastParameters = GetLastParam();
		parameters.passes = pLastParameters->iPasses;
		parameters.frequency = pLastParameters->fFrequency;
		parameters.frequencyStep = pLastParameters->fFrequencyStep;
		parameters.fade = pLastParameters->fFade;
		parameters.cover = pLastParameters->iCover;
		parameters.random = pLastParameters->iRandom;
		parameters.sharpness = pLastParameters->iSharpness;
		parameters.blur = pLastParameters->iSmoothness;
	}

	// Show the generation parameter dialog
	CLogFile::WriteLine("Opening generation parameter dialog...");
	CGenerationParam cDialog(parameters);
	if (cDialog.exec() != QDialog::Accepted)
		return;

	CLogFile::WriteLine("Generating new terrain...");
	CUndo undo("Generate Terrain");

	// Fill the parameter structure for the terrain generation.
	const STerrainGenerationParameters& selectedParameters = cDialog.GetParameters();
	SNoiseParams sParam;
	sParam.iCover = selectedParameters.cover;
	sParam.iPasses = selectedParameters.passes;
	sParam.fFrequencyStep = selectedParameters.frequencyStep;
	sParam.fFrequency = selectedParameters.frequency;
	sParam.iSmoothness = selectedParameters.blur;
	sParam.iRandom = selectedParameters.random;
	sParam.fFade = selectedParameters.fade;
	sParam.iSharpness = selectedParameters.sharpness;
	sParam.iWidth = m_pHeightmap->GetWidth();
	sParam.iHeight = m_pHeightmap->GetHeight();
	sParam.bBlueSky = false;
	CryLog("Retrieving parameters (fFade: %f, fFreq: %f, fFreqStep: %f) from dialog...",
	       sParam.fFade, sParam.fFrequency, sParam.fFrequencyStep);

	// Save the parameters
	ZeroStruct(*m_sLastParam);

	CScopedWaitCursor wait;
	// Generate
	m_pHeightmap->GenerateTerrain(sParam);

	InvalidateTerrain();
}

void CTerrainDialog::OnExportHeightmap()
{
	const QDir dir = QDir::cleanPath(gEnv->pSystem->GetIProjectManager()->GetCurrentAssetDirectoryAbsolute());

	CSystemFileDialog::RunParams runParams;
	runParams.initialDir = dir.absolutePath();
	runParams.title = QObject::tr("Export Heightmap");
	runParams.extensionFilters << CExtensionFilter(QObject::tr("16-bit RAW Files (raw)"), "raw");
	runParams.extensionFilters << CExtensionFilter(QObject::tr("16-bit RAW Files (r16)"), "r16");
	runParams.extensionFilters << CExtensionFilter(QObject::tr("16-bit PGM Files (pgm)"), "pgm");
	runParams.extensionFilters << CExtensionFilter(QObject::tr("8-bit Bitmap Files (bmp)"), "bmp");

	const QString path = CSystemFileDialog::RunExportFile(runParams, nullptr);
	string filePath = path.toStdString().c_str();

	if (!path.isEmpty())
	{
		CScopedWaitCursor wait;
		CLogFile::WriteLine("Exporting heightmap...");
		string str = path.toStdString().c_str();

		char ext[_MAX_EXT];
		_splitpath(str, NULL, NULL, NULL, ext);

		if (stricmp(ext, ".pgm") == 0)
		{
			m_pHeightmap->SavePGM(filePath);
		}
		else if (stricmp(ext, ".raw") == 0 || stricmp(ext, ".r16") == 0)
		{
			m_pHeightmap->SaveRAW(filePath);
		}
		else
		{
			// BMP or others
			m_pHeightmap->SaveImage(filePath);
		}
	}
}

void CTerrainDialog::OnModifySmoothBeachesOrCoast()
{
	////////////////////////////////////////////////////////////////////////
	// Make smooth beaches or a smooth coast
	////////////////////////////////////////////////////////////////////////
	CScopedWaitCursor wait;
	CUndo undo("Smooth Beaches");

	// Call the smooth beaches function of the heightmap class
	m_pHeightmap->MakeBeaches();
	InvalidateTerrain();
}

void CTerrainDialog::OnModifyMakeisle()
{
	////////////////////////////////////////////////////////////////////////
	// Convert the heightmap to an island
	////////////////////////////////////////////////////////////////////////
	CScopedWaitCursor wait;
	CUndo undo("Make Isle");

	// Call the make isle function of the heightmap class
	m_pHeightmap->MakeIsle();

	InvalidateTerrain();
}

void CTerrainDialog::Flatten(float fFactor)
{
	////////////////////////////////////////////////////////////////////////
	// Increase the number of flat areas on the heightmap
	////////////////////////////////////////////////////////////////////////

	CScopedWaitCursor wait;

	// Call the flatten function of the heigtmap class
	m_pHeightmap->Flatten(fFactor);

	InvalidateTerrain();
}

void CTerrainDialog::OnModifyFlattenLight()
{
	CUndo undo("Flatten Terrain (Light)");
	Flatten(0.75f);
}

void CTerrainDialog::OnModifyFlattenHeavy()
{
	CUndo undo("Flatten Terrain (Heavy)");
	Flatten(0.5f);
}

void CTerrainDialog::OnModifyRemovewater()
{
	//////////////////////////////////////////////////////////////////////
	// Remove all water areas from the heightmap
	//////////////////////////////////////////////////////////////////////
	CScopedWaitCursor wait;
	CUndo undo("Remove Water");
	CLogFile::WriteLine("Removing water areas from heightmap...");

	// Using a water level <=0, if we reload the environment, it will
	// cause in method CTerrain::InitTerrainWater the SAFE_DELETE(m_pOcean);
	m_pHeightmap->SetWaterLevel(WATER_LEVEL_UNKNOWN);
}

void CTerrainDialog::OnModifySmoothSlope()
{
	//////////////////////////////////////////////////////////////////////
	// Remove areas with high slope from the heightmap
	//////////////////////////////////////////////////////////////////////
	CScopedWaitCursor wait;
	CUndo undo("Modify Smooth Slope");

	// Call the smooth slope function of the heightmap class
	m_pHeightmap->SmoothSlope();

	InvalidateTerrain();
}

void CTerrainDialog::OnModifySmooth()
{
	//////////////////////////////////////////////////////////////////////
	// Smooth the heightmap
	//////////////////////////////////////////////////////////////////////
	CScopedWaitCursor wait;
	CUndo undo("Smooth Terrain");

	m_pHeightmap->Smooth();
	InvalidateTerrain();
}

void CTerrainDialog::OnModifyNormalize()
{
	////////////////////////////////////////////////////////////////////////
	// Normalize the heightmap
	////////////////////////////////////////////////////////////////////////
	CScopedWaitCursor wait;
	CUndo undo("Normalize Terrain");

	m_pHeightmap->Normalize();

	InvalidateTerrain();
}

void CTerrainDialog::OnModifyReduceRange()
{
	////////////////////////////////////////////////////////////////////////
	// Reduce the value range of the heightmap (Heavy)
	////////////////////////////////////////////////////////////////////////
	CScopedWaitCursor wait;
	CUndo undo("Modify Range (Heavy)");

	m_pHeightmap->LowerRange(0.8f);

	InvalidateTerrain();
}

void CTerrainDialog::OnModifyReduceRangeLight()
{
	////////////////////////////////////////////////////////////////////////
	// Reduce the value range of the heightmap (Light)
	////////////////////////////////////////////////////////////////////////
	CScopedWaitCursor wait;
	CUndo undo("Modify Range (Light)");

	m_pHeightmap->LowerRange(0.95f);

	InvalidateTerrain();
}

void CTerrainDialog::OnHeightmapShowLargePreview()
{
	////////////////////////////////////////////////////////////////////////
	// Show a full-size version of the heightmap
	////////////////////////////////////////////////////////////////////////

	CScopedWaitCursor wait;

	CLogFile::WriteLine("Exporting heightmap...");

	UINT iWidth = m_pHeightmap->GetWidth();
	UINT iHeight = m_pHeightmap->GetHeight();

	float fMaxHeight = m_pHeightmap->GetMaxHeight();

	CImageEx image;
	image.Allocate(iHeight, iWidth);   // swap x with y
	// Allocate memory to export the heightmap
	DWORD* pImageData = (DWORD*)image.GetData();

	// Get a pointer to the heightmap data
	t_hmap* pHeightmap = m_pHeightmap->GetData();

	// Write heightmap into the image data array
	for (UINT y = 0; y < iHeight; ++y)
	{
		for (UINT x = 0; x < iWidth; ++x)
		{
			// Get a normalized grayscale value from the Heightmap
			uint8 iColor = (uint8)__min(pHeightmap[x + y * iWidth] / fMaxHeight * 255.0f, 255.0f);

			// Create a BGR grayscale value and store it in the image
			// data array
			pImageData[y + (iWidth - 1 - x) * iHeight] =   // swap x with y
			                                             (iColor << 16) | (iColor << 8) | iColor;
		}
	}

	// Save the heightmap into the bitmap
	string temp = gEditorFilePreferences.strStandardTempDirectory.c_str();
	string tempDirectory = PathUtil::AddBackslash(temp.GetString());
	QDir().mkpath(QString::fromUtf8(tempDirectory.c_str()));

	string imageName = "HeightmapPreview.bmp";
	bool bOk = CImageUtil::SaveImage(tempDirectory + imageName, image);

	if (bOk)
	{
		// Show the heightmap
		::ShellExecute(::GetActiveWindow(), "open", imageName.GetBuffer(),
		               "", tempDirectory.GetBuffer(), SW_SHOWMAXIMIZED);
	}
}

void CTerrainDialog::OnTerrainLight()
{
	////////////////////////////////////////////////////////////////////////
	// Show the terrain lighting tool
	////////////////////////////////////////////////////////////////////////
	GetIEditorImpl()->OpenView(LIGHTING_TOOL_WINDOW_NAME);
}

void CTerrainDialog::OnTerrainSurface()
{
	////////////////////////////////////////////////////////////////////////
	// Show the terrain texture dialog
	////////////////////////////////////////////////////////////////////////

	GetIEditorImpl()->OpenView("Terrain Texture Layers");
}

void CTerrainDialog::OnHold()
{
	// Hold the current heightmap state
	m_pHeightmap->Hold();
}

void CTerrainDialog::OnFetch()
{
	if (QDialogButtonBox::StandardButton::Yes != CQuestionDialog::SQuestion(
	      QObject::tr("Fetch"), QObject::tr("Do you really want to restore the previous heightmap state?")))
		return;

	// Restore the old heightmap state
	m_pHeightmap->Fetch();

	// We modified the document
	GetIEditorImpl()->SetModifiedFlag();

	// All layers need to be generated from scratch
	GetIEditorImpl()->GetTerrainManager()->InvalidateLayers();

	InvalidateTerrain();
}

void CTerrainDialog::OnSetWaterLevel()
{
	////////////////////////////////////////////////////////////////////////
	// Let the user change the current water level
	////////////////////////////////////////////////////////////////////////
	// Get the water level from the document and set it as default into
	// the dialog
	float fPreviousWaterLevel = GetIEditorImpl()->GetHeightmap()->GetWaterLevel();
	QNumericBoxDialog dlg(QObject::tr("Set Water Height"), fPreviousWaterLevel);

	// Show the dialog
	if (dlg.exec() == QDialog::Accepted)
	{
		// Retrieve the new water level from the dialog and save it in the document
		float waterLevel = dlg.GetValue();
		CUndo undo("Modify Water Level");
		GetIEditorImpl()->GetHeightmap()->SetWaterLevel(waterLevel);
	}
}

void CTerrainDialog::OnSetMaxHeight()
{
	////////////////////////////////////////////////////////////////////////
	// Let the user change the current water level
	////////////////////////////////////////////////////////////////////////
	// Get the water level from the document and set it as default into
	// the dialog
	float fValue = GetIEditorImpl()->GetHeightmap()->GetMaxHeight();
	QNumericBoxDialog dlg(QObject::tr("Set Max Terrain Height"), fValue);

	dlg.SetRange(1.0f, 1024.f * 8);
	dlg.RestrictToInt();

	// Show the dialog
	if (dlg.exec() == QDialog::Accepted)
	{
		// Retrieve the new water level from the dialog and save it in the document
		fValue = dlg.GetValue();
		CUndo undo("Set Max Height");
		GetIEditorImpl()->GetHeightmap()->SetMaxHeight(fValue);

		InvalidateTerrain();
	}
}

void CTerrainDialog::OnSetUnitSize()
{
	////////////////////////////////////////////////////////////////////////
	// Let the user change the current water level
	////////////////////////////////////////////////////////////////////////
	// Get the water level from the document and set it as default into
	// the dialog
	float fValue = GetIEditorImpl()->GetHeightmap()->GetUnitSize();
	QNumericBoxDialog dlg(QObject::tr("Set Unit Size (Meters per unit)"), fValue);
	dlg.RestrictToInt();

	// Show the dialog
	if (dlg.exec() == QDialog::Accepted)
	{
		// Retrieve the new water level from the dialog and save it in the document
		fValue = dlg.GetValue();
		GetIEditorImpl()->GetHeightmap()->SetUnitSize(fValue);

		InvalidateTerrain();
	}
}

void CTerrainDialog::InvalidateTerrain()
{
	GetIEditorImpl()->SetModifiedFlag();
	GetIEditorImpl()->GetHeightmap()->UpdateEngineTerrain(true);

	// All layers need to be generated from scratch
	GetIEditorImpl()->GetTerrainManager()->InvalidateLayers();

	GetIEditorImpl()->GetGameEngine()->ReloadEnvironment();

	GetIEditorImpl()->UpdateViews(eUpdateHeightmap);
}

void CTerrainDialog::OnEditorNotifyEvent(EEditorNotifyEvent event)
{
	switch (event)
	{
	case eNotify_OnEndNewScene:
	case eNotify_OnEndSceneOpen:
	case eNotify_OnTerrainRebuild:
		GetIEditorImpl()->UpdateViews(eUpdateHeightmap);
		break;
	}
}

void CTerrainDialog::GenerateTerrainTexture()
{
	CGameEngine* pGameEngine = GetIEditorImpl()->GetGameEngine();
	if (!pGameEngine->IsLevelLoaded())
	{
		if (pGameEngine->GetLevelPath().IsEmpty())
		{
			CQuestionDialog::SWarning(QObject::tr(""), QObject::tr("Open or create a level first."));
			return;
		}
		// If level not loaded first fast export terrain.
		CGameExporter gameExporter;
		gameExporter.Export(eExp_ReloadTerrain);
	}

	if (!GetIEditorImpl()->GetDocument()->IsDocumentReady())
	{
		return;
	}

	CResizeTerrainTextureDialog::Result initial;
	initial.resolution = 4096; // 4096x4096 is default
	CResizeTerrainTextureDialog textureDialog(initial);

	// Query the size of the preview
	if (textureDialog.exec() != QDialog::Accepted)
	{
		return;
	}

	auto dialogResult = textureDialog.GetResult();

	SGameExporterSettings settings;
	settings.iExportTexWidth = dialogResult.resolution;
	settings.bHiQualityCompression = dialogResult.isHighQualityCompression;
	settings.fBrMultiplier = dialogResult.colorMultiplier;
	settings.eExportEndian = eLittleEndian;

	CScopedVariableSetter<bool> autoBackupEnabledChange(gEditorFilePreferences.autoSaveEnabled, false);

	CGameExporter gameExporter(settings);
	gameExporter.Export(eExp_SurfaceTexture | eExp_ReloadTerrain, ".");
}

void CTerrainDialog::TerrainTextureExport()
{
	GetIEditorImpl()->GetLevelEditorSharedState()->SetEditTool(nullptr);

	CTerrainTextureExport cDialog;
	cDialog.exec();
}

void CTerrainDialog::OnExportTerrainArea()
{
	AABB bbox = GetIEditorImpl()->GetLevelEditorSharedState()->GetSelectedRegion();
	if (!GetIEditorImpl()->GetDocument() || !GetIEditorImpl()->GetDocument() || !bbox.IsNonZero())
	{
		CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_WARNING, "No Terrain Area is selected. Use \"Select Terrain\" tool to select the terrain area.");
		CQuestionDialog::SWarning(QObject::tr("No Terrain Area"), QObject::tr("No Terrain Area is selected. Use \"Select Terrain\" tool to select the terrain area."));
		return;
	}

	CExportManager* pExportManager = static_cast<CExportManager*>(GetIEditorImpl()->GetExportManager());
	string levelName = GetIEditorImpl()->GetGameEngine()->GetLevelName();
	string levelPath = GetIEditorImpl()->GetGameEngine()->GetLevelPath();
	pExportManager->Export(levelName + "_terrain", "obj", levelPath, false, false, true);
}

void CTerrainDialog::OnExportTerrainAreaWithObjects()
{
	AABB bbox = GetIEditorImpl()->GetLevelEditorSharedState()->GetSelectedRegion();
	if (!GetIEditorImpl()->GetDocument() || !GetIEditorImpl()->GetDocument() || !bbox.IsNonZero())
	{
		CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_WARNING, "No Terrain Area is selected. Use \"Select Terrain\" tool to select the terrain area.");
		CQuestionDialog::SWarning(QObject::tr("No Terrain Area"), QObject::tr("No Terrain Area is selected. Use \"Select Terrain\" tool to select the terrain area."));
		return;
	}

	CExportManager* pExportManager = static_cast<CExportManager*>(GetIEditorImpl()->GetExportManager());
	string levelName = GetIEditorImpl()->GetGameEngine()->GetLevelName();
	string levelPath = GetIEditorImpl()->GetGameEngine()->GetLevelPath();
	pExportManager->Export(levelName, "obj", levelPath, false, true, true);
}

void CTerrainDialog::OnReloadTerrain()
{
	// Fast export.
	CGameExporter gameExporter;
	gameExporter.Export(eExp_ReloadTerrain);
	// Export does it. GetIEditorImpl()->GetGameEngine()->ReloadLevel();
}

void CTerrainDialog::OnTerrainExportBlock()
{
	AABB box = GetIEditorImpl()->GetLevelEditorSharedState()->GetSelectedRegion();
	if (!GetIEditorImpl()->GetDocument() || !GetIEditorImpl()->IsDocumentReady() || !box.IsNonZero())
	{
		CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_WARNING, "No Terrain Area is selected. Use \"Select Terrain\" tool to select the terrain area.");
		CQuestionDialog::SWarning(QObject::tr("No Terrain Area"), QObject::tr("No Terrain Area is selected. Use \"Select Terrain\" tool to select the terrain area."));
		return;
	}

	CSystemFileDialog::RunParams runParams;
	runParams.title = QObject::tr("Export Terrain Block");
	runParams.extensionFilters << CExtensionFilter(QObject::tr("Terrain Block files (trb)"), "trb");

	QString path = CSystemFileDialog::RunExportFile(runParams, nullptr);

	if (!path.isEmpty())
	{
		CScopedWaitCursor wait;

		const Vec2i min = GetIEditorImpl()->GetHeightmap()->WorldToHmapPosition(box.min);
		const Vec2i max = GetIEditorImpl()->GetHeightmap()->WorldToHmapPosition(box.max);

		CXmlArchive ar("Root");
		GetIEditorImpl()->GetHeightmap()->ExportBlock(min, max, ar, true, true);

		// Save selected objects.
		const CSelectionGroup* sel = GetIEditorImpl()->GetSelection();
		XmlNodeRef objRoot = ar.root->newChild("Objects");
		CObjectArchive objAr(GetIEditorImpl()->GetObjectManager(), objRoot, false);

		// Save all objects to XML.
		for (int i = 0; i < sel->GetCount(); i++)
		{
			CBaseObject* obj = sel->GetObject(i);
			objAr.node = objRoot->newChild("Object");
			obj->Serialize(objAr);
		}

		ar.Save(path.toStdString().c_str());
	}
}

void CTerrainDialog::OnTerrainImportBlock()
{
	CSystemFileDialog::RunParams runParams;
	runParams.title = QObject::tr("Import Terrain Block");

	runParams.extensionFilters << CExtensionFilter(QObject::tr("Terrain Block files (trb)"), "trb");
	runParams.extensionFilters << CExtensionFilter(QObject::tr("All files"), "*");

	QString fileName = CSystemFileDialog::RunImportFile(runParams, nullptr);

	if (fileName.isEmpty())
	{
		return;
	}

	CScopedWaitCursor wait;
	CXmlArchive ar;
	if (!ar.Load(fileName.toStdString().c_str()))
	{
		CQuestionDialog::SWarning(QObject::tr("Warning"), QObject::tr("Loading of Terrain Block file failed"));
		return;
	}

	// Import terrain area.
	CUndo undo("Import Terrain Area");

	CHeightmap* pHeightmap = GetIEditorImpl()->GetHeightmap();
	pHeightmap->ImportBlock(ar, Vec2i(0, 0), false);

	// Load selection from archive.
	XmlNodeRef objRoot = ar.root->findChild("Objects");
	if (objRoot)
	{
		GetIEditor()->GetObjectManager()->CreateAndSelectObjects(CObjectArchive(GetIEditorImpl()->GetObjectManager(), objRoot, true));
	}
}

void CTerrainDialog::OnResizeTerrain()
{
	if (!GetIEditorImpl()->GetDocument()->IsDocumentReady())
	{
		CQuestionDialog::SWarning(QObject::tr(""), QObject::tr("Please wait until previous operation will be finished."));
		return;
	}

	CHeightmap* pHeightmap = GetIEditorImpl()->GetHeightmap();

	CResizeTerrainDialog::Result initial;
	initial.heightmap.resolution = pHeightmap->GetWidth();
	initial.heightmap.unitSize = pHeightmap->GetUnitSize();

	CResizeTerrainDialog dialog(initial);
	if (dialog.exec() != QDialog::Accepted)
	{
		return;
	}

	pHeightmap->ClearModSectors();

	IUndoManager* undoMgr = GetIEditorImpl()->GetIUndoManager();
	if (undoMgr)
	{
		undoMgr->Flush();
	}
	auto result = dialog.GetResult();
	int resolution = result.heightmap.resolution;
	float unitSize = result.heightmap.unitSize;

	if (resolution != pHeightmap->GetWidth() || unitSize != pHeightmap->GetUnitSize())
	{
		pHeightmap->Resize(resolution, resolution, unitSize, false);

		SGameExporterSettings settings;
		settings.iExportTexWidth = result.texture.resolution;
		settings.bHiQualityCompression = result.texture.isHighQualityCompression;
		settings.fBrMultiplier = result.texture.colorMultiplier;
		settings.eExportEndian = eLittleEndian;

		CScopedVariableSetter<bool> autoBackupEnabledChange(gEditorFilePreferences.autoSaveEnabled, false);

		CGameExporter gameExporter(settings);
		gameExporter.Export(eExp_SurfaceTexture | eExp_ReloadTerrain, ".");
	}

	GetIEditorImpl()->Notify(eNotify_OnTerrainRebuild);
}
