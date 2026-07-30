// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "2DViewport.h"
#include <Util/Image.h>

class CTopRendererWnd : public C2DViewport
{
public:
	CTopRendererWnd();

	/** Get type of this viewport.
	 */
	virtual EViewportType GetType() const { return ET_ViewportMap; }
	virtual void          SetType(EViewportType type);

	virtual void          ResetContent();
	virtual void          UpdateContent(int flags);
	void                  InitHeightmapAlignment();

	//! Map viewport position to world space position.
	Vec3 ViewToWorld(POINT vp, bool* collideWithTerrain = 0, bool onlyTerrain = false, bool bSkipVegetation = false, bool bTestRenderMesh = false) const override;

	void         SerializeDisplayOptions(Serialization::IArchive& ar);

	void         SetShowWater(bool bShow) { m_bShowWater = bShow; }
	bool         GetShowWater() const     { return m_bShowWater; }

protected:
	void ResetSurfaceTexture();
	void UpdateSurfaceTexture(int flags);

	// Draw everything.
	virtual void Draw(CObjectRenderHelper& objRenderHelper);

	void         DrawStaticObjects();

private:
	bool m_bContentsUpdated;

	//CImage* m_pSurfaceTexture;
	int   m_terrainTextureId;

	SIZE m_textureSize;

	// Size of heightmap in meters.
	SIZE     m_heightmapSize;

	CImageEx m_terrainTexture;

	CImageEx m_vegetationTexture;
	POINT    m_vegetationTexturePos;
	SIZE     m_vegetationTextureSize;
	int      m_vegetationTextureId;
	bool     m_bFirstTerrainUpdate;

public:
	// Display options.
	bool m_bShowHeightmap;
	bool m_bLastShowHeightmapState;
	bool m_bShowStatObjects;
	bool m_bShowWater;
};
