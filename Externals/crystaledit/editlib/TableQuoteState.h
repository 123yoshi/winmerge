/**
 * @file  TableQuoteState.h
 *
 * @brief Declaration for TableQuoteState class.
 */

#pragma once

/**
 * @brief Tells which characters of a table line are inside quotes.
 *
 * Pass the characters of the line to Next() from left to right. A quote opens
 * a quoted part only at the start of a value, so the quotes in `5" pipe` and
 * `say "hi"` are ordinary characters.
 */
class TableQuoteState
{
public:
	TableQuoteState(int delimiter, int quote)
		: m_delimiter(delimiter), m_quote(quote), m_state(State::ValueStart) {}

	bool IsInQuote() const { return m_state == State::InQuote; }

	/**
	 * @brief Move past one character.
	 * @return true if the position after the character is inside quotes.
	 */
	bool Next(int ch)
	{
		if (m_state == State::InQuote)
		{
			if (ch == m_quote)
				m_state = State::QuoteClosed;
		}
		else if (ch == m_quote && m_state != State::InValue)
			m_state = State::InQuote; // also the second quote of ""
		else if (ch == m_delimiter || ch == '\r' || ch == '\n')
			m_state = State::ValueStart;
		else if (m_state != State::ValueStart || (ch != ' ' && ch != '\t')) // spaces may precede the opening quote
			m_state = State::InValue;
		return IsInQuote();
	}

private:
	enum class State { ValueStart, InQuote, QuoteClosed, InValue };
	int m_delimiter;
	int m_quote;
	State m_state;
};
