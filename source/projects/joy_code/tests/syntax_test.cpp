// SPDX-License-Identifier: MIT
/* syntax_test.cpp -- JoySyntax and the vocabulary, both dialects. */

#include "test.h"

#include "joy_syntax.h"

#include "mxcode/core/palette.h"

#include <fstream>
#include <sstream>

using namespace joyc;
using namespace mxc;

/* Role of the byte at `col` on `line`. */
static int role_at(JoySyntax &s, int line, int col) {
	for (const Token &t : s.tokens(line))
		if (col >= t.col && col < t.col + t.length)
			return t.role;
	return -1;
}

/* Role of the first occurrence of `needle` on `line`. */
static int role_of(JoySyntax &s, int line, const std::string &needle) {
	int ls = 0;
	for (int l = 0, i = 0; l < line; ++i)
		if (s.text()[(size_t)i] == '\n')
			++l, ls = i + 1;
	const size_t k = s.text().find(needle, (size_t)ls);
	return k == std::string::npos ? -1 : role_at(s, line, (int)k - ls);
}

static JoySyntax &with(JoySyntax &s, const std::string &text) {
	static int rev = 0;
	s.update(text, ++rev);
	return s;
}

static std::string span_text(const JoySyntax &s, EvalSpan sp) {
	return sp.has_value() ? s.text().substr((size_t)sp.start, (size_t)(sp.end - sp.start)) : "<none>";
}

static int offset_of(const JoySyntax &s, const std::string &needle) { return (int)s.text().find(needle); }

static std::string read(const std::string &path) {
	std::ifstream f(path);
	std::ostringstream ss;
	ss << f.rdbuf();
	return ss.str();
}

/* --- dialects and vocabulary ---------------------------------------------- */

TEST(dialect_names) {
	Dialect d = DialectJoy;
	CHECK(dialect_find("dsp", &d));
	CHECK_EQ(d, DialectDsp);
	CHECK(dialect_find("joy", &d));
	CHECK_EQ(d, DialectJoy);
	CHECK(!dialect_find("python", &d));
	CHECK(dialect_for_path("/a/b/drums.DSP", &d) && d == DialectDsp);
	CHECK(dialect_for_path("x.joy", &d) && d == DialectJoy);
	CHECK(!dialect_for_path("notes.txt", &d));
	CHECK(!dialect_for_path("/a.dsp/joy", &d));
	CHECK(!dialect_for_path("dsp", &d));
	CHECK_EQ(std::string(dialect_name(DialectDsp)), std::string("dsp"));
}

TEST(vocabulary_joy) {
	const Word *dup = find_word(DialectJoy, "dup");
	CHECK(dup != nullptr);
	CHECK_EQ(dup->sig, std::string("X  ->  X X"));
	CHECK_EQ(dup->role, RoleBuiltin);
	CHECK_EQ(find_word(DialectJoy, "map")->role, RoleType);
	CHECK_EQ(find_word(DialectJoy, "ifte")->role, RoleType);
	CHECK_EQ(find_word(DialectJoy, "+")->role, RoleBuiltin); /* "+\0plus" in the table */
	CHECK_EQ(find_word(DialectJoy, "DEFINE")->role, RoleKeyword);
	CHECK(find_word(DialectJoy, "plus") == nullptr);
	CHECK(find_word(DialectJoy, "genrecaux") == nullptr);
	CHECK(find_word(DialectJoy, "sinosc") == nullptr);
	const std::vector<Word> &v = vocabulary(DialectJoy);
	CHECK(v.size() > 250);
	for (size_t i = 1; i < v.size(); ++i)
		CHECK(v[i - 1].name < v[i].name); /* sorted, unique */
}

TEST(vocabulary_dsp) {
	CHECK_EQ(find_word(DialectDsp, "sinosc")->sig, std::string("1 input"));
	CHECK_EQ(find_word(DialectDsp, "svflp")->role, RoleBuiltin);
	CHECK_EQ(find_word(DialectDsp, "mix")->sig, std::string("3 inputs"));
	CHECK_EQ(find_word(DialectDsp, "lerp")->sig, std::string("3 inputs")); /* alias */
	CHECK_EQ(find_word(DialectDsp, "in1")->role, RoleSpecial);
	CHECK_EQ(find_word(DialectDsp, "fbwrite4")->role, RoleSpecial);
	CHECK_EQ(find_word(DialectDsp, "sr")->role, RoleSpecial);
	CHECK_EQ(find_word(DialectDsp, "let")->role, RoleKeyword);
	CHECK_EQ(find_word(DialectDsp, "def")->role, RoleKeyword);
	CHECK_EQ(find_word(DialectDsp, "dup")->sig, std::string(""));
	CHECK(find_word(DialectDsp, "ifte") == nullptr);
	const std::vector<Word> &v = vocabulary(DialectDsp);
	for (size_t i = 1; i < v.size(); ++i)
		CHECK(v[i - 1].name < v[i].name);
}

