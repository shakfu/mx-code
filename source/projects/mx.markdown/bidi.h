// SPDX-License-Identifier: MIT
/* bidi.h -- the order of right-to-left text, by the Unicode bidirectional
 * algorithm (UAX #9). Text is UTF-8. */

#pragma once

#include <string>
#include <vector>

namespace mxmd {

/* The direction of the first letter: 1 = right to left, 0 = left to right,
 * -1 = no letter. `rtl_only`: 1 if any letter runs right to left, else -1. */
int first_direction(const std::string &text, bool rtl_only = false);

/* One embedding level per byte; odd = right to left. Each line feed ends a
 * paragraph. `rtl` is the direction of the paragraphs. False, and no levels,
 * when all of `text` runs left to right. */
bool bidi_levels(const std::string &text, bool rtl, std::vector<unsigned char> &levels);

/* A right-to-left run, for a canvas that finds the direction of a string from
 * its letters. Without letters it cannot, so that run is reversed here. */
std::string bidi_display(const std::string &run);

} // namespace mxmd
