// SPDX-License-Identifier: MIT
/* joy_syntax.h -- `TsSyntax` for joy_code, in two dialects:
 *
 *   - Joy: tree-sitter-joy, statements end with '.'.
 *   - DSP: tree-sitter-joydsp, the libdsp RPN dialect, one definition per line.
 *
 * Over TsSyntax it adds: names classified from the dialect's vocabulary and
 * the document's definitions, DSP `| a b |` pipes as a bracket pair, Joy and
 * DSP indentation, the Block evaluation unit, and the name under the caret.
 *
 * Vocabulary tables come from vocab/ (see tools/ to regenerate). No Max
 * dependency. */

#pragma once

#include "mxcode/syntax/ts_syntax.h"

#include <string>
#include <unordered_set>
#include <vector>

namespace joyc {

enum Dialect { DialectJoy = 0, DialectDsp = 1, DialectCount };

const char *dialect_name(Dialect d); /* "joy", "dsp" */
bool dialect_find(const std::string &name, Dialect *out);
/* Dialect named by the extension of `path` (".joy", ".dsp", any case). */
bool dialect_for_path(const std::string &path, Dialect *out);

/* A builtin word of a dialect. */
struct Word {
	std::string name;
	std::string sig; /* stack signature or input count, "" when unknown */
	int role;        /* RoleBuiltin, RoleType (combinator), RoleKeyword or RoleSpecial */
};

/* Builtin vocabulary of `d`, sorted by name, unique. */
const std::vector<Word> &vocabulary(Dialect d);
const Word *find_word(Dialect d, const std::string &name); /* null when absent */

class JoySyntax : public mxc::TsSyntax {
  public:
	explicit JoySyntax(Dialect d = DialectJoy);

	/* Switches grammar and query; the next update() parses from scratch. */
	void set_dialect(Dialect d);
	Dialect dialect() const { return mDialect; }

	/* The name or operator touching `caret`, "" when none. */
	std::string word_at(int caret) const;

	mxc::BracketMatch match_bracket(int caret) const override;
	int indent_at(int caret, int tabwidth) const override;
	int reindent_at(int caret, int tabwidth) const override;
	/* Block: Joy takes the run of top-level items that ends with '.'; DSP a
	 * definition line, or the paragraph of expression lines. */
	mxc::EvalSpan eval_span(int caret, int sel_start, int sel_end, mxc::EvalMode mode) const override;

  protected:
	int classify(int start, int end) override;

  private:
	Dialect mDialect;
	std::unordered_set<std::string> mDefs; /* top-level definition names */
	int mDefsParse = -1;                   /* parses() when mDefs was built */
};

} // namespace joyc
