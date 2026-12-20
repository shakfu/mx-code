// SPDX-License-Identifier: MIT
/* joy_syntax.cpp -- see joy_syntax.h. */

#include "joy_syntax.h"

#include "mxcode/core/palette.h"

#include <tree_sitter/api.h>

#include <algorithm>
#include <cctype>
#include <cstring>
#include <unordered_map>

extern "C" const TSLanguage *tree_sitter_joy(void);
extern "C" const TSLanguage *tree_sitter_joydsp(void);

using namespace mxc;

namespace joyc {

/* --- dialects and vocabulary ---------------------------------------------- */

const char *dialect_name(Dialect d) { return d == DialectDsp ? "dsp" : "joy"; }

bool dialect_find(const std::string &name, Dialect *out) {
	for (int d = 0; d < DialectCount; ++d)
		if (name == dialect_name((Dialect)d)) {
			*out = (Dialect)d;
			return true;
		}
	return false;
}

bool dialect_for_path(const std::string &path, Dialect *out) {
	const size_t dot = path.find_last_of("./\\");
	if (dot == std::string::npos || path[dot] != '.')
		return false;
	std::string ext = path.substr(dot + 1);
	for (char &c : ext)
		c = (char)std::tolower((unsigned char)c);
	return dialect_find(ext, out);
}

namespace {

struct JoyRow {
	const char *name;
	const char *sig;
	bool combinator;
};

const JoyRow kJoyRows[] = {
#include "vocab/joy_words.inc"
};

struct DspRow {
	const char *name;
	int inputs; /* -1 = unknown */
};

const DspRow kDspRows[] = {
#include "vocab/dsp_words.inc"
};

std::vector<Word> joy_words() {
	std::vector<Word> v;
	for (const JoyRow &r : kJoyRows)
		v.push_back(Word{r.name, r.sig, r.combinator ? RoleType : RoleBuiltin});
	for (const char *k : {"LIBRA", "DEFINE", "HIDE", "IN", "END", "MODULE", "PRIVATE", "PUBLIC", "CONST", "INLINE"})
		v.push_back(Word{k, "", RoleKeyword});
	return v;
}

bool dsp_special(const std::string &n) {
	const bool input = n.size() == 3 && n[0] == 'i' && n[1] == 'n' && n[2] >= '0' && n[2] <= '9';
	return input || n == "sr" || n == "ms" || n.compare(0, 6, "fbread") == 0 || n.compare(0, 7, "fbwrite") == 0;
}

std::vector<Word> dsp_words() {
	std::vector<Word> v;
	for (const DspRow &r : kDspRows) {
		const std::string n = r.name;
		const int role = (n == "let" || n == "param") ? RoleKeyword : dsp_special(n) ? RoleSpecial : RoleBuiltin;
		std::string sig;
		if (r.inputs >= 0)
			sig = std::to_string(r.inputs) + (r.inputs == 1 ? " input" : " inputs");
		v.push_back(Word{n, sig, role});
	}
	v.push_back(Word{"def", "", RoleKeyword});
	return v;
}

struct Vocab {
	std::vector<Word> words;
	std::unordered_map<std::string, size_t> index;
};

const Vocab &vocab(Dialect d) {
	static const Vocab *v[DialectCount] = {};
	if (!v[d]) {
		Vocab *n = new Vocab;
		n->words = d == DialectDsp ? dsp_words() : joy_words();
		std::stable_sort(n->words.begin(), n->words.end(),
						 [](const Word &a, const Word &b) { return a.name < b.name; });
		/* first entry wins: the Joy table lists a few names twice */
		n->words.erase(std::unique(n->words.begin(), n->words.end(),
								   [](const Word &a, const Word &b) { return a.name == b.name; }),
					   n->words.end());
		for (size_t i = 0; i < n->words.size(); ++i)
			n->index[n->words[i].name] = i;
		v[d] = n;
	}
	return *v[d];
}

/* Overlap rule: the smaller node wins; on equal size the later pattern wins.
 * `@name` goes to JoySyntax::classify. */
const char kJoyQuery[] = R"scm(
(symbol) @name
(library_keyword) @keyword
"==" @keyword
[(boolean) (null)] @constant
[(integer) (float)] @number
(character) @char
[(string) (interpolated_string)] @string
[(line_comment) (block_comment)] @comment
(shell_escape) @special
[(operator) (cons_operator)] @operator
(definition name: (symbol) @function)
["[" "]" "{" "}" "v[" "m["] @bracket
["." ";" (semicolon)] @operator
)scm";

const char kDspQuery[] = R"scm(
(identifier) @name
["def" "let" "param"] @keyword
(definition name: (identifier) @function)
(param_definition name: (identifier) @function)
(binding name: (identifier) @special)
(binding_list name: (identifier) @special)
(param name: (identifier) @special)
(number) @number
(operator) @operator
(binding_list "|" @bracket)
(comment) @comment
)scm";

