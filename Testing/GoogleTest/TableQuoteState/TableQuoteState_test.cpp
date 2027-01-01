#include "pch.h"
#include <gtest/gtest.h>
#include <string>
#include <vector>
#include "TableQuoteState.h"

namespace
{
	using Rows = std::vector<std::vector<std::string>>;

	// Split a text into rows and values in the same way as the table compare
	Rows Split(const std::string& text, char delimiter = ',')
	{
		Rows rows{ { "" } };
		TableQuoteState quoteState(delimiter, '"');
		for (char ch : text)
		{
			const bool inQuote = quoteState.Next(ch);
			if (!inQuote && ch == delimiter)
				rows.back().push_back("");
			else if (!inQuote && ch == '\n')
				rows.push_back({ "" });
			else
				rows.back().back() += ch;
		}
		return rows;
	}

	TEST(TableQuoteState, QuotedValues)
	{
		EXPECT_EQ((Rows{ { "a", R"("b,c")", "d" } }), Split(R"(a,"b,c",d)"));
		EXPECT_EQ((Rows{ { "\"a\nb\"", "c" }, { "d" } }), Split("\"a\nb\",c\nd"));
		EXPECT_EQ((Rows{ { R"("say ""hi, all""")", "x" } }), Split(R"("say ""hi, all""",x)"));
		EXPECT_EQ((Rows{ { R"("")", R"("""")", R"(""",""")", "x" } }), Split(R"("","""",""",""",x)"));
		EXPECT_EQ((Rows{ { "a", "\"b\nc" } }), Split("a,\"b\nc"));
		EXPECT_EQ((Rows{ { "a" }, { R"("b,c")", "d" } }), Split("a\n\"b,c\",d"));
	}

	TEST(TableQuoteState, QuotesInsideValues)
	{
		EXPECT_EQ((Rows{ { "1", "5\" pipe" }, { "2", "6\" pipe" } }), Split("1,5\" pipe\n2,6\" pipe"));
		EXPECT_EQ((Rows{ { "a\"b", "c\"d", "efg" } }), Split("a\"b,c\"d,efg"));
		EXPECT_EQ((Rows{ { "a\"\"b", "c" }, { "d\"" }, { "e" } }), Split("a\"\"b,c\nd\"\ne"));
		EXPECT_EQ((Rows{ { R"("a"b"c)", "d" } }), Split(R"("a"b"c,d)"));
		EXPECT_EQ((Rows{ { R"("a" "b)", "c" }, { "d", "e" } }), Split("\"a\" \"b,c\nd,e"));
	}

	TEST(TableQuoteState, SpacesBeforeQuote)
	{
		EXPECT_EQ((Rows{ { "a", R"( "b,c")", "d" } }), Split(R"(a, "b,c",d)"));
		EXPECT_EQ((Rows{ { "\t \"a,b\" ", "c" } }), Split("\t \"a,b\" ,c"));
		EXPECT_EQ((Rows{ { "a", " b\"c", "d" } }), Split("a, b\"c,d"));
	}

	TEST(TableQuoteState, Delimiters)
	{
		EXPECT_EQ((Rows{ { "\"a\tb\"", "c\"", "d" } }), Split("\"a\tb\"\tc\"\td", '\t'));
		EXPECT_EQ((Rows{ { "a,\"b", "\"c|d\"" } }), Split("a,\"b|\"c|d\"", '|'));
	}

}  // namespace
