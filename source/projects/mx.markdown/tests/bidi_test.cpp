// SPDX-License-Identifier: MIT
/* Right-to-left text. H1..H3 are Hebrew words; the canvas gives each byte the same width. */
#include "bidi.h"
#include "html_view.h"
#include "markdown.h"
#include "test.h"

#include <algorithm>
#include <cmath>
#include <cstring>

using namespace mxmd;

#define H1 "\xD7\x90\xD7\x91"
#define H2 "\xD7\x92\xD7\x93"
#define H3 "\xD7\x94\xD7\x95"

namespace {

struct Text {
	std::string s;
	double x, base, w;
};
struct Box {
	double x, y, w, h;
};

struct Recorder : Canvas {
	std::vector<Text> texts;
	std::vector<Box> fills, strokes;
	void *make_font(const FontSpec &f, double *a, double *d) override {
		*a = 8;
		*d = 2;
		return new FontSpec(f);
	}
	void free_font(void *f) override { delete (FontSpec *)f; }
	double text_width(void *, const char *s) override { return std::strlen(s) * 5.0; }
	bool image_size(const std::string &, double *, double *) override { return false; }
	void text(void *f, const char *s, double x, double b, const mxc::Color &) override {
		texts.push_back({s, x, b, text_width(f, s)});
	}
	void fill(double x, double y, double w, double h, double, const mxc::Color &) override { fills.push_back({x, y, w, h}); }
	void stroke(double x, double y, double w, double h, double, double, const mxc::Color &) override { strokes.push_back({x, y, w, h}); }
	void image(const std::string &, double, double, double, double) override {}
	void push_clip(double, double, double, double) override {}
	void pop_clip() override {}
};

struct Page {
	Recorder cv;
	HtmlView v{cv};
	explicit Page(const std::string &md, double width = 1000, Direction d = Direction::Auto) {
		v.set(to_html(md, d), style_sheet(Style()));
		show(width);
	}
	void show(double width) {
		cv.texts.clear();
		cv.fills.clear();
		cv.strokes.clear();
		v.layout(width);
		v.draw(0, 0, 0, 0, width, 10000);
	}
	/* What is drawn, left to right, one string per line, "|" between pieces. */
	std::string seen() const {
		auto t = cv.texts;
		std::stable_sort(t.begin(), t.end(), [](const Text &a, const Text &b) {
			return std::fabs(a.base - b.base) > 1 ? a.base < b.base : a.x < b.x;
		});
		t.erase(std::remove_if(t.begin(), t.end(), [](const Text &a) { return a.s.find_first_not_of(" \n") == std::string::npos; }),
				t.end());
		std::string o;
		for (size_t i = 0; i < t.size(); ++i)
			o += (!i ? "" : t[i].base - t[i - 1].base > 1 ? "\n" : "|") + t[i].s;
		return o;
	}
	std::string click(const std::string &s) {
		for (const Text &t : cv.texts)
			if (t.s == s) {
				v.down(t.x + 2, t.base - 2);
				return v.up(t.x + 2, t.base - 2);
			}
		return "not drawn";
	}
};

std::string seen(const std::string &md, double width = 1000) { return Page(md, width).seen(); }

} // namespace

TEST(levels_only_for_right_to_left_text) {
	std::vector<unsigned char> l;
	CHECK(!bidi_levels("abc \xC3\xA9 \xE4\xB8\xAD 1", false, l) && l.empty());
	CHECK(!bidi_levels("", false, l));
	CHECK(bidi_levels("a " H1, false, l));
	CHECK(l == std::vector<unsigned char>({0, 0, 1, 1, 1, 1}));
	CHECK(bidi_levels(H1 " a", true, l));
	CHECK(l == std::vector<unsigned char>({1, 1, 1, 1, 1, 2}));
	CHECK(bidi_levels(H1 " a", false, l) && l[4] == 0);
	CHECK(bidi_levels("a!\n" H1 "\n!", true, l)); /* each line feed ends a paragraph */
	CHECK(l.size() == 9 && l[0] == 2 && l[1] == 1 && l[3] == 1 && l[8] == 1);
	CHECK(!bidi_levels("\xFF\xD7", false, l) || l.size() == 2); /* not UTF-8 */
}