const TSLanguage *language(Dialect d) { return d == DialectDsp ? tree_sitter_joydsp() : tree_sitter_joy(); }
const char *query(Dialect d) { return d == DialectDsp ? kDspQuery : kJoyQuery; }

/* Palette roles by name, plus Joy's own capture names. */
const CaptureRoles &capture_roles() {
	static const CaptureRoles roles = [] {
		CaptureRoles r = default_capture_roles();
		r.push_back({"name", kRoleByText});
		r.push_back({"constant", RoleMeta});
		r.push_back({"char", RoleEscape});
		return r;
	}();
	return roles;
}

bool is_comment_type(const char *t) { return std::strstr(t, "comment") != nullptr; }

bool is_name_node(const char *t) {
	return !std::strcmp(t, "symbol") || !std::strcmp(t, "identifier") || !std::strcmp(t, "operator");
}

bool is_opener(char c) { return c == '(' || c == '[' || c == '{'; }
bool is_closer(char c) { return c == ')' || c == ']' || c == '}'; }
char partner_of(char c) {
	switch (c) {
	case '(': return ')';
	case '[': return ']';
	case '{': return '}';
	case ')': return '(';
	case ']': return '[';
	case '}': return '{';
	}
	return 0;
}

} // namespace

const std::vector<Word> &vocabulary(Dialect d) { return vocab(d).words; }

const Word *find_word(Dialect d, const std::string &name) {
	const Vocab &v = vocab(d);
	auto it = v.index.find(name);
	return it == v.index.end() ? nullptr : &v.words[it->second];
}

/* --- syntax --------------------------------------------------------------- */

JoySyntax::JoySyntax(Dialect d) : TsSyntax(language(d), query(d), capture_roles()), mDialect(d) {}

void JoySyntax::set_dialect(Dialect d) {
	if (d == mDialect)
		return;
	mDialect = d;
	set_language(language(d), query(d), capture_roles());
	mDefsParse = -1;
}

int JoySyntax::classify(int start, int end) {
	const std::string s = text().substr((size_t)start, (size_t)(end - start));
	if (const Word *w = find_word(mDialect, s))
		return w->role;
	if (mDefsParse != parses()) {
		mDefs.clear();
		const TSNode root = ts_tree_root_node(tree());
		const uint32_t n = ts_node_named_child_count(root);
		for (uint32_t i = 0; i < n; ++i) {
			const TSNode name = ts_node_child_by_field_name(ts_node_named_child(root, i), "name", 4);
			if (!ts_node_is_null(name)) {
				const uint32_t a = ts_node_start_byte(name), b = ts_node_end_byte(name);
				mDefs.insert(text().substr(a, b - a));
			}
		}
		mDefsParse = parses();
	}
	return mDefs.count(s) ? RoleFunction : RoleText;
}

/* DSP `let | a b |`: the pipe at `off` pairs with the other pipe of its
 * binding_list when it is the opener (`first`) or the closer. */
static bool pipe_pair(TSNode root, const std::string &text, int off, bool first, BracketMatch *r) {
	if (off < 0 || off >= (int)text.size() || text[(size_t)off] != '|')
		return false;
	const TSNode n = ts_node_descendant_for_byte_range(root, (uint32_t)off, (uint32_t)off + 1);
	const TSNode p = ts_node_parent(n);
	if (ts_node_is_null(p) || std::strcmp(ts_node_type(p), "binding_list") != 0)
		return false;
	const TSNode a = ts_node_child(p, 0), b = ts_node_child(p, ts_node_child_count(p) - 1);
	if (ts_node_is_missing(a) || ts_node_is_missing(b) || !ts_node_eq(n, first ? a : b))
		return false;
	r->first = (int)ts_node_start_byte(a);
	r->second = (int)ts_node_start_byte(b);
	return true;
}

