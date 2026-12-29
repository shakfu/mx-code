// SPDX-License-Identifier: MIT
/* markdown_syntax.cpp -- see markdown_syntax.h. */

#include "markdown_syntax.h"

#include "mxcode/core/palette.h"

#include <algorithm>
#include <cstring>

namespace mxmd {

namespace {

/* Limits on one very long or deeply nested line. */
constexpr int kReach = 1000; /* bytes from an opening marker to its closing one */
constexpr int kDepth = 8;

/* Chosen so that strong and emphasis, and a link and its URL, differ in every
 * theme but nocolor; several themes give two roles one color. */
constexpr int kStrong = mxc::RoleSpecial, kEmphasis = mxc::RoleBuiltin;
constexpr int kLink = mxc::RoleType, kUrl = mxc::RoleMeta;

bool space(char c) { return c == ' ' || c == '\t' || c == '\r'; }
bool digit(char c) { return c >= '0' && c <= '9'; }
bool word(char c) {
	return digit(c) || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (unsigned char)c >= 0x80;
}
bool punct(char c) { return c > ' ' && c < 0x7f && !word(c); }

int skip_space(const std::string &s, int i) {
	while (i < (int)s.size() && space(s[(size_t)i]))
		++i;
	return i;
}

/* Length of the run of s[i] that starts at i, up to e. */
int run(const std::string &s, int i, int e) {
	int j = i;
	while (j < e && s[(size_t)j] == s[(size_t)i])
		++j;
	return j - i;
}

/* Skips up to `most` quote markers; `count` = how many there were. */
int skip_quotes(const std::string &s, int most, int *count) {
	int i = 0;
	for (*count = 0; *count < most; ++*count) {
		const int j = skip_space(s, i);
		if (j >= (int)s.size() || s[(size_t)j] != '>')
			break;
		i = j + 1;
	}
	return i;
}

/* After the list marker at i, or i when there is none. */
int skip_marker(const std::string &s, int i) {
	const int n = (int)s.size();
	int j = i;
	if (j < n && strchr("-*+", s[(size_t)j]))
		++j;
	else {
		while (j < n && j - i < 9 && digit(s[(size_t)j]))
			++j;
		if (j == i || j >= n || (s[(size_t)j] != '.' && s[(size_t)j] != ')'))
			return i;
		++j;
	}
	return j == n || space(s[(size_t)j]) ? j : i;
}

/* Length of the code fence at i, or 0. */
int fence(const std::string &s, int i) {
	const int n = (int)s.size();
	if (i >= n || (s[(size_t)i] != '`' && s[(size_t)i] != '~'))
		return 0;
	const int len = run(s, i, n);
	if (len < 3 || (s[(size_t)i] == '`' && s.find('`', (size_t)(i + len)) != std::string::npos))
		return 0;
	return len;
}

/* Three or more of one of - * _, with only spaces between. */
bool is_rule(const std::string &s, int i) {
	if (i >= (int)s.size() || !strchr("-*_", s[(size_t)i]))
		return false;
	int marks = 0;
	for (size_t j = (size_t)i; j < s.size(); ++j) {
		if (s[j] == s[(size_t)i])
			++marks;
		else if (!space(s[j]))
			return false;
	}
	return marks >= 3;
}

/* Gives each byte of one line a role. */
class Painter {
  public:
	explicit Painter(const std::string &line) : s(line), mRoles(line.size(), mxc::RoleText) {}

	void paint(int b, int e, int role) { std::fill(mRoles.begin() + b, mRoles.begin() + e, role); }

