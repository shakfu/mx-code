// SPDX-License-Identifier: MIT
#include "markdown_pairs.h"
#include "test.h"

using std::string;

/* Types `keys` (\b = backspace) at the `|` of `text`; `^` is the anchor of a selection. */
static string type(string text, const string &keys) {
	size_t a = text.find('^');
	if (a != string::npos)
		text.erase(a, 1);
	const size_t c = text.find('|');
	text.erase(c, 1);
	if (a == string::npos)
		a = c;
	else if (a > c)
		--a;
	mxc::Editor ed(text);
	ed.select((int)a, (int)c);
	for (char k : keys) {
		if (k == '\b') {
			if (!mxmd::backspace_marker(ed))
				ed.backspace(true, false, 4);
		} else if (!mxmd::type_marker(ed, (unsigned char)k))
			ed.type_char((unsigned char)k, true);
	}
	string o = ed.text();
	const int lo = ed.sel_start(), hi = ed.sel_end();
	if (lo == hi)
		return o.insert((size_t)lo, "|");
	return o.insert((size_t)hi, "]").insert((size_t)lo, "[");
}

TEST(pairs_wrap_selection) {
	CHECK_EQ(type("a ^word| b", "*"), string("a *[word]* b"));
	CHECK_EQ(type("a |word^ b", "**"), string("a **[word]** b"));
	CHECK_EQ(type("^word|", "`"), string("`[word]`"));
	CHECK_EQ(type("^word|", "~~"), string("~~[word]~~"));
	CHECK_EQ(type("^word|", "_"), string("_[word]_"));
}

TEST(pairs_typed_through) {
	CHECK_EQ(type("a |", "*b*"), string("a *b*|"));
	CHECK_EQ(type("a |", "**b**"), string("a **b**|"));
	CHECK_EQ(type("a |", "**b.**"), string("a **b.**|"));
	CHECK_EQ(type("a |", "_b_"), string("a _b_|"));
	CHECK_EQ(type("|", "__b__"), string("__b__|"));
	CHECK_EQ(type("|", "`b c`"), string("`b c`|"));
	CHECK_EQ(type("a |", "~~b~~"), string("a ~~b~~|"));
	CHECK_EQ(type("a |", "**_b_**"), string("a **_b_**|"));
	CHECK_EQ(type("a |", "_**b**_"), string("a _**b**_|"));
	CHECK_EQ(type("a (|)", "*b*"), string("a (*b*|)"));
	CHECK_EQ(type("|", "**b**"), string("**b**|"));
}

TEST(pairs_wait_for_the_word) {
	CHECK_EQ(type("a |", "*"), string("a *|"));
	CHECK_EQ(type("a |", "**"), string("a **|"));
	CHECK_EQ(type("a |", "`"), string("a `|"));
	CHECK_EQ(type("2 |", "*w"), string("2 *w|*"));
	CHECK_EQ(type("a |", "**w"), string("a **w|**"));
	CHECK_EQ(type("a |", "**_w"), string("a **_w|_**"));
	CHECK_EQ(type("a |", "***w***"), string("a ***w***|"));
	CHECK_EQ(type("a |", "**3"), string("a **3|**"));
	CHECK_EQ(type("a |", "`$x"), string("a `$x|`"));
	CHECK_EQ(type("a |", "``w``"), string("a ``w``|"));
	CHECK_EQ(type("|", "*w"), string("*w|*"));
	CHECK_EQ(type("|", "~~w"), string("~~w|~~"));
	CHECK_EQ(type("a **b| c**", " _d"), string("a **b _d|_ c**"));
	mxc::Editor ed("*");
	ed.select(1, 1);
	CHECK(mxmd::type_marker(ed, 0xE9));
	CHECK_EQ(ed.text(), string("*\xC3\xA9*"));
	CHECK_EQ(ed.caret(), 3);
}

TEST(pairs_not_for_other_uses) {
	CHECK_EQ(type("|", "* item"), string("* item|"));
	CHECK_EQ(type("> |", "* item"), string("> * item|"));
	CHECK_EQ(type("|", "- * x"), string("- * x|"));
	CHECK_EQ(type("2 |", "* 3"), string("2 * 3|"));
	CHECK_EQ(type("2 |", "*3"), string("2 *3|"));
	CHECK_EQ(type("|", "2*x"), string("2*x|"));
	CHECK_EQ(type("|", "a_b_c"), string("a_b_c|"));
	CHECK_EQ(type("|", "~/path ~me ~5"), string("~/path ~me ~5|"));
	CHECK_EQ(type("a |word", "*"), string("a *|word"));
	CHECK_EQ(type("a |*word*", "*"), string("a *|*word*"));
	CHECK_EQ(type("a |_word_", "*"), string("a *|_word_"));
	CHECK_EQ(type("a \\|", "*w"), string("a \\*w|"));
	CHECK_EQ(type("|", "`a * b*c`"), string("`a * b*c`|"));
}

TEST(pairs_fences_and_rules) {
	CHECK_EQ(type("|", "```js"), string("```js|"));
	CHECK_EQ(type("|", "~~~js"), string("~~~js|"));
	CHECK_EQ(type("|", "a\b---"), string("---|"));
}

TEST(pairs_backspace) {
	CHECK_EQ(type("a |", "*w\b"), string("a *|*"));
	CHECK_EQ(type("a |", "*w\bx"), string("a *x|*"));
	CHECK_EQ(type("a |", "*w\b\b"), string("a |"));
	CHECK_EQ(type("a |", "**w\b\b"), string("a *|*"));
	CHECK_EQ(type("a |", "`w\b\b"), string("a |"));
	CHECK_EQ(type("a *b*|", "\b"), string("a *b|"));
}

TEST(pairs_undo) {
	mxc::Editor ed("a *");
	ed.select(3, 3);
	CHECK(mxmd::type_marker(ed, 'w'));
	CHECK_EQ(ed.text(), string("a *w*"));
	CHECK(ed.undo());
	CHECK_EQ(ed.text(), string("a *"));
}