/* --- highlight ------------------------------------------------------------ */

TEST(queries_compile) {
	/* A broken query leaves every byte RoleText. */
	JoySyntax j(DialectJoy);
	with(j, "1 2 + .\n");
	CHECK_EQ(role_at(j, 0, 4), RoleOperator);
	JoySyntax d(DialectDsp);
	with(d, "1 2 +\n");
	CHECK_EQ(role_at(d, 0, 4), RoleOperator);
}

TEST(tokens_cover_line_without_gaps) {
	JoySyntax s;
	with(s, "DEFINE sq == dup * .\n  [1 2] [sq] map .  # done\n");
	const int len[2] = {20, 26};
	for (int line = 0; line < 2; ++line) {
		int col = 0;
		for (const Token &t : s.tokens(line)) {
			CHECK_EQ(t.col, col);
			col += t.length;
		}
		CHECK_EQ(col, len[line]);
	}
}

TEST(roles_joy) {
	JoySyntax s;
	with(s, "DEFINE sq == dup * .\n"
			"[1 2.5] [sq] map true 'a \"hi\" . # c\n"
			"(* block *) {1 2} v[1 2] mystery .\n"
			"$ ls\n");
	CHECK_EQ(role_of(s, 0, "DEFINE"), RoleKeyword);
	CHECK_EQ(role_of(s, 0, "sq"), RoleFunction);
	CHECK_EQ(role_of(s, 0, "=="), RoleKeyword);
	CHECK_EQ(role_of(s, 0, "dup"), RoleBuiltin);
	CHECK_EQ(role_of(s, 0, "*"), RoleOperator);
	CHECK_EQ(role_of(s, 0, "."), RoleOperator);
	CHECK_EQ(role_of(s, 1, "["), RoleBracket);
	CHECK_EQ(role_of(s, 1, "1"), RoleNumber);
	CHECK_EQ(role_of(s, 1, "2.5"), RoleNumber);
	CHECK_EQ(role_of(s, 1, "sq"), RoleFunction); /* defined in the document */
	CHECK_EQ(role_of(s, 1, "map"), RoleType);
	CHECK_EQ(role_of(s, 1, "true"), RoleMeta);
	CHECK_EQ(role_of(s, 1, "'a"), RoleEscape);
	CHECK_EQ(role_of(s, 1, "\"hi\""), RoleString);
	CHECK_EQ(role_of(s, 1, "# c"), RoleComment);
	CHECK_EQ(role_of(s, 2, "(* block *)"), RoleComment);
	CHECK_EQ(role_of(s, 2, "{"), RoleBracket);
	CHECK_EQ(role_of(s, 2, "v["), RoleBracket);
	CHECK_EQ(role_of(s, 2, "mystery"), RoleText);
	CHECK_EQ(role_of(s, 3, "$ ls"), RoleSpecial);
	CHECK(!s.has_error());
}

TEST(roles_dsp) {
	JoySyntax s(DialectDsp);
	with(s, "def kick let | t | t 0.04 decay 120 * sinosc\n"
			"def param gain 0.5\n"
			"in1 kick 0.5 param cut -3 1e3 + # tail\n");
	CHECK_EQ(role_of(s, 0, "def"), RoleKeyword);
	CHECK_EQ(role_of(s, 0, "kick"), RoleFunction);
	CHECK_EQ(role_of(s, 0, "let"), RoleKeyword);
	CHECK_EQ(role_of(s, 0, "|"), RoleBracket);
	CHECK_EQ(role_at(s, 0, 15), RoleSpecial);   /* `t` in `| t |` */
	CHECK_EQ(role_of(s, 0, "0.04"), RoleNumber);
	CHECK_EQ(role_of(s, 0, "decay"), RoleBuiltin);
	CHECK_EQ(role_of(s, 0, "*"), RoleOperator);
	CHECK_EQ(role_of(s, 1, "param"), RoleKeyword);
	CHECK_EQ(role_of(s, 1, "gain"), RoleFunction);
	CHECK_EQ(role_of(s, 2, "in1"), RoleSpecial);
	CHECK_EQ(role_of(s, 2, "kick"), RoleFunction); /* defined in the document */
	CHECK_EQ(role_of(s, 2, "cut"), RoleSpecial);
	CHECK_EQ(role_of(s, 2, "-3"), RoleNumber);
	CHECK_EQ(role_of(s, 2, "1e3"), RoleNumber);
	CHECK_EQ(role_of(s, 2, "# tail"), RoleComment);
	CHECK(!s.has_error());
}