TEST(runs_without_letters_are_mirrored) {
	CHECK_EQ(bidi_display("(" H1), std::string("(" H1));
	CHECK_EQ(bidi_display("?!"), std::string("!?"));
	CHECK_EQ(bidi_display("(."), std::string(".)"));
	CHECK_EQ(bidi_display("\xC2\xAB"), std::string("\xC2\xBB"));			 /* guillemets */
	CHECK_EQ(bidi_display("\xE2\x89\xA4"), std::string("\xE2\x89\xA5")); /* less or equal */
}

TEST(words_run_right_to_left) {
	CHECK_EQ(seen(H1 " " H2 " " H3), std::string(H3 "|" H2 "|" H1));
	CHECK_EQ(seen("a " H1 " " H2 " b"), std::string("a|" H2 "|" H1 "|b"));
	CHECK_EQ(seen(H1 " one two " H2), std::string(H2 "|one|two|" H1));
	CHECK_EQ(seen(H1 " 12 " H2), std::string(H2 "|12|" H1));
}

TEST(words_split_where_the_direction_changes) {
	CHECK_EQ(seen(H1 " 42!"), std::string("!|42|" H1));
	/* The full stop belongs to the English sentence, so the other Hebrew word is between it and its own. */
	CHECK_EQ(seen("a " H1 " " H2 "."), std::string("a|" H2 "|" H1 "|."));
	CHECK_EQ(seen(H1 " (a)"), std::string("(|a|)|" H1)); /* both brackets are mirrored */
}

TEST(lines_wrap_before_words_are_moved) {
	/* 4 bytes a word, 5 px a byte: two words fit in 50 px. */
	CHECK_EQ(seen(H1 " " H2 " " H3 " " H1, 50), std::string(H2 "|" H1 "\n" H1 "|" H3));
	Page p(H1 " " H2 " 42! " H3, 50);
	for (const Text &t : p.cv.texts)
		CHECK(t.x >= 0 && t.x + t.w <= 50.5);
	p.show(1000);
	CHECK_EQ(p.seen(), std::string(H3 "|!|42|" H2 "|" H1)); /* pieces of the old layout are gone */
}

TEST(hard_lines_share_the_direction_of_their_block) {
	CHECK_EQ(seen("a " H1 "!  \n" H1 " a!"), std::string("a|" H1 "|!\n" H1 "|a!"));
	CHECK_EQ(seen(H1 " a!  \na!"), std::string("!|a|" H1 "\n!|a"));
}

TEST(links_follow_their_words) {
	Page p("a [" H1 "](http://x.y) [" H2 "](http://z.w) b");
	CHECK_EQ(p.seen(), std::string("a|" H2 "|" H1 "|b"));
	CHECK_EQ(p.click(H1), std::string("http://x.y"));
	CHECK_EQ(p.click(H2), std::string("http://z.w"));
	CHECK_EQ(p.click("a") + p.click("b"), std::string(""));
	/* One link in two places: its words are on both sides of a word that is not in it. */
	Page q("a " H1 " [" H2 " b](http://x.y)");
	CHECK_EQ(q.seen(), std::string("a|" H2 "|" H1 "|b"));
	CHECK_EQ(q.click(H2) + q.click("b"), std::string("http://x.yhttp://x.y"));
	CHECK_EQ(q.click(H1), std::string(""));
}

TEST(code_keeps_its_order) {
	Page p(H1 " `f(x)` " H2);
	CHECK_EQ(p.seen(), std::string(H2 "|f(x)|" H1));
	CHECK_EQ(p.cv.fills.size(), (size_t)1); /* its background is behind it */
	for (const Text &t : p.cv.texts)
		if (t.s == "f(x)" && p.cv.fills.size() == 1)
			CHECK(p.cv.fills[0].x <= t.x && p.cv.fills[0].x + p.cv.fills[0].w >= t.x + t.w);
	CHECK_EQ(seen("```\n" H1 " = x;\n```"), std::string(H1 "|=|x;")); /* a block runs left to right */
}

