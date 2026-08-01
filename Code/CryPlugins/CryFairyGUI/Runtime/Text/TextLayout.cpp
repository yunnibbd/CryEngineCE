#include "TextLayout.h"

#include "LineBreaker.h"
#include "Utf8.h"

#include <SheenBidi/SheenBidi.h>

#include <algorithm>
#include <limits>
#include <utility>

namespace Cry::FairyGUI
{
namespace
{
struct FLogicalCodepoint
{
	uint32_t codepoint = 0;
	size_t textIndex = 0;
	size_t byteBegin = 0;
	size_t byteEnd = 0;
	size_t runIndex = 0;
	size_t paragraphIndex = 0;
	uint8_t bidiLevel = 0;
	bool inlineImage = false;
};

struct FPendingGlyph
{
	uint32_t codepoint = 0;
	size_t textIndex = 0;
	size_t textLength = 1;
	IFontBackend::FGlyph glyph;
	FTextLayoutStyle style;
	FVec2 shapingOffset;
	float advance = 0.0f;
	bool inlineImage = false;
	bool rightToLeft = false;
	size_t inlineRunIndex = static_cast<size_t>(-1);
	bool inlineDisplayObject = false;
};

struct FVisualSpan
{
	size_t byteBegin = 0;
	size_t byteEnd = 0;
	uint8_t bidiLevel = 0;
	std::vector<FPendingGlyph> glyphs;
	float width = 0.0f;
};

struct FToken
{
	std::vector<FVisualSpan> spans;
	float width = 0.0f;
	size_t paragraphIndex = 0;
	bool mandatoryBreak = false;
};

struct FLogicalLine
{
	std::vector<size_t> tokenIndices;
	float width = 0.0f;
};

struct FBidiParagraph
{
	size_t byteBegin = 0;
	size_t byteEnd = 0;
	SBParagraphRef paragraph = nullptr;
};

struct FBidiState
{
	~FBidiState()
	{
		for (const FBidiParagraph& paragraph : paragraphs)
			if (paragraph.paragraph != nullptr) SBParagraphRelease(paragraph.paragraph);
		if (algorithm != nullptr) SBAlgorithmRelease(algorithm);
	}

