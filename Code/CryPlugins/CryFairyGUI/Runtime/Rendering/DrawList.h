#pragma once

#include "RenderTypes.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace Cry::FairyGUI
{
class CDrawList
{
public:
	struct FMaskState
	{
		FDrawState::EMaskOperation operation = FDrawState::EMaskOperation::None;
		uint8_t stencilReference = 0;
	};

	void Clear();
	bool Append(const FDrawState& state, const FRenderVertex* pVertices, size_t vertexCount,
		const uint16_t* pIndices, size_t indexCount);
	void AppendText(FTextCommand command);
	// Applies a uniform world-to-surface transform after a subtree has emitted
	// its draw data. This keeps geometry, clips and text metrics in the same
	// coordinate space and is used by render surfaces without mutating the
	// authored object hierarchy.
	void TransformCoordinates(float scale, const FVec2& offset);

	const std::vector<FRenderVertex>& Vertices() const { return m_vertices; }
	const std::vector<uint32_t>& Indices() const { return m_indices; }
	const std::vector<FDrawCommand>& Commands() const { return m_commands; }
	const std::vector<FTextCommand>& TextCommands() const { return m_textCommands; }
	const std::vector<FRenderOperation>& Operations() const { return m_operations; }
	FMaskState MaskState() const { return m_maskState; }
	void SetMaskState(FMaskState state) { m_maskState = state; }

private:
	std::vector<FRenderVertex> m_vertices;
	std::vector<uint32_t> m_indices;
	std::vector<FDrawCommand> m_commands;
	std::vector<FTextCommand> m_textCommands;
	std::vector<FRenderOperation> m_operations;
	std::vector<FRenderVertex> m_clippedVerticesScratch;
	std::vector<uint16_t> m_clippedIndicesScratch;
	std::vector<FRenderVertex> m_clipPolygonScratch[2];
	FMaskState m_maskState;
};
}