TEST(dialect_switch_reparses) {
	JoySyntax s;
	with(s, "1 sinosc .\n");
	CHECK_EQ(role_of(s, 0, "sinosc"), RoleText);
	const int p = s.parses();
	s.set_dialect(DialectDsp);
	CHECK_EQ(s.dialect(), DialectDsp);
	s.update("1 sinosc .\n", 99999); /* new grammar: parses even with the text unchanged */
	CHECK_EQ(s.parses(), p + 1);
	CHECK_EQ(role_of(s, 0, "sinosc"), RoleBuiltin);
	CHECK(s.has_error()); /* '.' is no DSP token */
	s.set_dialect(DialectDsp); /* same dialect: no reset */
	s.update("1 sinosc .\n", 99999);
	CHECK_EQ(s.parses(), p + 1);
}

TEST(incremental_update) {
	JoySyntax s;
	s.update("1 .\n", 1);
	s.update("1 .\n", 1); /* same revision: no parse */
	CHECK_EQ(s.parses(), 1);
	s.update("12 .\n\"x\" .\n", 2);
	CHECK_EQ(s.parses(), 2);
	CHECK_EQ(role_at(s, 0, 1), RoleNumber);
	CHECK_EQ(role_at(s, 1, 1), RoleString);
	s.update("\"x\" .\n", 3); /* delete the first line */
	CHECK_EQ(role_at(s, 0, 1), RoleString);
	CHECK(!s.has_error());
}

TEST(incremental_matches_fresh) {
	const char *steps[] = {
		"",
		"D",
		"DEFINE sq == dup * .\n",
		"DEFINE sq == dup * .\n\"open string\n3 sq .\n", /* a string over the rest */
		"DEFINE sq == dup * .\n\"closed\" 3 sq .\n",
		"(* open block\nDEFINE sq == dup * .\n",
		"(* \xc3\xa9 *) 'x [1 [2]] .\n",
	};
	JoySyntax inc;
	int rev = 0;
	for (const char *t : steps) {
		inc.update(t, ++rev);
		JoySyntax fresh;
		fresh.update(t, 1);
		CHECK_EQ(inc.line_count(), fresh.line_count());
		for (int line = 0; line < fresh.line_count(); ++line) {
			const std::vector<Token> &a = inc.tokens(line), &b = fresh.tokens(line);
			CHECK_EQ(a.size(), b.size());
			for (size_t k = 0; k < a.size() && k < b.size(); ++k) {
				CHECK_EQ(a[k].col, b[k].col);
				CHECK_EQ(a[k].role, b[k].role);
			}
		}
	}
}

TEST(example_files_parse_clean) {
	JoySyntax s(DialectDsp);
	for (const char *f : {"drums.dsp", "prelude.dsp"}) {
		const std::string text = read(std::string(JOY_CODE_EXAMPLES_DIR) + "/" + f);
		CHECK(!text.empty());
		with(s, text);
		CHECK(!s.has_error());
		CHECK(s.errors().empty());
	}
}

/* --- brackets and indentation --------------------------------------------- */

TEST(brackets) {
	JoySyntax s;
	with(s, "[1 [2] \"]\" {3}] .\n");
	BracketMatch m = s.match_bracket(0); /* before the outer [ */
	CHECK_EQ(m.first, 0);
	CHECK_EQ(m.second, 14);
	m = s.match_bracket(15); /* after the outer ] */
	CHECK_EQ(m.first, 0);
	CHECK_EQ(m.second, 14);
	m = s.match_bracket(3);
	CHECK_EQ(m.first, 3);
	CHECK_EQ(m.second, 5);
	m = s.match_bracket(11);
	CHECK_EQ(m.first, 11);
	CHECK_EQ(m.second, 13);
	CHECK(!s.match_bracket(8).valid()); /* inside the string: not a bracket leaf */
	CHECK(!s.match_bracket(1).valid());
}

