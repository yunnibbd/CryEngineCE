#include "UBBParser.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>

namespace Cry::FairyGUI
{
namespace
{
struct FStyleFrame
{
	std::string tag;
	FUBBStyle style;
	std::string link;
};

void AppendText(FUBBDocument& document, const std::string& text,
	const FUBBStyle& style, const std::string& link)
{
	if (text.empty()) return;
	document.plainText += text;
	if (!document.runs.empty())
	{
		FUBBRun& last = document.runs.back();
		if (last.type == EUBBRunType::Text && last.link == link
			&& last.style.color.r == style.color.r && last.style.color.g == style.color.g
			&& last.style.color.b == style.color.b && last.style.color.a == style.color.a
			&& last.style.font == style.font && last.style.size == style.size
			&& last.style.alignment == style.alignment && last.style.bold == style.bold
			&& last.style.italic == style.italic && last.style.underline == style.underline)
		{
			last.text += text;
			return;
		}
	}
	document.runs.push_back({ EUBBRunType::Text, text, link, style });
}
}

std::string CUBBParser::Lower(std::string value)
{
	std::transform(value.begin(), value.end(), value.begin(),
		[](unsigned char character) { return static_cast<char>(std::tolower(character)); });
	return value;
}

bool CUBBParser::ParseColor(const std::string& value, FColor& outColor)
{
	std::string text = value;
	if (!text.empty() && text[0] == '#') text.erase(text.begin());
	if (text.size() != 6 && text.size() != 8) return false;
	char* pEnd = nullptr;
	const unsigned long encoded = std::strtoul(text.c_str(), &pEnd, 16);
	if (pEnd == nullptr || *pEnd != '\0') return false;
	if (text.size() == 6)
	{
		outColor = { ((encoded >> 16) & 0xffu) / 255.0f,
			((encoded >> 8) & 0xffu) / 255.0f, (encoded & 0xffu) / 255.0f, 1.0f };
	}
	else
	{
		outColor = { ((encoded >> 24) & 0xffu) / 255.0f,
			((encoded >> 16) & 0xffu) / 255.0f, ((encoded >> 8) & 0xffu) / 255.0f,
			(encoded & 0xffu) / 255.0f };
	}
	return true;
}

FUBBDocument CUBBParser::Parse(const std::string& source, const FUBBStyle& baseStyle) const
{
	FUBBDocument document;
	std::vector<FStyleFrame> stack{ { {}, baseStyle, {} } };
	size_t cursor = 0;
	while (cursor < source.size())
	{
		const size_t open = source.find('[', cursor);
		if (open == std::string::npos)
		{
			AppendText(document, source.substr(cursor), stack.back().style, stack.back().link);
			break;
		}
		AppendText(document, source.substr(cursor, open - cursor), stack.back().style, stack.back().link);
		const size_t close = source.find(']', open + 1);
		if (close == std::string::npos)
		{
			AppendText(document, source.substr(open), stack.back().style, stack.back().link);
			break;
		}
		std::string token = source.substr(open + 1, close - open - 1);
		const bool ending = !token.empty() && token[0] == '/';
		if (ending) token.erase(token.begin());
		const size_t equals = token.find('=');
		const std::string tag = Lower(token.substr(0, equals));
		const std::string attribute = equals == std::string::npos ? std::string() : token.substr(equals + 1);

		if (ending)
		{
			auto found = std::find_if(stack.rbegin(), stack.rend(),
				[&tag](const FStyleFrame& frame) { return frame.tag == tag; });
			if (found == stack.rend())
				AppendText(document, source.substr(open, close - open + 1), stack.back().style, stack.back().link);
			else
				stack.erase((found + 1).base(), stack.end());
			cursor = close + 1;
			continue;
		}

		if (tag == "img")
		{
			const size_t imageEnd = source.find("[/img]", close + 1);
			if (imageEnd == std::string::npos)
			{
				AppendText(document, source.substr(open, close - open + 1), stack.back().style, stack.back().link);
				cursor = close + 1;
				continue;
			}
			const std::string imageUrl = source.substr(close + 1, imageEnd - close - 1);
			document.plainText += "\xef\xbf\xbc";
			document.runs.push_back({ EUBBRunType::Image, imageUrl, stack.back().link, stack.back().style });
			cursor = imageEnd + 6;
			continue;
		}

		FStyleFrame frame = stack.back();
		frame.tag = tag;
		bool recognized = true;
		if (tag == "b") frame.style.bold = true;
		else if (tag == "i") frame.style.italic = true;
		else if (tag == "u") frame.style.underline = true;
		else if (tag == "color") recognized = ParseColor(attribute, frame.style.color);
		else if (tag == "font") frame.style.font = attribute;
		else if (tag == "size")
		{
			char* pEnd = nullptr;
			frame.style.size = std::strtof(attribute.c_str(), &pEnd);
			recognized = pEnd != nullptr && *pEnd == '\0' && frame.style.size > 0.0f;
		}
		else if (tag == "align")
		{
			const std::string value = Lower(attribute);
			frame.style.alignment = value == "center" ? 1 : value == "right" ? 2 : 0;
		}
		else if (tag == "url") frame.link = attribute;
		else recognized = false;

		if (recognized) stack.push_back(std::move(frame));
		else AppendText(document, source.substr(open, close - open + 1), stack.back().style, stack.back().link);
		cursor = close + 1;
	}
	return document;
}
}