TEST(blocks_get_a_dir_attribute) {
	CHECK_EQ(to_html("a\n\n1"), std::string("<p>a</p>\n<p>1</p>\n"));
	CHECK_EQ(to_html("a " H1), std::string("<p>a " H1 "</p>\n"));
	CHECK_EQ(to_html("1. " H1 " a"), std::string("<ol dir=\"rtl\">\n<li>" H1 " a</li>\n</ol>\n"));
	CHECK_EQ(to_html("# *" H1 "*"), std::string("<h1 dir=\"rtl\"><em>" H1 "</em></h1>\n"));
	/* Code sets no direction, and has none but left to right. */
	CHECK_EQ(to_html("`a` " H1), std::string("<p dir=\"rtl\"><code>a</code> " H1 "</p>\n"));
	CHECK_EQ(to_html("```\n" H1 "\n```"), std::string("<pre><code>" H1 "\n</code></pre>\n"));
	CHECK_EQ(to_html("> " H1 "\n>\n> a\n>\n> 1"),
			 std::string("<blockquote dir=\"rtl\">\n<p>" H1 "</p>\n<p dir=\"ltr\">a</p>\n<p>1</p>\n</blockquote>\n"));
	const std::string tip = to_html("> [!TIP]\n> " H1);
	CHECK(tip.find("<div dir=\"rtl\" class=\"admonition-tip\"><p class=\"admonition-title\">tip</p><p>" H1) == 0);
	CHECK_EQ(to_html("< & " H1), std::string("<p dir=\"rtl\">&lt; &amp; " H1 "</p>\n"));
	const std::string cell = to_html("|" H1 "|a|\n|:-|-|\n|a|" H1 "|");
	CHECK(cell.find("<table dir=\"rtl\">") != std::string::npos);
	CHECK(cell.find("<th dir=\"ltr\">a") != std::string::npos);
	CHECK(cell.find("<td dir=\"ltr\" align=\"left\">a") != std::string::npos);
}

TEST(direction_can_be_set) {
	CHECK_EQ(to_html(H1, Direction::Ltr), std::string("<p>" H1 "</p>\n"));
	CHECK_EQ(to_html("a", Direction::Rtl), std::string("<p dir=\"rtl\">a</p>\n"));
	CHECK(to_html("```\na\n```", Direction::Rtl).find("dir") == std::string::npos);
	CHECK_EQ(Page("a b!", 1000, Direction::Rtl).seen(), std::string("!|a|b"));
	CHECK_EQ(Page(H1 " " H2 "!", 1000, Direction::Ltr).seen(), std::string(H2 "|" H1 "|!"));
}

TEST(right_to_left_blocks_are_on_the_right) {
	for (double width : {200.0, 30.0}) { /* one line, two lines */
		Page p(H1 " " H2 "\n\na b", width);
		double left = 1e9, right = 0;
		for (const Text &t : p.cv.texts) {
			if (t.s == H1)
				right = std::max(right, t.x + t.w);
			if (t.s == "a")
				left = t.x;
		}
		CHECK(std::fabs(right - width) < 0.6);
		CHECK_EQ(left, 0.0);
	}
	Page t("|" H1 "|\n|:-|\n|" H1 " " H2 " " H3 "|\n|" H1 "|");
	double least = 1e9, most = 0;
	for (const Text &x : t.cv.texts)
		if (x.s == H1) {
			least = std::min(least, x.x);
			most = std::max(most, x.x);
		}
	CHECK(most > least); /* `:-` keeps a short cell on the left; the long one starts on the right */
}

