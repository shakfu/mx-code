// SPDX-License-Identifier: MIT
#include "markdown_syntax.h"
#include "mxcode/core/palette.h"
#include "test.h"

#include <random>

using namespace mxc;

/* One letter per byte: the role of each byte of `line`. */
static std::string roles(const std::string &text, int line = 0) {
	mxmd::MarkdownSyntax s;
	s.update(text, 1);
	std::string o;
	for (const Token &t : s.tokens(line)) {
		const char c = t.role == RoleText       ? '.'
					   : t.role == RoleKeyword  ? 'h'
					   : t.role == RoleSpecial  ? 'b'
					   : t.role == RoleBuiltin  ? 'i'
					   : t.role == RoleString   ? 'c'
					   : t.role == RoleMeta     ? 'm'
					   : t.role == RoleType     ? 'l'
					   : t.role == RoleOperator ? 'o'
					   : t.role == RoleNumber   ? 't'
					   : t.role == RoleComment  ? 'q'
					   : t.role == RoleEscape   ? 'e'
												: '?';
		CHECK_EQ(t.col, (int)o.size()); /* no gaps */
		CHECK(t.length > 0);
		o += std::string((size_t)t.length, c);
	}
	return o;
}
static void is(const std::string &line, const char *want) { CHECK_EQ(roles(line), std::string(want)); }

TEST(headings) {
	is("# a", "hhh");
	is("### a `b`", "hhhhhhccc");
	is("#a", "..");
	is("####### a", ".........");
}

TEST(emphasis) {
	is("a *b* c", "..iii..");
	is("**b** _c_", "bbbbb.iii");
	is("~~b~~", "qqqqq");
	is("*a **b** c*", "iiibbbbbiii");
	is("a_b_c 2 * 3 * 4", "...............");
	is("**open", "......");
	is("\\*a\\*", "ee.ee");
}

TEST(code_spans) {
	is("`a*b*`", "cccccc");
	is("``a`b``", "ccccccc");
	is("`open *a*", "......iii");
}

TEST(links) {
	is("[a](b)", "lllmmm");
	is("![a](b) c", "llllmmm..");
	is("[![a](b)](c)", "lllllmmmlmmm");
	is("[a] b", ".....");
	is("[a]: b", "llllmm");
	is("x[^1]", ".llll");
	is("see http://a.b.", "....mmmmmmmmmm.");
	is("<http://a>", "mmmmmmmmmm");
}

TEST(pairs_differ_in_every_color_theme) {
	mxmd::MarkdownSyntax s;
	s.update("**b** *i*\n[a](b)", 1);
	const int strong = s.tokens(0)[0].role, em = s.tokens(0)[2].role;
	const int link = s.tokens(1)[0].role, url = s.tokens(1)[1].role;
	auto same = [](const Color &a, const Color &b) { return a.r == b.r && a.g == b.g && a.b == b.b; };
	for (int i = 0; i < theme_count(); ++i) {
		const Theme &t = theme_at(i);
		if (t.name == "nocolor")
			continue;
		CHECK(!same(t.colors[strong], t.colors[em]));
		CHECK(!same(t.colors[link], t.colors[url]));
	}
}

TEST(lists_quotes_and_rules) {
	is("- a", "o..");
	is("12. a", "ooo..");
	is("- [x] *a*", "o.ttt.iii");
	is("> - a", "q.o..");
	is("> [!NOTE]", "q.mmmmmmm");
	is("---", "qqq");
	is("* * *", "qqqqq");
	is("-a", "..");
}

TEST(tables) {
	is("|a|*b*|", "o.oiiio");
	is("|-|:-:|", "ooooooo");
	is("|a\\|b|", "o.ee.o");
}

TEST(fences) {
	const std::string t = "```c\n# a\n~~~\n```\n# b";
	CHECK_EQ(roles(t, 0), std::string("mmmm"));
	CHECK_EQ(roles(t, 1), std::string("ccc"));
	CHECK_EQ(roles(t, 2), std::string("ccc"));
	CHECK_EQ(roles(t, 3), std::string("mmm"));
	CHECK_EQ(roles(t, 4), std::string("hhh"));
	CHECK_EQ(roles("````\n```\n# a", 2), std::string("ccc")); /* a shorter fence does not close */
	CHECK_EQ(roles("> ```\n> # a\n# b", 1), std::string("ccccc"));
	CHECK_EQ(roles("> ```\n> # a\n# b", 2), std::string("hhh")); /* ends with the quote */
	CHECK_EQ(roles("- ```\n  a\n  ```\n# b", 3), std::string("hhh"));
	CHECK_EQ(roles("```\r\na\r\n```\r\n# b", 3), std::string("hhh"));
}

TEST(an_edit_recolors_the_lines_after_it) {
	mxmd::MarkdownSyntax s;
	s.update("a\n# b", 1);
	CHECK_EQ(s.tokens(1)[0].role, (int)RoleKeyword);
	s.update("```\n# b", 2);
	CHECK_EQ(s.tokens(1)[0].role, (int)RoleString);
	CHECK(s.tokens(2).empty());
}

TEST(any_text_is_covered) {
	std::mt19937 rng(1);
	const std::string marks = "*_~`[]()!<>|\\#->+1. x:h\n\xc3\xa9";
	for (int n = 0; n < 3000; ++n) {
		std::string t;
		for (int i = 0; i < 40; ++i)
			t += marks[rng() % marks.size()];
		mxmd::MarkdownSyntax s;
		s.update(t, 1);
		for (int l = 0; l < s.line_count(); ++l)
			CHECK_EQ((int)roles(t, l).size(), s.line_end(l) - s.line_start(l));
	}
}

TEST(long_lines_of_markers) {
	for (const char *unit : {"*a ", "[", "`` ` ", "*_", "**a *b ", "> ", "- ", "[a]("}) {
		std::string t;
		while (t.size() < 20000)
			t += unit;
		CHECK_EQ(roles(t).size(), t.size());
	}
}
