#pragma once

#include "Core/UITypes.h"
#include <algorithm>

namespace CryUI
{

struct FCryUIScreenMetrics
{
	FVector2f renderSize = FVector2f(1920.0f, 1080.0f);
	FVector2f designSize = FVector2f(1920.0f, 1080.0f);

	// 先按渲染像素空间处理 safe padding
	FMargin safePadding = FMargin(40.0f, 40.0f, 40.0f, 40.0f);

	// 计算结果
	FVector2f safeRectPosition = FVector2f(40.0f, 40.0f);
	FVector2f safeRectSize = FVector2f(1840.0f, 1000.0f);

	float scaleX = 1.0f;
	float scaleY = 1.0f;
	float uniformScale = 1.0f;
};

class CCryUIScreenLayoutManager
{
public:
	void Initialize(const FVector2f& renderSize)
	{
		m_metrics.renderSize = renderSize;
		RebuildMetrics();
	}

	void SetDesignSize(const FVector2f& designSize)
	{
		m_metrics.designSize.x = std::max(1.0f, designSize.x);
		m_metrics.designSize.y = std::max(1.0f, designSize.y);
		RebuildMetrics();
	}

	void SetSafePadding(const FMargin& padding)
	{
		m_metrics.safePadding.left = std::max(0.0f, padding.left);
		m_metrics.safePadding.top = std::max(0.0f, padding.top);
		m_metrics.safePadding.right = std::max(0.0f, padding.right);
		m_metrics.safePadding.bottom = std::max(0.0f, padding.bottom);
		RebuildMetrics();
	}

	void UpdateRenderSize(const FVector2f& renderSize)
	{
		m_metrics.renderSize.x = std::max(1.0f, renderSize.x);
		m_metrics.renderSize.y = std::max(1.0f, renderSize.y);
		RebuildMetrics();
	}

	const FCryUIScreenMetrics& GetMetrics() const
	{
		return m_metrics;
	}

private:
	void RebuildMetrics()
	{
		m_metrics.scaleX = m_metrics.renderSize.x / std::max(1.0f, m_metrics.designSize.x);
		m_metrics.scaleY = m_metrics.renderSize.y / std::max(1.0f, m_metrics.designSize.y);
		m_metrics.uniformScale = std::min(m_metrics.scaleX, m_metrics.scaleY);

		const float safeX = m_metrics.safePadding.left;
		const float safeY = m_metrics.safePadding.top;
		const float safeW = std::max(
			0.0f,
			m_metrics.renderSize.x - m_metrics.safePadding.left - m_metrics.safePadding.right);
		const float safeH = std::max(
			0.0f,
			m_metrics.renderSize.y - m_metrics.safePadding.top - m_metrics.safePadding.bottom);

		m_metrics.safeRectPosition = FVector2f(safeX, safeY);
		m_metrics.safeRectSize = FVector2f(safeW, safeH);
	}

private:
	FCryUIScreenMetrics m_metrics;
};

}