	void line() {
		const int n = (int)s.size();
		int i = skip_space(s, 0);
		bool quoted = false;
		for (;;) { /* quotes and list markers, nested */
			if (is_rule(s, i)) {
				paint(i, n, mxc::RoleComment);
				return;
			}
			if (i < n && s[(size_t)i] == '>') {
				paint(i, i + 1, mxc::RoleComment);
				i = skip_space(s, i + 1);
				quoted = true;
				continue;
			}
			const int j = skip_marker(s, i);
			if (j == i)
				break;
			paint(i, j, mxc::RoleOperator);
			i = skip_space(s, j);
			if (i + 2 < n && s[(size_t)i] == '[' && strchr(" xX", s[(size_t)i + 1]) && s[(size_t)i + 2] == ']' &&
				(i + 3 == n || space(s[(size_t)i + 3]))) {
				paint(i, i + 3, mxc::RoleNumber);
				i += 3;
				break;
			}
		}
		if (i >= n)
			return;
		const char c = s[(size_t)i];
		if (c == '#') {
			const int j = i + run(s, i, n);
			if (j - i <= 6 && (j == n || space(s[(size_t)j]))) {
				paint(i, n, mxc::RoleKeyword);
				spans(j, n, 0);
				return;
			}
		}
		if (quoted && s.compare((size_t)i, 2, "[!") == 0) {
			const int e = closer(i, n);
			if (e >= 0 && skip_space(s, e + 1) == n) {
				paint(i, e + 1, mxc::RoleMeta);
				return;
			}
		}
		if (c == '[') { /* a link definition */
			const int e = closer(i, n);
			if (e > i + 1 && e + 1 < n && s[(size_t)e + 1] == ':') {
				paint(i, e + 2, kLink);
				if (s[(size_t)i + 1] == '^')
					spans(e + 2, n, 0);
				else
					paint(e + 2, n, kUrl);
				return;
			}
		}
		if (c == '|')
			cells(i, n);
		else
			spans(i, n, 0);
	}

	std::vector<mxc::Token> tokens() const {
		std::vector<mxc::Token> v;
		for (int i = 0; i < (int)mRoles.size(); ++i) {
			if (v.empty() || v.back().role != mRoles[(size_t)i])
				v.push_back(mxc::Token{i, 0, mRoles[(size_t)i]});
			++v.back().length;
		}
		return v;
	}

  private:
	bool escaped(int i, int e) const { return s[(size_t)i] == '\\' && i + 1 < e && punct(s[(size_t)i + 1]); }

	/* The bracket that closes the one at i, or -1. */
	int closer(int i, int e) const {
		const char open = s[(size_t)i], close = open == '(' ? ')' : ']';
		int depth = 0;
		for (int j = i; j < std::min(e, i + kReach); ++j) {
			if (escaped(j, e))
				++j;
			else if (s[(size_t)j] == open)
				++depth;
			else if (s[(size_t)j] == close && --depth == 0)
				return j;
		}
		return -1;
	}

	/* After the code span at i, or -1. */
	int code_end(int i, int e) const {
		const int len = run(s, i, e);
		for (int j = i + len; j < std::min(e, i + len + kReach);) {
			const int k = s[(size_t)j] == '`' ? run(s, j, e) : 1;
			if (s[(size_t)j] == '`' && k == len)
				return j + k;
			j += k;
		}
		return -1;
	}

	/* The marker that closes the emphasis whose text starts at i, or -1. */
	int emphasis_end(int i, int e, char mark, int len) const {
		for (int j = i; j < std::min(e, i + kReach);) {
			int k = 1;
			if (escaped(j, e))
				k = 2;
			else if (s[(size_t)j] == '`') {
				const int end = code_end(j, e);
				k = end > 0 ? end - j : run(s, j, e);
			} else if (s[(size_t)j] == mark) {
				k = run(s, j, e);
				if (k == len && j > i && !space(s[(size_t)j - 1]) &&
					(mark != '_' || j + k >= (int)s.size() || !word(s[(size_t)(j + k)])))
					return j;
			}
			j += k;
		}
		return -1;
	}

	/* After the URL at i, or i when there is none. */
	int url_end(int i, int e) const {
		if (s.compare((size_t)i, 7, "http://") != 0 && s.compare((size_t)i, 8, "https://") != 0)
			return i;
		int j = i;
		while (j < e && !space(s[(size_t)j]) && !strchr("<>|", s[(size_t)j]))
			++j;
		while (j > i && strchr(".,;:!?)*_~'\"", s[(size_t)j - 1]))
			--j;
		return j;
	}

	void cells(int i, int e) {
		int start = i;
		for (int j = i; j < e; ++j) {
			if (escaped(j, e))
				++j;
			else if (s[(size_t)j] == '|') {
				spans(start, j, 0);
				paint(j, j + 1, mxc::RoleOperator);
				start = j + 1;
			}
		}
		spans(start, e, 0);
		if (s.find_first_not_of("|-: \t\r", (size_t)i) == std::string::npos)
			paint(i, e, mxc::RoleOperator);
	}

