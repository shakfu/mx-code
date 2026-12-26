// SPDX-License-Identifier: MIT
/* html_view.h -- lays out an HTML page and draws it on a Canvas. No Max
 * dependency: the external implements Canvas with jgraphics, the tests with a
 * recorder. Units are pixels, relative to the page. */

#pragma once

#include "mxcode/core/palette.h"

#include <memory>
#include <string>

namespace mxmd {

struct FontSpec {
	std::string family;
	double size = 12;
	bool bold = false, italic = false;
};

class Canvas {
  public:
	virtual ~Canvas() = default;

	/* Measuring: valid at any time. */
	virtual void *make_font(const FontSpec &f, double *ascent, double *descent) = 0;
	virtual void free_font(void *font) = 0;
	virtual double text_width(void *font, const char *utf8) = 0;
	virtual bool image_size(const std::string &src, double *w, double *h) = 0; /* false = no such image */

	/* Drawing: called only from HtmlView::draw. */
	virtual void text(void *font, const char *utf8, double x, double baseline, const mxc::Color &c) = 0;
	virtual void fill(double x, double y, double w, double h, double radius, const mxc::Color &c) = 0;
	virtual void stroke(double x, double y, double w, double h, double radius, double line, const mxc::Color &c) = 0;
	virtual void image(const std::string &src, double x, double y, double w, double h) = 0;
	virtual void push_clip(double x, double y, double w, double h) = 0;
	virtual void pop_clip() = 0;
};

class HtmlView {
  public:
	explicit HtmlView(Canvas &canvas);
	~HtmlView();

	/* `body` is an HTML fragment, `css` its style sheet. */
	void set(const std::string &body, const std::string &css);

	/* Lays the page out `width` wide; cheap when nothing changed. */
	void layout(double width);
	double height() const;

	/* Draws the page with its top left corner at (x, y); (cx, cy, cw, ch) is the visible area. */
	void draw(double x, double y, double cx, double cy, double cw, double ch);

	/* The pointer; true = redraw. */
	bool move(double x, double y);
	bool leave();
	void down(double x, double y);
	std::string up(double x, double y); /* href of the link clicked, or "" */
	bool over_link() const;

	/* Top of the element with this id; false = none. */
	bool find(const std::string &id, double *y) const;

  private:
	struct Impl;
	std::unique_ptr<Impl> d;
};

} // namespace mxmd
