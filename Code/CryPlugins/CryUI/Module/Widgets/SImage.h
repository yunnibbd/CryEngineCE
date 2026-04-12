#pragma once

#include "Framework/SLeafWidget.h"
#include <algorithm>

namespace CryUI
{

class SImage : public SLeafWidget
{
public:
	void SetTextureId(int textureId)
	{
		m_textureId = textureId;
	}

	int GetTextureId() const
	{
		return m_textureId;
	}

	void SetTintColor(const FColor& color)
	{
		m_tintColor = color;
	}

	void SetDesiredSize(const FVector2f& size)
	{
		m_desiredSize = size;
	}

	void SetUV(float inU0, float inV0, float inU1, float inV1)
	{
		m_u0 = inU0;
		m_v0 = inV0;
		m_u1 = inU1;
		m_v1 = inV1;
	}

	void SetAngle(float angleDegrees)
	{
		m_angle = angleDegrees;
	}

	virtual FVector2f ComputeDesiredSize() const override
	{
		return m_desiredSize;
	}

	virtual void Paint(FDrawList& drawList, int layer) override
	{
		if (m_textureId <= 0)
			return;

		drawList.Add(FDrawElement::MakeImage(
			m_geometry.ToRect(),
			m_textureId,
			m_tintColor,
			m_u0,
			m_v0,
			m_u1,
			m_v1,
			m_angle,
			layer));
	}

private:
	int m_textureId = 0;
	FColor m_tintColor = FColor(1.0f, 1.0f, 1.0f, 1.0f);
	FVector2f m_desiredSize = FVector2f(64.0f, 64.0f);

	float m_u0 = 0.0f;
	float m_v0 = 0.0f;
	float m_u1 = 1.0f;
	float m_v1 = 1.0f;

	float m_angle = 0.0f;
};

}