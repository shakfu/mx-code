// SPDX-License-Identifier: MIT
/* mx.code.cpp -- the minimal adapter: a plain text editor that sends
 * `code <text>`. No grammar: the default Syntax (no highlighting, Block
 * evaluates the line). The reference for a language adapter. */

#include "mxcode/max/mxcode.h"

namespace {

class Plain : public mxc::Language {
  public:
	using Language::Language;
	mxc::Syntax &syntax() override { return mSyntax; }

  private:
	mxc::Syntax mSyntax;
};

/* No highlighting, checking or status bar. */
void init(t_class *c) {
	for (const char *unused :
		 {"keywordcolor", "builtincolor", "functioncolor", "typecolor", "metacolor", "stringcolor", "escapecolor",
		  "numbercolor", "specialcolor", "commentcolor", "bracketcolor", "operatorcolor", "barhighlight", "errorcolor",
		  "warningcolor"})
		CLASS_ATTR_INVISIBLE(c, unused, 0);
}

} // namespace

void ext_main(void *r) {
	mxc::Spec s;
	s.name = "mx.code";
	s.create = [](t_mxcode *x) -> mxc::Language * { return new Plain(x); };
	s.init = init;
	s.label = "text";
	s.outlet_assist = "code <text>";
	s.hint = "shift-ret line | cmd-shift-ret all";
	s.color_labels[mxc::RoleBar] = "Completion Popup Color";
	mxc::register_class(s);
}