	SBAlgorithmRef algorithm = nullptr;
	std::vector<FBidiParagraph> paragraphs;
};

bool IsLineWhitespace(uint32_t codepoint)
{
	return codepoint == ' ' || codepoint == '\t' || codepoint == 0x00a0
		|| codepoint == 0x2007 || codepoint == 0x202f;
}

void ResolveBidi(const std::string& text, std::vector<FLogicalCodepoint>& codepoints,
	FBidiState& state)
{
	if (text.empty()) return;
	const SBCodepointSequence sequence = {
		SBStringEncodingUTF8, text.data(), static_cast<SBUInteger>(text.size())
	};
	state.algorithm = SBAlgorithmCreate(&sequence);
	if (state.algorithm == nullptr)
	{
		state.paragraphs.push_back({ 0, text.size(), nullptr });
		return;
	}

	size_t byteOffset = 0;
	size_t codepointOffset = 0;
	while (byteOffset < text.size())
	{
		SBParagraphRef paragraph = SBAlgorithmCreateParagraph(state.algorithm,
			static_cast<SBUInteger>(byteOffset),
			static_cast<SBUInteger>(text.size() - byteOffset), SBLevelDefaultLTR);
		if (paragraph == nullptr) break;
		const size_t length = static_cast<size_t>(SBParagraphGetLength(paragraph));
		if (length == 0)
		{
			SBParagraphRelease(paragraph);
			break;
		}
		const size_t paragraphIndex = state.paragraphs.size();
		state.paragraphs.push_back({ byteOffset, byteOffset + length, paragraph });
		const SBLevel* pLevels = SBParagraphGetLevelsPtr(paragraph);
		while (codepointOffset < codepoints.size()
			&& codepoints[codepointOffset].byteBegin < byteOffset + length)
		{
			FLogicalCodepoint& codepoint = codepoints[codepointOffset++];
			codepoint.paragraphIndex = paragraphIndex;
			codepoint.bidiLevel = pLevels != nullptr
				? pLevels[codepoint.byteBegin - byteOffset]
				: static_cast<uint8_t>(SBParagraphGetBaseLevel(paragraph));
		}
		byteOffset += length;
	}

	if (state.paragraphs.empty())
		state.paragraphs.push_back({ 0, text.size(), nullptr });
	for (; codepointOffset < codepoints.size(); ++codepointOffset)
		codepoints[codepointOffset].paragraphIndex = state.paragraphs.size() - 1;
}

size_t CodepointIndexForCluster(
	const std::vector<FLogicalCodepoint>& codepoints, size_t first, size_t last,
	const std::vector<size_t>& localByteOffsets, size_t cluster)
{
	const auto begin = localByteOffsets.begin();
	const auto end = localByteOffsets.end();
	const auto after = std::upper_bound(begin, end, cluster);
	const size_t relative = after == begin ? 0
		: static_cast<size_t>(std::distance(begin, after - 1));
	return std::min(first + relative, last - 1);
}

bool BuildTextSpan(const std::vector<FTextLayoutRun>& runs,
	const std::vector<FLogicalCodepoint>& codepoints, size_t first, size_t last,
	IFontBackend& backend, float letterSpacing, FVisualSpan& span)
{
	if (first >= last) return false;
	const FLogicalCodepoint& firstCodepoint = codepoints[first];
	const FTextLayoutRun& run = runs[firstCodepoint.runIndex];
	span.byteBegin = firstCodepoint.byteBegin;
	span.byteEnd = codepoints[last - 1].byteEnd;
	span.bidiLevel = firstCodepoint.bidiLevel;

	if (firstCodepoint.inlineImage)
	{
		IFontBackend::FGlyph glyph;
		glyph.texture = run.inlineTexture;
		glyph.uv = run.inlineUv;
		glyph.size = run.inlineSize;
		glyph.bearing = { 0.0f, run.style.fontSize };
		glyph.advance = run.inlineSize.x;
		const float advance = glyph.advance + letterSpacing;
		span.glyphs.push_back({ 0xfffcu, firstCodepoint.textIndex, 1, glyph,
			run.style, {}, advance, true, (span.bidiLevel & 1) != 0 });
		span.glyphs.back().inlineRunIndex = firstCodepoint.runIndex;
		span.glyphs.back().inlineDisplayObject = run.inlineDisplayObject;
		span.width = advance;
		return true;
	}

	std::string text;
	std::vector<size_t> localByteOffsets;
	localByteOffsets.reserve(last - first);
	for (size_t index = first; index < last; ++index)
	{
		localByteOffsets.push_back(text.size());
		CUtf8::Append(codepoints[index].codepoint, text);
	}
	std::vector<IFontBackend::FShapedGlyph> shapedGlyphs;
	const IFontBackend::ETextDirection direction = (span.bidiLevel & 1) != 0
		? IFontBackend::ETextDirection::RightToLeft
		: IFontBackend::ETextDirection::LeftToRight;
	if (backend.ShapeText(run.style.fontFamily.c_str(), run.style.fontSize, text,
		direction, shapedGlyphs) && !shapedGlyphs.empty())
	{
		std::vector<FPendingGlyph> pending;
		pending.reserve(shapedGlyphs.size());
		float width = 0.0f;
		bool complete = true;
		for (const IFontBackend::FShapedGlyph& shaped : shapedGlyphs)
		{
			IFontBackend::FGlyph glyph;
			if (!backend.GetStyledGlyphByIndex(shaped.face, run.style.fontFamily.c_str(),
				run.style.fontSize, shaped.glyphIndex, run.style.bold,
				run.style.italic, glyph))
			{
				complete = false;
				break;
			}
			const size_t sourceIndex = CodepointIndexForCluster(codepoints,
				first, last, localByteOffsets, shaped.cluster);
			const FLogicalCodepoint& source = codepoints[sourceIndex];
			size_t clusterEnd = text.size();
			for (const IFontBackend::FShapedGlyph& candidate : shapedGlyphs)
				if (candidate.cluster > shaped.cluster && candidate.cluster < clusterEnd)
					clusterEnd = candidate.cluster;
			const auto next = std::lower_bound(localByteOffsets.begin(),
				localByteOffsets.end(), clusterEnd);
			const size_t nextRelative = static_cast<size_t>(
				std::distance(localByteOffsets.begin(), next));
			const size_t sourceRelative = sourceIndex - first;
			const size_t textLength = std::max<size_t>(1,
				nextRelative > sourceRelative ? nextRelative - sourceRelative : 1);
			const float advance = std::max(0.0f, shaped.xAdvance) + letterSpacing;
			pending.push_back({ source.codepoint, source.textIndex, textLength, glyph,
				run.style, { shaped.xOffset, -shaped.yOffset }, advance, false,
				(span.bidiLevel & 1) != 0 });
			width += advance;
		}
		if (complete)
		{
			span.glyphs = std::move(pending);
			span.width = width;
			return !span.glyphs.empty();
		}
	}

	auto appendFallback = [&](const FLogicalCodepoint& source)
	{
		IFontBackend::FGlyph glyph;
		if (!backend.GetStyledGlyph(run.style.fontFamily.c_str(), run.style.fontSize,
			source.codepoint, run.style.bold, run.style.italic, glyph))
			return;
		const float advance = glyph.advance + letterSpacing;
		span.glyphs.push_back({ source.codepoint, source.textIndex, 1, glyph,
			run.style, {}, advance, false, (span.bidiLevel & 1) != 0 });
		span.width += advance;
	};
	if ((span.bidiLevel & 1) != 0)
	{
		for (size_t index = last; index-- > first;) appendFallback(codepoints[index]);
	}
	else
	{
		for (size_t index = first; index < last; ++index) appendFallback(codepoints[index]);
	}
	return !span.glyphs.empty();
}

bool BuildToken(const std::vector<FTextLayoutRun>& runs,
	const std::vector<FLogicalCodepoint>& codepoints, size_t first, size_t last,
	IFontBackend& backend, float letterSpacing, FToken& token)
{
	if (first >= last) return false;
	token.paragraphIndex = codepoints[first].paragraphIndex;
	bool appended = false;
	size_t spanBegin = first;
	while (spanBegin < last)
	{
		const FLogicalCodepoint& initial = codepoints[spanBegin];
		const bool whitespace = IsLineWhitespace(initial.codepoint);
		size_t spanEnd = spanBegin + 1;
		while (spanEnd < last)
		{
			const FLogicalCodepoint& current = codepoints[spanEnd];
			if (current.runIndex != initial.runIndex
				|| current.bidiLevel != initial.bidiLevel
				|| current.inlineImage != initial.inlineImage
				|| IsLineWhitespace(current.codepoint) != whitespace)
				break;
			++spanEnd;
		}
		FVisualSpan span;
		if (BuildTextSpan(runs, codepoints, spanBegin, spanEnd, backend,
			letterSpacing, span))
		{
			token.width += span.width;
			token.spans.push_back(std::move(span));
			appended = true;
		}
		spanBegin = spanEnd;
	}
	return appended;
}

void AppendLogicalSpans(const std::vector<FToken>& tokens, const FLogicalLine& line,
	std::vector<const FVisualSpan*>& output)
{
	for (size_t tokenIndex : line.tokenIndices)
		for (const FVisualSpan& span : tokens[tokenIndex].spans) output.push_back(&span);
}

void OrderLineSpans(const std::vector<FToken>& tokens, const FLogicalLine& line,
	const FBidiState& bidi, std::vector<const FVisualSpan*>& output)
{
	output.clear();
	std::vector<const FVisualSpan*> logical;
	AppendLogicalSpans(tokens, line, logical);
	if (logical.empty()) return;
	const size_t paragraphIndex = tokens[line.tokenIndices.front()].paragraphIndex;
	if (paragraphIndex >= bidi.paragraphs.size()
		|| bidi.paragraphs[paragraphIndex].paragraph == nullptr)
	{
		output = std::move(logical);
		return;
	}
	const size_t byteBegin = logical.front()->byteBegin;
	const size_t byteEnd = logical.back()->byteEnd;
	if (byteBegin >= byteEnd)
	{
		output = std::move(logical);
		return;
	}
	SBLineRef bidiLine = SBParagraphCreateLine(bidi.paragraphs[paragraphIndex].paragraph,
		static_cast<SBUInteger>(byteBegin), static_cast<SBUInteger>(byteEnd - byteBegin));
	if (bidiLine == nullptr)
	{
		output = std::move(logical);
		return;
	}
	const SBUInteger runCount = SBLineGetRunCount(bidiLine);
	const SBRun* pRuns = SBLineGetRunsPtr(bidiLine);
	std::vector<bool> used(logical.size(), false);
	for (SBUInteger runIndex = 0; runIndex < runCount; ++runIndex)
	{
		const size_t runBegin = static_cast<size_t>(pRuns[runIndex].offset);
		const size_t runEnd = runBegin + static_cast<size_t>(pRuns[runIndex].length);
		std::vector<size_t> matches;
		for (size_t spanIndex = 0; spanIndex < logical.size(); ++spanIndex)
		{
			const FVisualSpan& span = *logical[spanIndex];
			if (!used[spanIndex] && span.byteBegin >= runBegin && span.byteEnd <= runEnd)
				matches.push_back(spanIndex);
		}
		std::sort(matches.begin(), matches.end(), [&](size_t lhs, size_t rhs)
		{
			return (pRuns[runIndex].level & 1) != 0
				? logical[lhs]->byteBegin > logical[rhs]->byteBegin
				: logical[lhs]->byteBegin < logical[rhs]->byteBegin;
		});
		for (size_t spanIndex : matches)
		{
			used[spanIndex] = true;
			output.push_back(logical[spanIndex]);
		}
	}
	for (size_t index = 0; index < logical.size(); ++index)
		if (!used[index]) output.push_back(logical[index]);
	SBLineRelease(bidiLine);
}
}

bool CTextLayout::Build(const std::vector<FTextLayoutRun>& runs, IFontBackend& backend,
	float maximumWidth, bool singleLine, float letterSpacing, float lineSpacing,
	FTextLayoutResult& output)
{
	output.glyphs.clear();
	output.lines.clear();
	output.height = 0.0f;
	std::string bidiText;
	std::vector<FLogicalCodepoint> codepoints;
	size_t textIndex = 0;
	for (size_t runIndex = 0; runIndex < runs.size(); ++runIndex)
	{
		const FTextLayoutRun& run = runs[runIndex];
		if ((run.inlineTexture != 0 || run.inlineDisplayObject)
			&& run.inlineSize.x > 0.0f && run.inlineSize.y > 0.0f)
		{
			const size_t byteBegin = bidiText.size();
			CUtf8::Append(0xfffc, bidiText);
			codepoints.push_back({ 0xfffcu, textIndex++, byteBegin, bidiText.size(),
				runIndex, 0, 0, true });
			continue;
		}
		for (size_t offset = 0; offset < run.text.size();)
		{
			uint32_t codepoint = CUtf8::DecodeNext(run.text, offset);
			if (singleLine && (codepoint == '\r' || codepoint == '\n')) codepoint = ' ';
			const size_t byteBegin = bidiText.size();
			CUtf8::Append(codepoint, bidiText);
			codepoints.push_back({ codepoint, textIndex++, byteBegin, bidiText.size(),
				runIndex, 0, 0, false });
		}
	}
	if (codepoints.empty()) return false;

	FBidiState bidi;
	ResolveBidi(bidiText, codepoints, bidi);
	std::vector<FToken> tokens;
	bool hasGlyph = false;
	auto appendToken = [&](size_t first, size_t last)
	{
		if (first >= last) return;
		FToken token;
		hasGlyph |= BuildToken(runs, codepoints, first, last, backend,
			letterSpacing, token);
		if (!token.spans.empty()) tokens.push_back(std::move(token));
	};
	size_t segmentBegin = 0;
	for (size_t index = 0; index < codepoints.size(); ++index)
	{
		const uint32_t codepoint = codepoints[index].codepoint;
		if (!singleLine && codepoint == '\r')
		{
			appendToken(segmentBegin, index);
			segmentBegin = index + 1;
			continue;
		}
		if (!singleLine && codepoint == '\n')
		{
			appendToken(segmentBegin, index);
			FToken mandatory;
			mandatory.paragraphIndex = codepoints[index].paragraphIndex;
			mandatory.mandatoryBreak = true;
			tokens.push_back(std::move(mandatory));
			segmentBegin = index + 1;
			continue;
		}
		if (CLineBreaker::CanBreakAfter(codepoint))
		{
			appendToken(segmentBegin, index + 1);
			segmentBegin = index + 1;
		}
	}
	appendToken(segmentBegin, codepoints.size());
	if (!hasGlyph) return false;

	std::vector<FLogicalLine> logicalLines(1);
	for (size_t tokenIndex = 0; tokenIndex < tokens.size(); ++tokenIndex)
	{
		const FToken& token = tokens[tokenIndex];
		if (token.mandatoryBreak)
		{
			logicalLines.emplace_back();
			continue;
		}
		FLogicalLine* pLine = &logicalLines.back();
		if (!singleLine && maximumWidth > 0.0f && !pLine->tokenIndices.empty()
			&& pLine->width + token.width > maximumWidth)
		{
			logicalLines.emplace_back();
			pLine = &logicalLines.back();
		}
		pLine->tokenIndices.push_back(tokenIndex);
		pLine->width += token.width;
	}

	output.lines.resize(logicalLines.size(), { 0.0f, 1.0f, 0.0f });
	std::vector<const FVisualSpan*> orderedSpans;
	for (size_t lineIndex = 0; lineIndex < logicalLines.size(); ++lineIndex)
	{
		const FLogicalLine& logicalLine = logicalLines[lineIndex];
		if (!logicalLine.tokenIndices.empty())
			OrderLineSpans(tokens, logicalLine, bidi, orderedSpans);
		else
			orderedSpans.clear();
		float penX = 0.0f;
		for (const FVisualSpan* pSpan : orderedSpans)
		{
			for (const FPendingGlyph& pending : pSpan->glyphs)
			{
				FPlacedTextGlyph placed;
				placed.glyph = pending.glyph;
				placed.style = pending.style;
				placed.codepoint = pending.codepoint;
				placed.textIndex = pending.textIndex;
				placed.textLength = pending.textLength;
				placed.x = penX;
				placed.shapingOffset = pending.shapingOffset;
				placed.advance = pending.advance;
				placed.inlineImage = pending.inlineImage;
				placed.rightToLeft = pending.rightToLeft;
				placed.inlineRunIndex = pending.inlineRunIndex;
				placed.inlineDisplayObject = pending.inlineDisplayObject;
				placed.line = lineIndex;
				output.glyphs.push_back(std::move(placed));
				penX += pending.advance;
				output.lines[lineIndex].baseline = std::max(output.lines[lineIndex].baseline,
					backend.GetAscent(pending.style.fontFamily.c_str(), pending.style.fontSize));
				output.lines[lineIndex].height = std::max(output.lines[lineIndex].height,
					std::max(pending.glyph.size.y, backend.GetLineHeight(
						pending.style.fontFamily.c_str(), pending.style.fontSize)) + lineSpacing);
			}
		}
		output.lines[lineIndex].width = penX;
	}

	float y = 0.0f;
	for (size_t lineIndex = 0; lineIndex < output.lines.size(); ++lineIndex)
	{
		FTextLayoutLine& line = output.lines[lineIndex];
		for (FPlacedTextGlyph& glyph : output.glyphs)
			if (glyph.line == lineIndex)
			{
				glyph.y = y;
				glyph.baseline = line.baseline;
				if (!glyph.inlineImage && glyph.glyph.size.y > 0.0f)
				{
					const float top = glyph.baseline + glyph.shapingOffset.y - glyph.glyph.bearing.y;
					const float bottom = top + glyph.glyph.size.y;
					if (!line.hasVisualBounds)
					{
						line.visualTop = top;
						line.visualBottom = bottom;
						line.hasVisualBounds = true;
					}
					else
					{
						line.visualTop = std::min(line.visualTop, top);
						line.visualBottom = std::max(line.visualBottom, bottom);
					}
				}
			}
		y += line.height;
	}
	output.height = y;
	return true;
}
}
