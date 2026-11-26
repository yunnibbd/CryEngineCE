#include "DrawList.h"

#include <limits>

namespace Cry::FairyGUI
{
namespace
{
enum class EClipEdge : uint8_t
{
	Left,
	Right,
	Top,
	Bottom
};

bool IsInside(const FRenderVertex& vertex, EClipEdge edge, const FRect& rectangle)
{
	switch (edge)
	{
	case EClipEdge::Left: return vertex.position.x >= rectangle.x;
	case EClipEdge::Right: return vertex.position.x <= rectangle.x + rectangle.width;
	case EClipEdge::Top: return vertex.position.y >= rectangle.y;
	case EClipEdge::Bottom: return vertex.position.y <= rectangle.y + rectangle.height;
	}
	return false;
}

uint32_t InterpolateColor(uint32_t lhs, uint32_t rhs, float amount)
{
	uint32_t result = 0;
	for (uint32_t shift = 0; shift < 32; shift += 8)
	{
		const float left = static_cast<float>((lhs >> shift) & 0xffu);
		const float right = static_cast<float>((rhs >> shift) & 0xffu);
		const uint32_t channel = static_cast<uint32_t>(left + (right - left) * amount + 0.5f);
		result |= (channel & 0xffu) << shift;
	}
	return result;
}

FRenderVertex IntersectEdge(const FRenderVertex& from, const FRenderVertex& to,
	EClipEdge edge, const FRect& rectangle)
{
	float amount = 0.0f;
	if (edge == EClipEdge::Left || edge == EClipEdge::Right)
	{
		const float boundary = edge == EClipEdge::Left ? rectangle.x : rectangle.x + rectangle.width;
		const float delta = to.position.x - from.position.x;
		amount = delta != 0.0f ? (boundary - from.position.x) / delta : 0.0f;
	}
	else
	{
		const float boundary = edge == EClipEdge::Top ? rectangle.y : rectangle.y + rectangle.height;
		const float delta = to.position.y - from.position.y;
		amount = delta != 0.0f ? (boundary - from.position.y) / delta : 0.0f;
	}
	amount = amount < 0.0f ? 0.0f : amount > 1.0f ? 1.0f : amount;
	FRenderVertex result;
	result.position = { from.position.x + (to.position.x - from.position.x) * amount,
		from.position.y + (to.position.y - from.position.y) * amount };
	result.uv = { from.uv.x + (to.uv.x - from.uv.x) * amount,
		from.uv.y + (to.uv.y - from.uv.y) * amount };
	result.color = InterpolateColor(from.color, to.color, amount);
	return result;
}

void ClipPolygon(const std::vector<FRenderVertex>& input,
	std::vector<FRenderVertex>& output, EClipEdge edge, const FRect& rectangle)
{
	output.clear();
	if (input.empty())
	{
		return;
	}
	FRenderVertex previous = input.back();
	bool previousInside = IsInside(previous, edge, rectangle);
	for (const FRenderVertex& current : input)
	{
		const bool currentInside = IsInside(current, edge, rectangle);
		if (currentInside != previousInside)
		{
			output.push_back(IntersectEdge(previous, current, edge, rectangle));
		}
		if (currentInside)
		{
			output.push_back(current);
		}
		previous = current;
		previousInside = currentInside;
	}
}
}

void CDrawList::Clear()
{
	m_vertices.clear();
	m_indices.clear();
	m_commands.clear();
	m_textCommands.clear();
	m_operations.clear();
	m_maskState = {};
}

bool CDrawList::Append(const FDrawState& state, const FRenderVertex* pVertices, size_t vertexCount,
	const uint16_t* pIndices, size_t indexCount)
{
	if (pVertices == nullptr || pIndices == nullptr || vertexCount == 0 || indexCount == 0
		|| vertexCount > std::numeric_limits<uint32_t>::max() - m_vertices.size()
		|| indexCount > std::numeric_limits<uint32_t>::max() - m_indices.size())
	{
		return false;
	}

	if (state.clip.enabled)
	{
		if (state.clip.rectangle.IsEmpty() || indexCount % 3 != 0)
		{
			return indexCount % 3 == 0;
		}
		m_clippedVerticesScratch.clear();
		m_clippedIndicesScratch.clear();
		for (std::vector<FRenderVertex>& polygon : m_clipPolygonScratch)
		{
			polygon.clear();
			if (polygon.capacity() < 8) polygon.reserve(8);
		}
		for (size_t triangle = 0; triangle < indexCount; triangle += 3)
		{
			if (pIndices[triangle] >= vertexCount || pIndices[triangle + 1] >= vertexCount
				|| pIndices[triangle + 2] >= vertexCount)
			{
				return false;
			}
			std::vector<FRenderVertex>* pInput = &m_clipPolygonScratch[0];
			std::vector<FRenderVertex>* pOutput = &m_clipPolygonScratch[1];
			pInput->clear();
			pInput->push_back(pVertices[pIndices[triangle]]);
			pInput->push_back(pVertices[pIndices[triangle + 1]]);
			pInput->push_back(pVertices[pIndices[triangle + 2]]);
			for (const EClipEdge edge : { EClipEdge::Left, EClipEdge::Right,
				EClipEdge::Top, EClipEdge::Bottom })
			{
				ClipPolygon(*pInput, *pOutput, edge, state.clip.rectangle);
				std::swap(pInput, pOutput);
			}
			const std::vector<FRenderVertex>& polygon = *pInput;
			if (polygon.size() < 3
				|| m_clippedVerticesScratch.size() + polygon.size() > UINT16_MAX)
			{
				continue;
			}
			const uint16_t base = static_cast<uint16_t>(m_clippedVerticesScratch.size());
			m_clippedVerticesScratch.reserve(m_clippedVerticesScratch.size() + polygon.size());
			for (const FRenderVertex& vertex : polygon)
			{
				m_clippedVerticesScratch.push_back(vertex);
			}
			for (uint16_t vertex = 1; vertex + 1 < polygon.size(); ++vertex)
			{
				m_clippedIndicesScratch.push_back(base);
				m_clippedIndicesScratch.push_back(base + vertex);
				m_clippedIndicesScratch.push_back(base + vertex + 1);
			}
		}
		if (m_clippedIndicesScratch.empty())
		{
			return true;
		}
		pVertices = m_clippedVerticesScratch.data();
		vertexCount = m_clippedVerticesScratch.size();
		pIndices = m_clippedIndicesScratch.data();
		indexCount = m_clippedIndicesScratch.size();
	}

	FDrawState effectiveState = state;
	effectiveState.maskOperation = m_maskState.operation;
	effectiveState.stencilReference = m_maskState.stencilReference;

	const uint32_t vertexBase = static_cast<uint32_t>(m_vertices.size());
	const uint32_t firstIndex = static_cast<uint32_t>(m_indices.size());
	m_vertices.reserve(m_vertices.size() + vertexCount);
	for (size_t i = 0; i < vertexCount; ++i)
	{
		m_vertices.push_back(pVertices[i]);
	}
	m_indices.reserve(m_indices.size() + indexCount);
	for (size_t i = 0; i < indexCount; ++i)
	{
		if (pIndices[i] >= vertexCount)
		{
			m_vertices.resize(vertexBase);
			m_indices.resize(firstIndex);
			return false;
		}
		m_indices.push_back(vertexBase + pIndices[i]);
	}

	if (!m_commands.empty() && !m_operations.empty()
		&& m_operations.back().type == FRenderOperation::EType::Geometry
		&& m_operations.back().index == m_commands.size() - 1)
	{
		FDrawCommand& previous = m_commands.back();
		if (previous.state == effectiveState && previous.firstIndex + previous.indexCount == firstIndex)
		{
			previous.indexCount += static_cast<uint32_t>(indexCount);
			return true;
		}
	}
	m_commands.push_back({ effectiveState, firstIndex, static_cast<uint32_t>(indexCount) });
	m_operations.push_back({ FRenderOperation::EType::Geometry,
		static_cast<uint32_t>(m_commands.size() - 1) });
	return true;
}

void CDrawList::AppendText(FTextCommand command)
{
	if (command.text.empty() || command.fontSize <= 0.0f || command.bounds.IsEmpty()) return;
	m_textCommands.push_back(std::move(command));
	m_operations.push_back({ FRenderOperation::EType::Text,
		static_cast<uint32_t>(m_textCommands.size() - 1) });
}

void CDrawList::TransformCoordinates(float scale, const FVec2& offset)
{
	if (scale <= 0.0f)
	{
		return;
	}
	const auto transformPoint = [scale, offset](FVec2& point)
	{
		point.x = point.x * scale + offset.x;
		point.y = point.y * scale + offset.y;
	};
	const auto transformRect = [scale, offset](FRect& rectangle)
	{
		rectangle.x = rectangle.x * scale + offset.x;
		rectangle.y = rectangle.y * scale + offset.y;
		rectangle.width *= scale;
		rectangle.height *= scale;
	};
	const auto transformClip = [&transformRect, scale](FClipState& clip)
	{
		if (!clip.enabled)
		{
			return;
		}
		transformRect(clip.rectangle);
		clip.softness.left *= scale;
		clip.softness.top *= scale;
		clip.softness.right *= scale;
		clip.softness.bottom *= scale;
	};

	for (FRenderVertex& vertex : m_vertices)
	{
		transformPoint(vertex.position);
	}
	for (FDrawCommand& command : m_commands)
	{
		transformClip(command.state.clip);
	}
	for (FTextCommand& command : m_textCommands)
	{
		transformRect(command.bounds);
		transformClip(command.clip);
		command.fontSize *= scale;
		command.letterSpacing *= scale;
		command.lineSpacing *= scale;
	}
}
}