BracketMatch JoySyntax::match_bracket(int caret) const {
	BracketMatch r;
	if (tree() && mDialect == DialectDsp) {
		const TSNode root = ts_tree_root_node(tree());
		if (pipe_pair(root, text(), caret, true, &r) || pipe_pair(root, text(), caret - 1, false, &r))
			return r;
	}
	return TsSyntax::match_bracket(caret);
}

/* Keywords after which a Joy definition list starts. */
static bool opens_definitions(const char *t) {
	for (const char *k : {"LIBRA", "DEFINE", "HIDE", "IN", "PRIVATE", "PUBLIC", "MODULE", "CONST", "INLINE"})
		if (!std::strcmp(t, k))
			return true;
	return false;
}

int JoySyntax::indent_at(int caret, int tab) const {
	const std::string &t = text();
	caret = std::max(0, std::min(caret, (int)t.size()));
	const int line = line_of(caret);
	const int ls = line_start(line);
	const int own = std::min(line_indent(line), caret - ls);
	/* Blank up to the caret, or a comment line: keep the indentation. */
	if (own == caret - ls || t[(size_t)(ls + own)] == '#' || !tree())
		return own;

	const TSNode root = ts_tree_root_node(tree());
	for (TSNode n = ts_node_descendant_for_byte_range(root, (uint32_t)caret, (uint32_t)caret); !ts_node_is_null(n);
		 n = ts_node_parent(n))
		if (!std::strcmp(ts_node_type(n), "string") && (int)ts_node_start_byte(n) < caret &&
			caret < (int)ts_node_end_byte(n))
			return own;

	struct Open {
		char c;
		int row;
		int follow; /* column of the first leaf after it on its row, -1 = none */
	};
	std::vector<Open> stack;
	const char *last = nullptr; /* type of the last significant leaf */
	int last_row = -1;

	TSTreeCursor cur = ts_tree_cursor_new(root);
	bool done = false;
	while (!done) {
		const TSNode n = ts_tree_cursor_current_node(&cur);
		const int a = (int)ts_node_start_byte(n);
		if (a >= caret)
			break;
		if (ts_node_child_count(n) > 0 && ts_tree_cursor_goto_first_child(&cur))
			continue;
		/* a leaf */
		const int b = (int)ts_node_end_byte(n);
		const char *type = ts_node_type(n);
		if (b <= caret && b > a && !is_comment_type(type)) {
			const TSPoint p = ts_node_start_point(n);
			if (!stack.empty() && stack.back().follow < 0 && stack.back().row == (int)p.row)
				stack.back().follow = (int)p.column;
			const char c = std::strlen(type) == 1 ? type[0] : 0;
			if (is_opener(c))
				stack.push_back(Open{c, (int)p.row, -1});
			else if (is_closer(c) && !stack.empty() && stack.back().c == partner_of(c))
				stack.pop_back();
			last = type;
			last_row = (int)p.row;
		}
		while (!ts_tree_cursor_goto_next_sibling(&cur)) {
			if (!ts_tree_cursor_goto_parent(&cur)) {
				done = true;
				break;
			}
		}
	}
	ts_tree_cursor_delete(&cur);

	if (!stack.empty()) {
		const Open &o = stack.back();
		return o.follow >= 0 ? o.follow : line_indent(o.row) + tab;
	}
	if (mDialect == DialectJoy && last) {
		if (!std::strcmp(last, "."))
			return 0;
		if (opens_definitions(last))
			return line_indent(last_row) + tab;
	}
	return own;
}

int JoySyntax::reindent_at(int caret, int tab) const {
	const std::string &t = text();
	if (caret <= 0 || caret > (int)t.size() || !is_closer(t[(size_t)caret - 1]))
		return -1;
	const int line = line_of(caret - 1);
	const int cur = line_indent(line);
	if (line_start(line) + cur != caret - 1)
		return -1; /* the closer is not the first thing on the line */
	const BracketMatch m = match_bracket(caret);
	if (!m.valid())
		return -1;
	const int want = line_indent(line_of(m.first));
	return want != cur ? want : -1;
}

