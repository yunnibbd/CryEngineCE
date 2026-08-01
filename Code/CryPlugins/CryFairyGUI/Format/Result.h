#pragma once

#include "FuiError.h"

#include <utility>

namespace Cry::FairyGUI::Format
{
template<typename TValue>
class TResult
{
public:
	static TResult Success(TValue value)
	{
		TResult result;
		result.m_succeeded = true;
		result.m_value = std::move(value);
		return result;
	}

	static TResult Failure(FFuiError error)
	{
		TResult result;
		result.m_error = std::move(error);
		return result;
	}

	explicit operator bool() const { return m_succeeded; }
	bool Succeeded() const { return m_succeeded; }
	bool Failed() const { return !m_succeeded; }

	TValue& Value() { return m_value; }
	const TValue& Value() const { return m_value; }
	TValue&& TakeValue() { return std::move(m_value); }

	FFuiError& Error() { return m_error; }
	const FFuiError& Error() const { return m_error; }

private:
	bool m_succeeded = false;
	TValue m_value{};
	FFuiError m_error;
};

template<>
class TResult<void>
{
public:
	static TResult Success()
	{
		TResult result;
		result.m_succeeded = true;
		return result;
	}

	static TResult Failure(FFuiError error)
	{
		TResult result;
		result.m_error = std::move(error);
		return result;
	}

	explicit operator bool() const { return m_succeeded; }
	bool Succeeded() const { return m_succeeded; }
	bool Failed() const { return !m_succeeded; }

	FFuiError& Error() { return m_error; }
	const FFuiError& Error() const { return m_error; }

private:
	bool m_succeeded = false;
	FFuiError m_error;
};
}
