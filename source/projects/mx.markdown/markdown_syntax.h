// SPDX-License-Identifier: MIT
/* markdown_syntax.h -- highlighting of Markdown source, line by line. Colors
 * only: the page comes from md4c. Only code fences carry over from line to
 * line, so emphasis that spans lines, setext headings and indented code are
 * not colored. */

#pragma once

#include "mxcode/syntax/syntax.h"

namespace mxmd {

class MarkdownSyntax : public mxc::Syntax {
  public:
	void update(const std::string &text, int revision) override;
	const std::vector<mxc::Token> &tokens(int line) override;
	bool in_code_block(int line) const { return mKinds[(size_t)line] == Line::Code; } /* after update() */

  private:
	enum class Line : char { Text, Fence, Code };
	void find_fences();

	std::vector<Line> mKinds;
	std::vector<std::vector<mxc::Token>> mTokens;
	std::vector<bool> mCached;
};

} // namespace mxmd
