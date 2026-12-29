// SPDX-License-Identifier: MIT
/* markdown.h -- Markdown to HTML, and the style sheet it is shown with. */

#pragma once

#include "mxcode/core/palette.h"

#include <string>

namespace mxmd {

/* Auto: each block follows its first letter, code aside. Rtl: every block but
 * code runs right to left. */
enum class Direction { Auto, Ltr, Rtl };

/* GitHub Markdown (tables, task lists, strikethrough, bare URLs, admonitions,
 * footnotes) to an HTML fragment. Raw HTML is escaped. Text nested deeper than
 * the renderer can recurse becomes one <pre>. A block has a `dir` attribute
 * when its direction differs from the block around it. */
std::string to_html(const std::string &markdown, Direction direction = Direction::Auto);

struct Style {
	std::string font = "Arial";
	double size = 12;
	mxc::Color text, link;
	bool fit_images = false; /* scale an image down to the page's width; else it is cut off */
	bool operator==(const Style &o) const;
};

std::string style_sheet(const Style &s);

/* A complete page, for jweb or a file. */
std::string page(const std::string &body, const std::string &css);

/* http, https and mailto: what a click may hand to the browser. */
bool is_web_url(const std::string &url);

/* The local path an image source names, percent-decoded; "" for a URL or a network path. */
std::string image_path(const std::string &src);

} // namespace mxmd
