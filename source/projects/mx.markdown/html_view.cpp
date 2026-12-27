// SPDX-License-Identifier: MIT
/* html_view.cpp -- litehtml's document_container over a Canvas. */

#include "html_view.h"

#include "bidi.h"
#include "litehtml.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>

namespace lh = litehtml;

namespace mxmd {

namespace {

struct Font {
	void *font = nullptr;
	double size = 0, descent = 0;
	int lines = 0; /* text_decoration_line_* */
};

mxc::Color color(const lh::web_color &c) { return {c.red / 255.0, c.green / 255.0, c.blue / 255.0, c.alpha / 255.0}; }

/* The first name of a font-family list, unquoted. */
std::string first_family(const std::string &list) {
	std::string s = list.substr(0, list.find(','));
	const char *trim = " \t\"'";
	const size_t a = s.find_first_not_of(trim), b = s.find_last_not_of(trim);
	return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}

} // namespace

struct HtmlView::Impl : lh::document_container {
	Canvas &cv;
	lh::document::ptr doc;
	double width = -1, view_w = 300, view_h = 100;
	std::string clicked;
	bool link_cursor = false;

	explicit Impl(Canvas &c) : cv(c) {}

	/* ---- text ---- */

	lh::uint_ptr create_font(const lh::font_description &f, const lh::document *, lh::font_metrics *fm) override {
		auto *o = new Font;
		double ascent = f.size * 0.8;
		o->size = f.size;
		o->descent = f.size * 0.2;
		o->lines = f.decoration_line;
		o->font = cv.make_font({first_family(f.family), f.size, f.weight >= 600, f.style == lh::font_style_italic}, &ascent,
							   &o->descent);
		if (fm) {
			fm->font_size = f.size;
			fm->ascent = (float)ascent;
			fm->descent = (float)o->descent;
			fm->height = (float)(ascent + o->descent);
			fm->x_height = f.size * 0.5f;
			fm->ch_width = (float)cv.text_width(o->font, "0");
			fm->sub_shift = f.size / 5;
			fm->super_shift = f.size / 3;
			fm->draw_spaces = o->lines != 0; /* underlines are continuous */
		}
		return (lh::uint_ptr)o;
	}
	void delete_font(lh::uint_ptr h) override {
		auto *f = (Font *)h;
		if (f)
			cv.free_font(f->font);
		delete f;
	}
	float text_width(const char *s, lh::uint_ptr h) override { return (float)cv.text_width(((Font *)h)->font, s); }
	void draw_text(lh::uint_ptr, const char *s, lh::uint_ptr h, lh::web_color c, const lh::position &p) override {
		const Font &f = *(Font *)h;
		const double base = p.y + p.height - f.descent, line = std::max(1.0, f.size / 14);
		cv.text(f.font, s, p.x, base, color(c));
		if (f.lines & lh::text_decoration_line_underline)
			cv.fill(p.x, base + line, p.width, line, 0, color(c));
		if (f.lines & lh::text_decoration_line_line_through)
			cv.fill(p.x, base - f.size * 0.3, p.width, line, 0, color(c));
	}
	float pt_to_px(float pt) const override { return pt * 96 / 72; }
	float get_default_font_size() const override { return 12; }
	const char *get_default_font_name() const override { return "Arial"; }
	void transform_text(std::string &t, lh::text_transform how) override {
		bool start = true;
		for (char &c : t) {
			const unsigned char u = (unsigned char)c;
			if (how == lh::text_transform_uppercase || (how == lh::text_transform_capitalize && start))
				c = u < 128 ? (char)std::toupper(u) : c;
			else if (how == lh::text_transform_lowercase)
				c = u < 128 ? (char)std::tolower(u) : c;
			start = u == ' ';
		}
	}

	bool bidi_levels(const std::string &t, bool rtl, std::vector<unsigned char> &levels) override {
		return mxmd::bidi_levels(t, rtl, levels);
	}
	std::string bidi_display(const std::string &run) override { return mxmd::bidi_display(run); }

	/* ---- boxes ---- */

	void draw_list_marker(lh::uint_ptr, const lh::list_marker &m) override {
		const lh::position &p = m.pos;
		if (m.marker_type == lh::list_style_type_disc)
			cv.fill(p.x, p.y, p.width, p.height, p.width / 2, color(m.color));
		else if (m.marker_type == lh::list_style_type_circle)
			cv.stroke(p.x, p.y, p.width, p.height, p.width / 2, 1, color(m.color));
		else if (m.marker_type == lh::list_style_type_square)
			cv.fill(p.x, p.y, p.width, p.height, 0, color(m.color));
	}
	void draw_solid_fill(lh::uint_ptr, const lh::background_layer &l, const lh::web_color &c) override {
		const lh::position &b = l.border_box;
		if (c.alpha)
			cv.fill(b.x, b.y, b.width, b.height, l.border_radius.top_left_x, color(c));
	}
	void draw_borders(lh::uint_ptr, const lh::borders &b, const lh::position &p, bool) override {
		auto on = [](const lh::border &e) { return e.width > 0 && e.style > lh::border_style_hidden && e.color.alpha; };
		const double r = b.radius.top_left_x;
		if (r > 0 && on(b.left) && b.left.width == b.top.width && b.left.width == b.right.width &&
			b.left.width == b.bottom.width) {
			const double w = b.left.width;
			cv.stroke(p.x + w / 2, p.y + w / 2, p.width - w, p.height - w, r, w, color(b.left.color));
			return;
		}
		if (on(b.top))
			cv.fill(p.x, p.y, p.width, b.top.width, 0, color(b.top.color));
		if (on(b.bottom))
			cv.fill(p.x, p.y + p.height - b.bottom.width, p.width, b.bottom.width, 0, color(b.bottom.color));
		if (on(b.left))
			cv.fill(p.x, p.y, b.left.width, p.height, 0, color(b.left.color));
		if (on(b.right))
			cv.fill(p.x + p.width - b.right.width, p.y, b.right.width, p.height, 0, color(b.right.color));
	}
	void draw_linear_gradient(lh::uint_ptr, const lh::background_layer &,
							  const lh::background_layer::linear_gradient &) override {}
	void draw_radial_gradient(lh::uint_ptr, const lh::background_layer &,
							  const lh::background_layer::radial_gradient &) override {}
	void draw_conic_gradient(lh::uint_ptr, const lh::background_layer &,
							 const lh::background_layer::conic_gradient &) override {}
	void set_clip(const lh::position &p, const lh::border_radiuses &) override { cv.push_clip(p.x, p.y, p.width, p.height); }
	void del_clip() override { cv.pop_clip(); }