TEST(brackets_unbalanced) {
	JoySyntax s;
	with(s, "[1 [2 .\n");
	CHECK(!s.match_bracket(0).valid());
	with(s, "1 2] .\n");
	CHECK(!s.match_bracket(4).valid());
}

TEST(brackets_dsp_pipes) {
	JoySyntax s(DialectDsp);
	with(s, "1 2 let | a b | a b +\n");
	BracketMatch m = s.match_bracket(8); /* before the opening | */
	CHECK_EQ(m.first, 8);
	CHECK_EQ(m.second, 14);
	m = s.match_bracket(15); /* after the closing | */
	CHECK_EQ(m.first, 8);
	CHECK_EQ(m.second, 14);
	CHECK(!s.match_bracket(9).valid());  /* after the opener */
	CHECK(!s.match_bracket(14).valid()); /* before the closer */
	with(s, "1 2 let | a b\n");
	CHECK(!s.match_bracket(8).valid());
	with(s, "1 | 2\n"); /* a pipe outside a binding */
	CHECK(!s.match_bracket(2).valid());
}

TEST(indent_rules_joy) {
	JoySyntax s;
	const int tab = 4;
	with(s, "DEFINE\n");
	CHECK_EQ(s.indent_at(6, tab), 4); /* after a library keyword */
	with(s, "DEFINE\n    sq == dup *;\n");
	CHECK_EQ(s.indent_at(offset_of(s, ";") + 1, tab), 4); /* between definitions: keep */
	with(s, "    cube == dup sq * .\n");
	CHECK_EQ(s.indent_at(offset_of(s, ".") + 1, tab), 0); /* the unit ended */
	with(s, "[1 2\n");
	CHECK_EQ(s.indent_at(4, tab), 1); /* align with the first item after [ */
	with(s, "  [\n");
	CHECK_EQ(s.indent_at(3, tab), 6); /* opener ends the line: its line + tab */
	with(s, "  1 2\n");
	CHECK_EQ(s.indent_at(5, tab), 2); /* keep */
	with(s, "  # note\n");
	CHECK_EQ(s.indent_at(8, tab), 2);
	with(s, "  \"a [b\n");
	CHECK_EQ(s.indent_at(6, tab), 2); /* inside a string */
}

TEST(indent_rules_dsp) {
	JoySyntax s(DialectDsp);
	with(s, "  440 sinosc\n");
	CHECK_EQ(s.indent_at(12, 4), 2);
	with(s, "def x 1\n");
	CHECK_EQ(s.indent_at(7, 4), 0);
}

TEST(reindent_rules) {
	JoySyntax s;
	with(s, "  [1\n      ]\n");
	CHECK_EQ(s.reindent_at(offset_of(s, "]") + 1, 4), 2);
	with(s, "  [1\n  ]\n");
	CHECK_EQ(s.reindent_at(offset_of(s, "]") + 1, 4), -1); /* already there */
	with(s, "  [1 ]\n");
	CHECK_EQ(s.reindent_at(offset_of(s, "]") + 1, 4), -1); /* not first on its line */
	with(s, "  1 .\n");
	CHECK_EQ(s.reindent_at(offset_of(s, ".") + 1, 4), -1);
}

/* --- evaluation spans ----------------------------------------------------- */

