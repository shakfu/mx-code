// SPDX-License-Identifier: MIT
/* markdown_pairs.cpp -- see markdown_pairs.h. */

#include "markdown_pairs.h"

#include <algorithm>
#include <cctype>
#include <cstring>

namespace {

bool among(char c, const char *set) { return c && std::strchr(set, c); }
bool is_marker(char c) { return among(c, "*_~`"); }

struct Context {
	std::string before, after; /* of the caret, in its line; `before` without `markers` */
	std::string markers;       /* right before the caret */
	bool opens = false;        /* `markers` are at the start of a word */
	bool free = false;         /* no word follows, after any markers */
	bool in_code = false;      /* `markers` are inside `code` */

	explicit Context(const mxc::Editor &ed) {
		const int at = ed.caret(), line = ed.line_of(at), start = ed.line_start(line);
		before = ed.text().substr((size_t)start, (size_t)(at - start));
		after = ed.text().substr((size_t)at, (size_t)(ed.line_end(line) - at));
		size_t b = before.size(), a = 0;
		while (b > 0 && is_marker(before[b - 1]))
			--b;
		while (a < after.size() && is_marker(after[a]))
			++a;
		markers = before.substr(b);
		before.resize(b);
		opens = b == 0 || among(before[b - 1], " \t([{\"'>");
		free = a == after.size() || among(after[a], " \t)]}\"'.,;:!?");
		in_code = std::count(before.begin(), before.end(), '`') % 2;
	}
};

/* Whether the word that starts with `cp` after `markers` gets closing ones. */
bool pairs(const std::string &markers, uint32_t cp) {
	for (size_t i = 0, n; i < markers.size(); i += n) {
		const char m = markers[i];
		n = std::min(markers.find_first_not_of(m, i), markers.size()) - i;
		if (m == '`') /* code may start with any character; three are a fence */
			return n <= 2 && i + n == markers.size() && cp > ' ' && cp != 127;
		if (m == '~' ? n != 2 : n > 3) /* ~ is common in paths */
			return false;
	}
	const bool digit = cp >= '0' && cp <= '9';
	return cp >= 0x80 || std::isalpha((int)cp) || (digit && markers != "*"); /* 2 *3 */
}

} // namespace

bool mxmd::type_marker(mxc::Editor &ed, uint32_t cp) {
	const char c = cp < 0x80 ? (char)cp : 0;
	const int at = ed.caret();
	if (ed.has_selection())
		return is_marker(c) && ed.replace(ed.sel_start(), ed.sel_end(), c + ed.selected_text() + c, ed.anchor() + 1,
										  ed.caret() + 1);
	const Context k(ed);
	if (is_marker(c)) { /* type over a closing marker */
		const bool code = k.in_code != (std::count(k.markers.begin(), k.markers.end(), '`') % 2 != 0);
		const bool closes = c == '`' ? code || !k.opens : !code && !k.opens;
		if (k.after.empty() || k.after[0] != c || !closes)
			return false;
		ed.set_caret(at + 1);
		return true;
	}
	if (k.markers.empty() || !k.opens || !k.free || k.in_code || !pairs(k.markers, cp))
		return false;
	const std::string closers(k.markers.rbegin(), k.markers.rend());
	if (!k.after.empty() && k.after[0] == closers[0]) /* already closed */
		return false;
	const std::string s = mxc::utf8_encode(cp);
	const int to = at + (int)s.size();
	return !s.empty() && ed.replace(at, at, s + closers, to, to);
}

bool mxmd::backspace_marker(mxc::Editor &ed) {
	if (ed.has_selection())
		return false;
	const Context k(ed);
	const std::string closers(k.markers.rbegin(), k.markers.rend());
	if (closers.empty() || !k.opens || !k.free || k.in_code || k.after.compare(0, closers.size(), closers) != 0)
		return false;
	const int at = ed.caret();
	return ed.replace(at - 1, at + 1, "", at - 1, at - 1);
}
