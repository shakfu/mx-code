// SPDX-License-Identifier: MIT
/* markdown_pairs.h -- @autoclose for the Markdown markers * _ ~ and backtick.
 * Not for lines of a code block. True = handled; false = type as usual. */

#pragma once

#include "mxcode/core/editor.h"

namespace mxmd {

/* A marker wraps the selection. Without one, the closing markers come with the
 * first character of the word, not with the marker: until then, * may be a
 * list item or a product, and ``` a fence. */
bool type_marker(mxc::Editor &ed, uint32_t cp);

bool backspace_marker(mxc::Editor &ed); /* deletes both halves of an empty pair */

} // namespace mxmd
