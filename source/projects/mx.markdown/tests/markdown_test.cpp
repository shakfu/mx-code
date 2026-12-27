// SPDX-License-Identifier: MIT
#include "markdown.h"
#include "test.h"

using namespace mxmd;

static bool has(const std::string &s, const char *p) { return s.find(p) != std::string::npos; }

TEST(basic_blocks_and_spans) {
	CHECK_EQ(to_html("# Hi\n"), std::string("<h1>Hi</h1>\n"));
	CHECK_EQ(to_html("a **b** *c* `d`"), std::string("<p>a <strong>b</strong> <em>c</em> <code>d</code></p>\n"));
	CHECK_EQ(to_html(""), std::string(""));
}

TEST(github_extensions) {
	CHECK(has(to_html("[a](http://b.c)"), "<a href=\"http://b.c\">a</a>"));
	CHECK(has(to_html("see http://b.c now"), "<a href=\"http://b.c\">"));
	CHECK(has(to_html("|a|\n|-|\n|b|\n"), "<table>"));
	CHECK(has(to_html("- [x] a\n"), "checked"));
	CHECK(has(to_html("> [!NOTE]\n> a\n"), "admonition-title"));
}

TEST(raw_html_is_escaped) {
	const std::string h = to_html("<table><td colspan=99999>\n\na <b>b</b>\n");
	CHECK(!has(h, "<table"));
	CHECK(!has(h, "<b>"));
	CHECK(has(h, "&lt;b&gt;"));
}

TEST(deep_nesting_becomes_pre) {
	CHECK(has(to_html(std::string(20, '>') + " a"), "<blockquote>"));
	const std::string h = to_html(std::string(5000, '>') + " a<");
	CHECK(h.compare(0, 5, "<pre>") == 0);
	CHECK(has(h, " a&lt;</pre>"));
}

TEST(only_web_urls_reach_the_browser) {
	CHECK(is_web_url("http://a"));
	CHECK(is_web_url("HTTPS://a"));
	CHECK(is_web_url("mailto:a@b.c"));
	CHECK(!is_web_url("file:///etc/passwd"));
	CHECK(!is_web_url("javascript:x"));
	CHECK(!is_web_url("foo.maxpat"));
	CHECK(!is_web_url(""));
}

TEST(image_paths) {
	CHECK_EQ(image_path("a%20b.png"), std::string("a b.png"));
	CHECK_EQ(image_path("100%.png"), std::string("100%.png"));
	CHECK_EQ(image_path("https://a/b.png"), std::string(""));
	CHECK_EQ(image_path("//host/b.png"), std::string(""));
	CHECK_EQ(image_path("%5C%5Chost/b.png"), std::string(""));
	CHECK_EQ(image_path("a%00.png"), std::string(""));
}

TEST(font_name_cannot_break_the_style_sheet) {
	Style s;
	s.font = "A\"}p{color:red";
	CHECK(has(style_sheet(s), "font-family:\"Apcolor:red\""));
}

TEST(styles_that_differ_in_fit_images_are_not_equal) {
	Style a, b;
	CHECK(a == b);
	b.fit_images = true; /* the page is styled again only when they differ */
	CHECK(!(a == b));
}