	void spans(int i, int e, int depth) {
		while (i < e) {
			const char c = s[(size_t)i];
			int next = i + 1;
			if (escaped(i, e)) {
				next = i + 2;
				paint(i, next, mxc::RoleEscape);
			} else if (c == '`') {
				next = code_end(i, e);
				if (next > 0)
					paint(i, next, mxc::RoleString);
				else
					next = i + run(s, i, e);
			} else if (c == '[' || (c == '!' && next < e && s[(size_t)next] == '[')) {
				const int open = c == '[' ? i : next;
				const int close = closer(open, e);
				if (close > 0)
					next = link(i, open, close, e, depth);
			} else if (c == '<') {
				const int end = i + 1 < e ? url_end(i + 1, e) : i + 1;
				if (end > i + 1 && end < e && s[(size_t)end] == '>')
					paint(i, next = end + 1, kUrl);
			} else if (c == 'h' && (i == 0 || !word(s[(size_t)i - 1]))) {
				const int end = url_end(i, e);
				if (end > i)
					paint(i, next = end, kUrl);
			} else if (c == '*' || c == '_' || c == '~')
				next = emphasis(i, e, depth);
			i = next;
		}
	}

	/* A link or an image with its target; else plain brackets. Returns where to go on. */
	int link(int i, int open, int close, int e, int depth) {
		const char after = close + 1 < e ? s[(size_t)close + 1] : 0;
		const bool note = s[(size_t)open + 1] == '^' && close > open + 2;
		const int end = after == '(' || after == '[' ? closer(close + 1, e) : -1;
		if (end < 0 && !note)
			return open + 1;
		paint(i, close + 1, kLink);
		if (note)
			return close + 1;
		if (depth < kDepth)
			spans(open + 1, close, depth + 1);
		paint(close + 1, end + 1, kUrl);
		return end + 1;
	}

	int emphasis(int i, int e, int depth) {
		const char c = s[(size_t)i];
		const int len = run(s, i, e), text = i + len;
		if (len > (c == '~' ? 2 : 3) || text >= e || space(s[(size_t)text]) ||
			(c == '_' && i > 0 && word(s[(size_t)i - 1])))
			return text;
		const int end = emphasis_end(text, e, c, len);
		if (end < 0)
			return text;
		paint(i, end + len, c == '~' ? mxc::RoleComment : len == 1 ? kEmphasis : kStrong);
		if (depth < kDepth)
			spans(text, end, depth + 1);
		return end + len;
	}

	const std::string &s;
	std::vector<int> mRoles;
};

} // namespace

void MarkdownSyntax::update(const std::string &text, int revision) {
	if (revision == mRevision && !mKinds.empty())
		return;
	if (!set_text(text, revision) && !mKinds.empty())
		return;
	find_fences();
	mTokens.assign((size_t)line_count(), {});
	mCached.assign((size_t)line_count(), false);
}

void MarkdownSyntax::find_fences() {
	mKinds.assign((size_t)line_count(), Line::Text);
	char mark = 0; /* of the open fence, 0 for none */
	int length = 0, quotes = 0;
	for (int l = 0; l < line_count(); ++l) {
		const std::string s = mText.substr((size_t)line_start(l), (size_t)(line_end(l) - line_start(l)));
		int found = 0;
		if (mark) {
			const int i = skip_space(s, skip_quotes(s, quotes, &found));
			if (found == quotes) {
				mKinds[(size_t)l] = Line::Code;
				const int len = fence(s, i);
				if (len >= length && s[(size_t)i] == mark && skip_space(s, i + len) == (int)s.size()) {
					mKinds[(size_t)l] = Line::Fence;
					mark = 0;
				}
				continue;
			}
			mark = 0; /* the quote ended, and the fence with it */
		}
		int i = skip_space(s, skip_quotes(s, (int)s.size(), &found));
		for (int j; (j = skip_marker(s, i)) != i;) /* "- ```" */
			i = skip_space(s, j);
		if (const int len = fence(s, i)) {
			mKinds[(size_t)l] = Line::Fence;
			mark = s[(size_t)i];
			length = len;
			quotes = found;
		}
	}
}

const std::vector<mxc::Token> &MarkdownSyntax::tokens(int line) {
	static const std::vector<mxc::Token> none;
	if (line < 0 || line >= (int)mTokens.size())
		return none;
	const size_t l = (size_t)line;
	if (!mCached[l]) {
		const std::string s = mText.substr((size_t)line_start(line), (size_t)(line_end(line) - line_start(line)));
		Painter p(s);
		if (mKinds[l] == Line::Text)
			p.line();
		else
			p.paint(0, (int)s.size(), mKinds[l] == Line::Fence ? mxc::RoleMeta : mxc::RoleString);
		mTokens[l] = p.tokens();
		mCached[l] = true;
	}
	return mTokens[l];
}

} // namespace mxmd