TEST(quote_bars_are_where_the_text_starts) {
	Page l("> a", 200), r("> " H1, 200), n("> [!TIP]\n> " H1, 200);
	CHECK(l.cv.fills.size() == 1 && r.cv.fills.size() == 1 && n.cv.fills.size() == 1);
	if (l.cv.fills.empty() || r.cv.fills.empty() || n.cv.fills.empty())
		return;
	CHECK_EQ(l.cv.fills[0].x, 0.0);
	CHECK_EQ(r.cv.fills[0].x + r.cv.fills[0].w, 200.0);
	CHECK_EQ(n.cv.fills[0].x + n.cv.fills[0].w, 200.0);
	CHECK(r.cv.texts[0].x + r.cv.texts[0].w <= r.cv.fills[0].x - 5);
	CHECK(l.cv.texts[0].x >= 8);
}

TEST(list_markers_are_where_the_list_starts) {
	auto at = [](const Page &p, const std::string &t) {
		for (const Text &x : p.cv.texts)
			if (x.s == t)
				return x;
		return Text{"", -1, 0, 0};
	};
	Page n("1. " H1 "\n2. a", 200);
	CHECK(at(n, ".1").x > at(n, H1).x + at(n, H1).w); /* a full stop is on the far side of its number */
	CHECK(at(n, ".2").x > at(n, "a").x + at(n, "a").w);
	CHECK_EQ(at(n, ".1").x, at(n, ".2").x);
	CHECK(at(n, ".1").x + at(n, ".1").w <= 200 && at(n, H1).x + at(n, H1).w > 150);
	/* The mirror image of the same list from left to right. */
	Page l("1. bbbb", 200);
	CHECK(std::fabs(at(l, "1.").x - (200 - at(n, ".1").x - at(n, ".1").w)) <= 1);
	CHECK(std::fabs(at(l, "bbbb").x - (200 - at(n, H1).x - at(n, H1).w)) <= 1);

	Page b("- " H1 "\n- a", 200), m("- a\n- " H1, 200);
	CHECK(b.cv.fills.size() == 2 && m.cv.fills.size() == 2);
	for (const Box &f : b.cv.fills)
		CHECK(f.x > 180 && f.x + f.w <= 200);
	for (const Box &f : m.cv.fills)
		CHECK(f.x >= 0 && f.x + f.w < 20);
	CHECK(at(m, H1).x < 40); /* beside its bullet */

	/* A nested list is indented from the side of the outer one, whatever its own letters are. */
	for (const char *md : {"- " H1 "\n  - a", "- " H1 "\n- b\n  - a", "- " H1 "\n  1. b\n     - a"}) {
		Page i(md, 200);
		CHECK(at(i, "a").x > 100 && at(i, "a").x + at(i, "a").w < at(i, H1).x + at(i, H1).w);
	}
	Page o("- a\n  - " H1, 200);
	CHECK(at(o, H1).x > at(o, "a").x && at(o, H1).x < 80);
}

TEST(checkboxes_do_not_cover_text) {
	for (const char *md : {"- [ ] " H1, "- [ ] a", "- [ ] " H1 "\n- [ ] a", "- [ ] a\n- [ ] " H1}) {
		Page p(md, 200);
		CHECK(!p.cv.strokes.empty());
		for (const Box &b : p.cv.strokes) {
			CHECK(b.x >= 0 && b.x + b.w <= 200);
			for (const Text &t : p.cv.texts)
				if (t.base > b.y && t.base - 8 < b.y + b.h)
					CHECK(t.x >= b.x + b.w || t.x + t.w <= b.x);
		}
	}
	CHECK(Page("- [ ] " H1, 200).cv.strokes[0].x > 170);
}

TEST(table_columns_run_right_to_left) {
	Page p("|" H1 "|" H2 "|b|\n|-|-|-|\n|c|d|e|", 300);
	CHECK_EQ(p.seen(), std::string("b|" H2 "|" H1 "\ne|d|c"));
	double right = 0;
	for (const Box &f : p.cv.fills)
		right = std::max(right, f.x + f.w);
	CHECK(std::fabs(right - 300) <= 1); /* the table is on the right */
	for (const Text &t : p.cv.texts)
		CHECK(t.x >= 0 && t.x + t.w <= 300);
	CHECK_EQ(Page("|b|" H1 "|\n|-|-|\n|c|d|").seen(), std::string("b|" H1 "\nc|d"));
}
