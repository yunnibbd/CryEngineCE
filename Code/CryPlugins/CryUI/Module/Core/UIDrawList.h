#pragma once

#include "UIDrawElement.h"

namespace CryUI
{

class FDrawList
{
public:
	void Reset()
	{
		m_elements.clear();
		m_clipStack.clear();
	}

	void Add(const FDrawElement& e)
	{
		FDrawElement copy = e;

		if (!m_clipStack.empty())
		{
			const FRect stackClip = m_clipStack.back();

			if (copy.hasClipRect)
			{
				FRect out;
				if (IntersectRects(copy.clipRect, stackClip, out))
				{
					copy.clipRect = out;
					copy.hasClipRect = true;
				}
				else
				{
					copy.clipRect = FRect(0, 0, 0, 0);
					copy.hasClipRect = true;
				}
			}
			else
			{
				copy.hasClipRect = true;
				copy.clipRect = stackClip;
			}
		}

		m_elements.push_back(copy);
	}

	void PushClipRect(const FRect& rect)
	{
		if (m_clipStack.empty())
		{
			m_clipStack.push_back(rect);
			return;
		}

		FRect out;
		if (IntersectRects(m_clipStack.back(), rect, out))
		{
			m_clipStack.push_back(out);
		}
		else
		{
			m_clipStack.push_back(FRect(0, 0, 0, 0));
		}
	}

	void PopClipRect()
	{
		if (!m_clipStack.empty())
		{
			m_clipStack.pop_back();
		}
	}

	bool HasClipRect() const
	{
		return !m_clipStack.empty();
	}

	FRect GetCurrentClipRect() const
	{
		if (!m_clipStack.empty())
		{
			return m_clipStack.back();
		}
		return FRect();
	}

	const std::vector<FDrawElement>& GetElements() const
	{
		return m_elements;
	}

private:
	static bool IntersectRects(const FRect& a, const FRect& b, FRect& out)
	{
		const float x0 = std::max(a.x, b.x);
		const float y0 = std::max(a.y, b.y);
		const float x1 = std::min(a.x + a.w, b.x + b.w);
		const float y1 = std::min(a.y + a.h, b.y + b.h);

		if (x1 <= x0 || y1 <= y0)
		{
			out = FRect(0, 0, 0, 0);
			return false;
		}

		out = FRect(x0, y0, x1 - x0, y1 - y0);
		return true;
	}

private:
	std::vector<FDrawElement> m_elements;
	std::vector<FRect> m_clipStack;
};

}