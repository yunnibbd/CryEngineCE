// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <IEditor.h>

struct SNoiseParams;
class CHeightmap;

// Legacy name retained for command registration compatibility. This class no longer owns UI.
class CTerrainDialog : public IEditorNotifyListener
{
public:
	CTerrainDialog();
	~CTerrainDialog();

	SNoiseParams* GetLastParam() { return m_sLastParam; }

	void OnEditorNotifyEvent(EEditorNotifyEvent event) override;

public:
	void  Flatten(float fFactor);
	void  InvalidateTerrain();

	void OnTerrainLoad();
	void OnTerrainErase();
	void OnTerrainLight();
	void OnTerrainSurface();
	void OnTerrainGenerate();
	void OnTerrainInvert();
	void OnExportHeightmap();
	void OnModifyMakeisle();
	void OnModifyFlattenLight();
	void OnModifyFlattenHeavy();
	void OnModifySmooth();
	void OnModifyRemovewater();
	void OnModifySmoothSlope();
	void OnHeightmapShowLargePreview();
	void OnModifySmoothBeachesOrCoast();
	void OnModifyNormalize();
	void OnModifyReduceRange();
	void OnModifyReduceRangeLight();
	void OnHold();
	void OnFetch();
	void OnSetWaterLevel();
	void OnSetMaxHeight();
	void OnSetUnitSize();

public:
	void GenerateTerrainTexture();
	void OnResizeTerrain();
	void OnTerrainImportBlock();
	void OnTerrainExportBlock();
	void OnReloadTerrain();
	void OnExportTerrainAreaWithObjects();
	void OnExportTerrainArea();
	void TerrainTextureExport();

private:
	SNoiseParams*    m_sLastParam;
	CHeightmap*      m_pHeightmap;
};
