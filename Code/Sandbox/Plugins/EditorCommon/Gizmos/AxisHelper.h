// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.
#pragma once
#include "EditorCommonAPI.h"

#include "LevelEditor/LevelEditorTypes.h"

#include <CryCore/Platform/platform.h>
#include <CryMath/Cry_Math.h>

struct SDisplayContext;
struct HitContext;
struct IDisplayViewport;

//////////////////////////////////////////////////////////////////////////
// Helper Axis object.
//////////////////////////////////////////////////////////////////////////
class EDITOR_COMMON_API CAxisHelper
{
public:
	enum EHelperMode
	{
		HELPER_MODE_NONE   = -1,

		MOVE_MODE          = 0,
		SCALE_MODE         = 1,
		ROTATE_MODE        = 2,
		SELECT_MODE        = 3,
		ROTATE_CIRCLE_MODE = 4,

		MAX_HELPER_MODES   = 5
	};

	enum EHelperFlags
	{
		MOVE_FLAG   = 1,
		SCALE_FLAG  = (1 << SCALE_MODE),
		ROTATE_FLAG = (1 << ROTATE_MODE),
		SELECT_FLAG = (1 << SELECT_MODE),
	};

	enum EAxis
	{
		eAxis_X,
		eAxis_Y,
		eAxis_Z,
	};

	CAxisHelper();

	void SetMode(int nModeFlags);
	int  GetMode() const { return m_nModeFlags; }

	void DrawAxis(const Matrix34& worldTM, SDisplayContext& dc, float fScaleRatio = 1.0f);
	bool HitTest(const Matrix34& worldTM, HitContext& hc, EHelperMode* manipulatorMode = nullptr, float fScaleRatio = 1.0f);

	// 0 - X-Axis, 1 - Y-Axis, 2 - Z-Axis
	void             SetHighlightAxis(ELevelEditorAxis axis) { m_highlightAxis = axis; }
	ELevelEditorAxis GetHighlightAxis() const                { return m_highlightAxis; }

private:
	void  Prepare(const Matrix34& worldTM, IDisplayViewport* view, float fScaleRatio);
	float GetDistance2D(IDisplayViewport* view, POINT p, Vec3& wp);

	int              m_nModeFlags;
	ELevelEditorAxis m_highlightAxis;
	int              m_highlightMode;

	float                         m_fScreenScale;
	bool                          m_bNeedX;
	bool                          m_bNeedY;
	bool                          m_bNeedZ;
	bool                          m_b2D;
	float                         m_size;
	Matrix34                      m_matrix;
};
