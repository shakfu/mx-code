// SPDX-License-Identifier: MIT
/* The page on a recording canvas: every character is half the font size wide. */
#include "html_view.h"
#include "markdown.h"
#include "test.h"

#include <cstring>

using namespace mxmd;

namespace {

struct Text {
	std::string s;
	double x, base, w;
	FontSpec font;
	mxc::Color color;
};

struct Recorder : Canvas {
	std::vector<Text> texts;
	int fonts = 0, fills = 0, strokes = 0, images = 0, clips = 0;
	double image_w = 0, image_h = 0; /* of the last image drawn */

	void *make_font(const FontSpec &f, double *a, double *d) override {
		++fonts;
		*a = f.size * 0.8;
		*d = f.size * 0.2;
		return new FontSpec(f);
	}
	void free_font(void *f) override {
		--fonts;
		delete (FontSpec *)f;
	}
	double text_width(void *f, const char *s) override { return std::strlen(s) * ((FontSpec *)f)->size / 2; }
	bool image_size(const std::string &src, double *w, double *h) override {
		*w = 40;
		*h = 20;
		return src == "ok.png";
	}
	void text(void *f, const char *s, double x, double b, const mxc::Color &c) override {
		texts.push_back({s, x, b, text_width(f, s), *(FontSpec *)f, c});
	}
	void fill(double, double, double, double, double, const mxc::Color &) override { ++fills; }
	void stroke(double, double, double, double, double, double, const mxc::Color &) override { ++strokes; }
	void image(const std::string &, double, double, double w, double h) override {
		++images;
		image_w = w;
		image_h = h;
	}
	void push_clip(double, double, double, double) override { ++clips; }
	void pop_clip() override { --clips; }

	const Text *find(const std::string &s) const {
		for (const Text &t : texts)
			if (t.s == s)
				return &t;
		return nullptr;
	}
};

struct Page {
	Recorder cv;
	HtmlView v{cv};
	explicit Page(const std::string &md, double width = 300, bool fit_images = false) {
		Style s;
		s.fit_images = fit_images;
		s.link = {0, 0, 1, 1};
		v.set(to_html(md), style_sheet(s));
		v.layout(width);
		v.draw(0, 0, 0, 0, width, 10000);
	}
	std::string click(const Text &t) {
		v.down(t.x + 2, t.base - 2);
		return v.up(t.x + 2, t.base - 2);
	}
};

} // namespace

TEST(fonts_follow_the_markup) {
	Page p("# Big\n\nplain **bold** *slant* `mono`\n");
	const Text *big = p.cv.find("Big"), *plain = p.cv.find("plain"), *bold = p.cv.find("bold");
	const Text *slant = p.cv.find("slant"), *mono = p.cv.find("mono");
	CHECK(big && plain && bold && slant && mono);
	if (!(big && plain && bold && slant && mono))
		return;
	CHECK(big->font.size > plain->font.size && big->font.bold);
	CHECK(big->base < plain->base);
	CHECK(!plain->font.bold && plain->font.family == "Arial" && plain->font.size == 12);
	CHECK(bold->font.bold && slant->font.italic);
	CHECK(mono->font.family != "Arial");
	CHECK_EQ(plain->base, bold->base);
}

TEST(text_wraps_to_the_width) {
	Page wide("one two three four five six", 1000), narrow("one two three four five six", 60);
	CHECK(narrow.v.height() > wide.v.height());
	for (const Text &t : narrow.cv.texts)
		CHECK(t.x + t.w <= 60.5);
	const double h = narrow.v.height();
	narrow.v.layout(1000);
	CHECK(narrow.v.height() < h);
}

TEST(clicking_a_link_returns_its_url) {
	Page p("go [**here**](http://a.b/c?d=1&e) now");
	const Text *here = p.cv.find("here"), *now = p.cv.find("now");
	CHECK(here && now);
	if (!here || !now)
		return;
	CHECK_EQ(here->color.b, 1.0);
	CHECK_EQ(p.click(*here), std::string("http://a.b/c?d=1&e"));
	CHECK_EQ(p.click(*now), std::string(""));
	/* Pressed on the link, released elsewhere: no click. */
	p.v.down(here->x + 2, here->base - 2);
	CHECK_EQ(p.v.up(now->x + 2, now->base - 2), std::string(""));
}

TEST(pointer_over_a_link) {
	Page p("go [here](http://a.b)");
	const Text *here = p.cv.find("here"), *go = p.cv.find("go");
	CHECK(here && go);
	if (!here || !go)
		return;
	p.v.move(here->x + 2, here->base - 2);
	CHECK(p.v.over_link());
	p.v.move(go->x + 2, go->base - 2);
	CHECK(!p.v.over_link());
	p.v.move(here->x + 2, here->base - 2);
	p.v.leave();
	CHECK(!p.v.over_link());
}

TEST(lists_tables_images) {
	CHECK_EQ(Page("- a\n- b\n").cv.fills, 2);
	CHECK(Page("1. a\n2. b\n").cv.find("2."));
	CHECK(Page("- [x] a\n- [ ] b\n").cv.strokes == 2);
	Page t("|a|b|\n|-|-|\n|c|d|\n");
	CHECK(t.cv.find("a") && t.cv.find("d") && t.cv.find("a")->x < t.cv.find("d")->x);
	CHECK_EQ(Page("![x](ok.png)").cv.images, 1);
	CHECK_EQ(Page("![x](missing.png)").cv.images, 0);
}

TEST(images_wider_than_the_page) {
	auto size = [](const char *md, double width, bool fit) {
		Page p(md, width, fit);
		return std::to_string((int)p.cv.image_w) + "x" + std::to_string((int)p.cv.image_h);
	};
	const char *img = "![x](ok.png)", *cell = "|a|\n|-|\n|![x](ok.png)|\n"; /* 40 x 20 */
	CHECK_EQ(size(img, 30, false), std::string("40x20"));
	CHECK_EQ(size(img, 30, true), std::string("30x15"));
	CHECK_EQ(size(img, 300, true), std::string("40x20")); /* never enlarged */
	CHECK_EQ(size(cell, 300, true), std::string("40x20"));
}

TEST(tables_follow_the_font_size) {
	Recorder cv;
	HtmlView v(cv);
	Style s;
	s.size = 20;
	v.set(to_html("|a|\n|-|\n|b|\n"), style_sheet(s));
	v.layout(300);
	v.draw(0, 0, 0, 0, 300, 1000);
	CHECK(cv.find("b") && cv.find("b")->font.size == 20);
}

TEST(footnotes_have_targets) {
	Page p("a[^1]\n\nb\n\n[^1]: note\n");
	double y = 0;
	CHECK(p.v.find("fn-1", &y));
	CHECK(y > 0);
	CHECK(!p.v.find("none", &y));
	CHECK(!p.v.find("a,b{", &y));
}

TEST(fonts_and_clips_are_released) {
	Recorder cv;
	{
		HtmlView v(cv);
		v.layout(100); /* before any page */
		v.draw(0, 0, 0, 0, 10, 10);
		CHECK_EQ(v.up(1, 1), std::string(""));
		for (int i = 0; i < 3; ++i) {
			v.set(to_html("# a\n\n```\nb\n```\n"), style_sheet(Style()));
			v.layout(100);
			v.draw(0, 0, 0, 0, 100, 100);
		}
		CHECK(cv.fonts > 0);
	}
	CHECK_EQ(cv.fonts, 0);
	CHECK_EQ(cv.clips, 0);
}
