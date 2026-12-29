// SPDX-License-Identifier: MIT
/* markdown.cpp -- see markdown.h. */

#include "markdown.h"

#include "bidi.h"
#include "md4c-html.h"
#include "md4c.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <vector>

namespace mxmd {

namespace {

/* md4c accepts any nesting; gumbo and litehtml recurse per level. */
constexpr int kMaxDepth = 100;

void append(const MD_CHAR *s, MD_SIZE n, void *out) { ((std::string *)out)->append(s, n); }

bool starts_with(const std::string &s, size_t at, const char *p) { return s.compare(at, std::char_traits<char>::length(p), p) == 0; }

/* Deepest element nesting of md4c's output, where '<' always opens a tag. */
int depth(const std::string &html) {
	int d = 0, most = 0;
	for (size_t i = html.find('<'); i != std::string::npos; i = html.find('<', i + 1)) {
		if (html[i + 1] == '/')
			--d;
		else if (!starts_with(html, i, "<br") && !starts_with(html, i, "<hr") && !starts_with(html, i, "<img") &&
				 !starts_with(html, i, "<input"))
			most = std::max(most, ++d);
	}
	return most;
}

/* Adds the `dir` attributes to md4c's output. */
std::string with_directions(const std::string &html, Direction direction) {
	if (direction == Direction::Ltr || (direction == Direction::Auto && first_direction(html, true) < 0))
		return html;
	static const char *const kBlocks[] = {"p",	"h1", "h2", "h3", "h4", "h5",		  "h6",	 "li",
										  "ul", "ol", "td", "th", "pre", "table", "blockquote", "div", "section"};
	static const char *const kVoid[] = {"br", "hr", "img", "input"};
	auto in = [](const auto &list, const std::string &s) { return std::find(std::begin(list), std::end(list), s) != std::end(list); };
	struct Block {
		std::string name;
		size_t at;		/* of the attribute */
		int parent, rtl; /* index of the block around it; -1 = no letters */
	};
	std::vector<Block> blocks;
	struct Open {
		int block; /* innermost, -1 = none */
		bool skip; /* its text sets no direction */
	};
	std::vector<Open> open{{-1, false}};

	for (size_t i = 0; i < html.size();) {
		if (html[i] != '<') {
			const size_t end = std::min(html.find('<', i), html.size());
			std::string text = html.substr(i, end - i);
			for (size_t e = text.find('&'); e != std::string::npos; e = text.find('&')) /* the letters of &lt; are not text */
				text.erase(e, std::min(text.find(';', e), text.size() - 1) - e + 1);
			const int rtl = open.back().skip ? -1 : first_direction(text);
			for (int b = open.back().block; rtl >= 0 && b >= 0; b = blocks[(size_t)b].parent)
				if (blocks[(size_t)b].rtl < 0)
					blocks[(size_t)b].rtl = rtl;
			i = end;
			continue;
		}
		const size_t end = html.find('>', i);
		if (end == std::string::npos)
			break;
		if (html[i + 1] == '/') {
			if (open.size() > 1)
				open.pop_back();
		} else {
			const size_t stop = html.find_first_of(" />", i + 1);
			const std::string name = html.substr(i + 1, stop - i - 1);
			if (!in(kVoid, name)) {
				Open o = open.back();
				/* The title of an admonition is English whatever its text is. */
				const bool title = html.compare(i, end - i, "<p class=\"admonition-title\"") == 0;
				if (in(kBlocks, name) && !title) {
					blocks.push_back({name, stop, o.block, name == "pre" ? 0 : direction == Direction::Rtl ? 1 : -1});
					o.block = (int)blocks.size() - 1;
				}
				o.skip = o.skip || title || name == "pre" || name == "code";
				open.push_back(o);
			}
		}
		i = end + 1;
	}

	std::string out;
	size_t from = 0;
	for (Block &b : blocks) {
		const int around = b.parent < 0 ? 0 : blocks[(size_t)b.parent].rtl;
		if (b.rtl < 0)
			b.rtl = around;
		/* A nested list stays under its item, on the side of the outer list. */
		static const char *const kLists[] = {"ul", "ol"};
		for (int p = in(kLists, b.name) ? b.parent : -1; p >= 0; p = blocks[(size_t)p].parent)
			if (in(kLists, blocks[(size_t)p].name)) {
				b.rtl = blocks[(size_t)p].rtl;
				break;
			}
		/* The style sheet mirrors these by their own attribute. */
		static const char *const kMirrored[] = {"blockquote", "div", "ul", "ol", "table"};
		if (b.rtl == around && !in(kMirrored, b.name))
			continue;
		out.append(html, from, b.at - from);
		out += b.rtl ? " dir=\"rtl\"" : " dir=\"ltr\"";
		from = b.at;
	}
	return out.append(html, from, std::string::npos);
}

std::string escape(const std::string &s) {
	std::string o;
	for (char c : s)
		o += c == '<' ? "&lt;" : c == '>' ? "&gt;" : c == '&' ? "&amp;" : std::string(1, c);
	return o;
}

std::string rgba(const mxc::Color &c, double alpha = 1) {
	auto byte = [](double v) { return (int)(std::max(0.0, std::min(1.0, v)) * 255 + 0.5); };
	char b[64];
	snprintf(b, sizeof b, "rgba(%d,%d,%d,%.3f)", byte(c.r), byte(c.g), byte(c.b), c.a * alpha);
	return b;
}

bool same(const mxc::Color &a, const mxc::Color &b) { return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a; }

} // namespace

bool Style::operator==(const Style &o) const {
	return font == o.font && size == o.size && same(text, o.text) && same(link, o.link) &&
		   fit_images == o.fit_images;
}

std::string to_html(const std::string &markdown, Direction direction) {
	std::string out;
	const unsigned flags = MD_DIALECT_GITHUB | MD_FLAG_NOHTML;
	if (md_html(markdown.data(), (MD_SIZE)markdown.size(), append, &out, flags, 0) != 0 || depth(out) > kMaxDepth)
		return "<pre>" + escape(markdown) + "</pre>";
	return with_directions(out, direction);
}

std::string style_sheet(const Style &s) {
#ifdef _WIN32
	const char *mono = "Consolas";
#else
	const char *mono = "Menlo";
#endif
	std::string font = s.font;
	for (const char *bad = "\"\\<>{};\n"; *bad; ++bad)
		font.erase(std::remove(font.begin(), font.end(), *bad), font.end());
	char size[32];
	snprintf(size, sizeof size, "%.2fpx", s.size);

	const std::string code = "font-family:\"" + std::string(mono) + "\",monospace;";
	const std::string wash = "background:" + rgba(s.text, 0.09) + ";";
	const std::string rule = "1px solid " + rgba(s.text, 0.25) + ";";
	return "html,body{margin:0;padding:0}"
		   "body{font-family:\"" + font + "\";font-size:" + size + ";line-height:1.4;color:" + rgba(s.text) + "}"
		   "p,ul,ol,pre,table,blockquote{margin:0 0 .6em 0}"
		   "h1,h2,h3,h4,h5,h6{margin:.7em 0 .35em 0;line-height:1.2;font-weight:bold}"
		   "h1{font-size:1.7em}h2{font-size:1.4em}h3{font-size:1.2em}h4,h5,h6{font-size:1em}"
		   "h1,h2{padding-bottom:.15em;border-bottom:" + rule + "}"
		   "body>:first-child{margin-top:0}body>:last-child{margin-bottom:0}"
		   "ul,ol{padding-left:1.8em}li>ul,li>ol,li>p{margin-bottom:.2em}"
		   "a{color:" + rgba(s.link) + ";text-decoration:none}a:hover{text-decoration:underline}"
		   "code,pre{" + code + "font-size:.92em}"
		   "code{" + wash + "padding:0 .25em;border-radius:3px}"
		   "pre{" + wash + "padding:.5em .7em;border-radius:4px;white-space:pre-wrap}"
		   "pre code{background:none;padding:0;font-size:1em}"
		   "blockquote{padding-left:.8em;border-left:3px solid " + rgba(s.text, 0.3) + "}"
		   "blockquote[dir=rtl]{padding:0 .8em 0 0;border-left:0;border-right:3px solid " + rgba(s.text, 0.3) + "}"
		   "[dir=rtl]{text-align:right}[dir=ltr]{text-align:left}"
		   "ul[dir=rtl],ol[dir=rtl]{padding:0 1.8em 0 0}table[dir=rtl]{margin-left:auto}"
		   "li[dir],li>p[dir]{text-align:left}"
		   "ul[dir=rtl]>li[dir],ol[dir=rtl]>li[dir]{text-align:right}"
		   "ul[dir=rtl]>li>p[dir],ol[dir=rtl]>li>p[dir]{text-align:right}"
		   "hr{height:0;margin:.8em 0;border:0;border-top:" + rule + "}"
		   "table{border-collapse:collapse;font-size:1em}th,td{padding:.2em .6em;border:" + rule + "}"
		   "th{" + wash + "font-weight:bold}th[dir]{text-align:center}"
		   "th[align=left],td[align=left]{text-align:left}th[align=center],td[align=center]{text-align:center}"
		   "th[align=right],td[align=right]{text-align:right}"
		   "del{text-decoration:line-through}" +
		   std::string(s.fit_images ? "img{max-width:100%}" : "") +
		   "li.task-list-item{list-style-type:none}"
		   "input{display:inline-block;width:.7em;height:.7em;margin:0 .5em 0 -1.2em;border-radius:2px;"
		   "border:1px solid " + rgba(s.text, 0.6) + "}"
		   "li[dir=rtl]>input{margin:0 0 0 .5em}ul[dir=rtl]>li>input,ol[dir=rtl]>li>input{margin:0 -1.2em 0 .5em}"
		   "ul[dir=rtl]>li[dir=ltr]>input,ol[dir=rtl]>li[dir=ltr]>input{margin:0 .5em 0 0}"
		   "input[checked]{background:" + rgba(s.link) + ";border-color:" + rgba(s.link) + "}"
		   "[class^=\"admonition\"]{margin:0 0 .6em 0}"
		   "div[class^=\"admonition\"]{padding:.3em .8em;border-left:3px solid " + rgba(s.link) + "}"
		   "div[dir=rtl]{border-left:0;border-right:3px solid " + rgba(s.link) + "}"
		   "p.admonition-title{color:" + rgba(s.link) + ";font-weight:bold;text-transform:capitalize;margin-bottom:.2em}"
		   "section.footnotes{display:block;margin-top:.8em;padding-top:.4em;font-size:.9em;border-top:" + rule + "}";
}

std::string page(const std::string &body, const std::string &css) {
	return "<!DOCTYPE html>\n<html><head><meta charset=\"utf-8\"><style>" + css + "</style></head><body>\n" + body +
		   "</body></html>\n";
}

bool is_web_url(const std::string &url) {
	std::string s = url.substr(0, 8);
	std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return (char)std::tolower(c); });
	return starts_with(s, 0, "http://") || starts_with(s, 0, "https://") || starts_with(s, 0, "mailto:");
}

std::string image_path(const std::string &src) {
	if (src.find("://") != std::string::npos || starts_with(src, 0, "data:"))
		return "";
	std::string o;
	for (size_t i = 0; i < src.size(); ++i) {
		if (src[i] == '%' && i + 2 < src.size() && std::isxdigit((unsigned char)src[i + 1]) &&
			std::isxdigit((unsigned char)src[i + 2])) {
			o += (char)std::strtol(src.substr(i + 1, 2).c_str(), nullptr, 16);
			i += 2;
		} else
			o += src[i];
	}
	std::replace(o.begin(), o.end(), '\\', '/');
	return starts_with(o, 0, "//") || o.find('\0') != std::string::npos ? "" : o;
}

} // namespace mxmd