TEST(eval_spans_joy) {
	JoySyntax s;
	with(s, "DEFINE\n"
			"  sq == dup *;\n"
			"  cube == dup sq * .\n"
			"# comment\n"
			"3 cube .\n"
			"\n"
			"4 sq . 5 sq .\n"
			"1 2\n"
			"+");
	const std::string def = "DEFINE\n  sq == dup *;\n  cube == dup sq * .";
	CHECK_EQ(span_text(s, s.eval_span(offset_of(s, "sq =="), -1, -1, EvalModeBlock)), def);
	CHECK_EQ(span_text(s, s.eval_span(offset_of(s, "cube =="), -1, -1, EvalModeBlock)), def);
	CHECK_EQ(span_text(s, s.eval_span(offset_of(s, "# comment"), -1, -1, EvalModeBlock)), "# comment");
	CHECK_EQ(span_text(s, s.eval_span(offset_of(s, "3 cube"), -1, -1, EvalModeBlock)), "3 cube .");
	CHECK_EQ(span_text(s, s.eval_span(offset_of(s, "\n\n") + 1, -1, -1, EvalModeBlock)), "<none>");
	CHECK_EQ(span_text(s, s.eval_span(offset_of(s, "4 sq"), -1, -1, EvalModeBlock)), "4 sq .");
	CHECK_EQ(span_text(s, s.eval_span(offset_of(s, "5 sq"), -1, -1, EvalModeBlock)), "5 sq .");
	CHECK_EQ(span_text(s, s.eval_span(offset_of(s, "1 2"), -1, -1, EvalModeBlock)), "1 2\n+");
	CHECK_EQ(span_text(s, s.eval_span(offset_of(s, "sq =="), -1, -1, EvalModeLine)), "  sq == dup *;");
	const int a = offset_of(s, "dup"), b = a + 3;
	CHECK_EQ(span_text(s, s.eval_span(0, a, b, EvalModeBlock)), "dup"); /* a selection wins */
	CHECK_EQ(span_text(s, s.eval_span(0, -1, -1, EvalModeDocument)), s.text());
}

TEST(eval_spans_dsp) {
	JoySyntax s(DialectDsp);
	with(s, "def double dup +\n"
			"def param gain 0.5\n"
			"# voice\n"
			"440 sinosc\n"
			"  gain *\n"
			"\n"
			"in1 double\n");
	CHECK_EQ(span_text(s, s.eval_span(offset_of(s, "double dup"), -1, -1, EvalModeBlock)), "def double dup +");
	CHECK_EQ(span_text(s, s.eval_span(offset_of(s, "gain 0.5"), -1, -1, EvalModeBlock)), "def param gain 0.5");
	CHECK_EQ(span_text(s, s.eval_span(offset_of(s, "sinosc"), -1, -1, EvalModeBlock)), "440 sinosc\n  gain *");
	CHECK_EQ(span_text(s, s.eval_span(offset_of(s, "gain *"), -1, -1, EvalModeBlock)), "440 sinosc\n  gain *");
	CHECK_EQ(span_text(s, s.eval_span(offset_of(s, "# voice"), -1, -1, EvalModeBlock)), "# voice");
	CHECK_EQ(span_text(s, s.eval_span(offset_of(s, "\n\n") + 1, -1, -1, EvalModeBlock)), "<none>");
	CHECK_EQ(span_text(s, s.eval_span(offset_of(s, "in1"), -1, -1, EvalModeBlock)), "in1 double");
	CHECK_EQ(span_text(s, s.eval_span(offset_of(s, "gain *"), -1, -1, EvalModeLine)), "  gain *");
}

/* --- status bar ------------------------------------------------------------ */

TEST(errors_and_words) {
	JoySyntax s;
	with(s, "[1 2 dup] map .\n");
	CHECK(s.errors().empty());
	CHECK_EQ(s.word_at(offset_of(s, "dup")), std::string("dup"));
	CHECK_EQ(s.word_at(offset_of(s, "dup") + 3), std::string("dup")); /* just after it */
	CHECK_EQ(s.word_at(offset_of(s, "map") + 1), std::string("map"));
	CHECK_EQ(s.word_at(1), std::string(""));                           /* a number */
	with(s, "1 2 + .\n");
	CHECK_EQ(s.word_at(4), std::string("+"));
	with(s, "[1 2 .\n");
	CHECK(!s.errors().empty());

	JoySyntax d(DialectDsp);
	with(d, "440 sinosc | 0.3 *\n");
	const std::vector<Mark> e = d.errors();
	CHECK_EQ(e.size(), (size_t)1);
	CHECK_EQ(e[0].start, offset_of(d, "|"));
	CHECK_EQ(e[0].message, std::string("syntax error"));
	CHECK_EQ(d.word_at(offset_of(d, "sinosc") + 2), std::string("sinosc"));
}

TEST(dedent_text) {
	CHECK_EQ(dedent("    1 2 +"), "1 2 +");
	CHECK_EQ(dedent("    DEFINE\n        a == 1.\n\n    a"), "DEFINE\n    a == 1.\n\na");
	CHECK_EQ(dedent("x\n  y"), "x\n  y");
	CHECK_EQ(dedent(""), "");
}