/* True when `n` ends a Joy unit: "." itself, or a node whose last leaf is ".". */
static bool ends_unit(TSNode n) {
	while (!ts_node_is_null(n)) {
		if (!std::strcmp(ts_node_type(n), ".") && !ts_node_is_missing(n))
			return true;
		const uint32_t k = ts_node_child_count(n);
		if (k == 0)
			return false;
		n = ts_node_child(n, k - 1);
	}
	return false;
}

EvalSpan JoySyntax::eval_span(int caret, int sel_start, int sel_end, EvalMode mode) const {
	if (mode != EvalModeBlock || (sel_start >= 0 && sel_end > sel_start) || !tree())
		return Syntax::eval_span(caret, sel_start, sel_end, mode);
	const int len = (int)text().size();
	caret = std::max(0, std::min(caret, len));
	const int line = line_of(caret);
	auto blank = [&](int l) { return line_start(l) + line_indent(l) >= line_end(l); };
	const TSNode root = ts_tree_root_node(tree());

	if (mDialect == DialectJoy) {
		/* Units: runs of top-level items, each ending with '.'; the last may not. */
		const uint32_t count = ts_node_child_count(root);
		EvalSpan best;
		auto consider = [&](int a, int b) {
			const int r0 = line_of(a), r1 = line_of(std::max(a, b - 1));
			if (line < r0 || line > r1)
				return false;
			/* From the line start, unless an earlier unit ends on that line. */
			const int ls = line_start(r0);
			EvalSpan u;
			u.start = ls + line_indent(r0) == a ? ls : a;
			u.end = b;
			if (a <= caret && caret <= b) {
				best = u;
				return true;
			}
			if (!best.has_value())
				best = u;
			return false;
		};
		int a = -1, b = -1;
		bool hit = false;
		for (uint32_t i = 0; i < count && !hit; ++i) {
			const TSNode c = ts_node_child(root, i);
			if (is_comment_type(ts_node_type(c)) || ts_node_end_byte(c) == ts_node_start_byte(c))
				continue;
			if (a < 0)
				a = (int)ts_node_start_byte(c);
			b = (int)ts_node_end_byte(c);
			if (ends_unit(c)) {
				hit = consider(a, b);
				a = -1;
			}
		}
		if (!hit && a >= 0)
			consider(a, b);
		if (best.has_value())
			return best;
	} else if (!blank(line)) {
		/* Line kinds from the top-level nodes: 'd' definition, 'e' expression. */
		std::vector<char> kind((size_t)line_count(), 0);
		const uint32_t count = ts_node_named_child_count(root);
		for (uint32_t i = 0; i < count; ++i) {
			const TSNode c = ts_node_named_child(root, i);
			const char *t = ts_node_type(c);
			if (is_comment_type(t))
				continue;
			const int r = (int)ts_node_start_point(c).row;
			if (r < line_count())
				kind[(size_t)r] = (!std::strcmp(t, "definition") || !std::strcmp(t, "param_definition")) ? 'd' : 'e';
		}
		if (kind[(size_t)line] == 'e') {
			int r0 = line, r1 = line;
			while (r0 > 0 && kind[(size_t)r0 - 1] == 'e')
				--r0;
			while (r1 + 1 < line_count() && kind[(size_t)r1 + 1] == 'e')
				++r1;
			EvalSpan s;
			s.start = line_start(r0);
			s.end = line_end(r1);
			return s;
		}
	}
	return Syntax::eval_span(caret, sel_start, sel_end, EvalModeLine);
}

std::string JoySyntax::word_at(int caret) const {
	if (!tree())
		return "";
	const TSNode root = ts_tree_root_node(tree());
	for (int off : {caret, caret - 1}) {
		if (off < 0 || off >= (int)text().size())
			continue;
		/* named: Joy's `operator` node wraps an anonymous "+" leaf */
		const TSNode n = ts_node_named_descendant_for_byte_range(root, (uint32_t)off, (uint32_t)off + 1);
		if (ts_node_is_null(n) || !is_name_node(ts_node_type(n)))
			continue;
		const uint32_t a = ts_node_start_byte(n), b = ts_node_end_byte(n);
		return text().substr(a, b - a);
	}
	return "";
}

} // namespace joyc