	/* ---- images ---- */

	void load_image(const char *, const char *, bool) override {}
	void get_image_size(const char *src, const char *, lh::size &sz) override {
		double w = 0, h = 0;
		if (src && cv.image_size(src, &w, &h)) {
			sz.width = (float)w;
			sz.height = (float)h;
		}
	}
	void draw_image(lh::uint_ptr, const lh::background_layer &l, const std::string &url, const std::string &) override {
		const lh::position &o = l.origin_box;
		cv.image(url, o.x, o.y, o.width, o.height);
	}

	/* ---- page ---- */

	void on_anchor_click(const char *url, const lh::element::ptr &) override { clicked = url ? url : ""; }
	void on_mouse_event(const lh::element::ptr &, lh::mouse_event) override {}
	void set_cursor(const char *c) override { link_cursor = c && !std::strcmp(c, "pointer"); }
	void get_viewport(lh::position &v) const override { v = lh::position(0, 0, (float)view_w, (float)view_h); }
	void get_media_features(lh::media_features &m) const override {
		m.type = lh::media_type_screen;
		m.width = m.device_width = (float)view_w;
		m.height = m.device_height = (float)view_h;
		m.color = 8;
		m.resolution = 96;
	}
	void get_language(std::string &lang, std::string &culture) const override {
		lang = "en";
		culture = "";
	}
	void set_caption(const char *) override {}
	void set_base_url(const char *) override {}
	void link(const lh::document::ptr &, const lh::element::ptr &) override {}
	void import_css(std::string &, const std::string &, std::string &) override {}
	lh::element::ptr create_element(const char *, const lh::string_map &, const lh::document::ptr &) override {
		return nullptr;
	}
};

HtmlView::HtmlView(Canvas &canvas) : d(new Impl(canvas)) {}
HtmlView::~HtmlView() { d->doc.reset(); /* frees its fonts through the container */ }

void HtmlView::set(const std::string &body, const std::string &css) {
	const std::string html = "<!DOCTYPE html><html><body>" + body + "</body></html>";
	d->link_cursor = false;
	d->doc = lh::document::createFromString(lh::estring(html, lh::encoding::utf_8), d.get(), lh::master_css, css);
	d->width = -1;
}

void HtmlView::layout(double width) {
	width = std::max(1.0, width);
	if (!d->doc || d->width == width)
		return;
	d->width = d->view_w = width;
	d->doc->media_changed();
	d->doc->render((float)width);
}

double HtmlView::height() const { return d->doc && d->width > 0 ? d->doc->height() : 0; }

void HtmlView::draw(double x, double y, double cx, double cy, double cw, double ch) {
	if (!d->doc || d->width <= 0)
		return;
	const lh::position clip((float)cx, (float)cy, (float)cw, (float)ch);
	d->doc->draw(0, (float)x, (float)y, &clip);
}

bool HtmlView::move(double x, double y) {
	lh::position::vector boxes;
	return d->doc && d->width > 0 && d->doc->on_mouse_over((float)x, (float)y, (float)x, (float)y, boxes);
}

bool HtmlView::leave() {
	lh::position::vector boxes;
	d->link_cursor = false;
	return d->doc && d->width > 0 && d->doc->on_mouse_leave(boxes);
}

void HtmlView::down(double x, double y) {
	lh::position::vector boxes;
	if (d->doc && d->width > 0)
		d->doc->on_lbutton_down((float)x, (float)y, (float)x, (float)y, boxes);
}

std::string HtmlView::up(double x, double y) {
	lh::position::vector boxes;
	d->clicked.clear();
	move(x, y); /* on_lbutton_up ignores its point */
	if (d->doc && d->width > 0)
		d->doc->on_lbutton_up((float)x, (float)y, (float)x, (float)y, boxes);
	return std::move(d->clicked);
}

bool HtmlView::over_link() const { return d->link_cursor; }

bool HtmlView::find(const std::string &id, double *y) const {
	const bool plain = !id.empty() && std::all_of(id.begin(), id.end(), [](unsigned char c) {
		return std::isalnum(c) || c == '-' || c == '_';
	});
	if (!plain || !d->doc || d->width <= 0)
		return false;
	const lh::element::ptr el = d->doc->root()->select_one("#" + id);
	if (!el)
		return false;
	*y = el->get_placement().y;
	return true;
}

} // namespace mxmd
