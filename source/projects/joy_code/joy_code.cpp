// SPDX-License-Identifier: MIT
/* joy_code.cpp -- the editor for [joy], [joy~] and [dsp_graph~] on mxcode:
 * two dialects (Joy, DSP) chosen by @dialect or by a file's extension,
 * vocabulary highlighting and completion, signatures in the status bar. */

#include "mxcode/max/mxcode.h"

#include "joy_syntax.h"

using namespace mxc;
using namespace joyc;

struct t_joy_code {
	t_mxcode base;
	t_symbol *dialect;
	long autorun; /* send the document once the patcher has loaded */
};

static bool joy_head(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
static bool joy_tail(char c) { return joy_head(c) || (c >= '0' && c <= '9') || c == '-' || c == '?' || c == '!'; }

static void send_code(t_mxcode *x, const std::string &code) {
	t_atom a;
	atom_setsym(&a, gensym(code.c_str()));
	outlet_anything((t_outlet *)x->outlet, gensym("code"), 1, &a);
}

/* bang: the whole document, as Cmd-Shift-Return sends it with no selection. */
static void joy_code_bang(t_joy_code *x) {
	const std::string &text = x->base.st->ed.text();
	if (!text.empty())
		send_code(&x->base, text);
}

namespace {

class Joy : public Language {
  public:
	explicit Joy(t_mxcode *x) : Language(x) { px()->dialect = gensym("joy"); }

	Syntax &syntax() override { return mSyn; }

	void emit(const std::string &code, const EvalSpan &, EvalMode, int) override { send_code(x, dedent(code)); }

	std::string title_right() override { return dialect_name(mSyn.dialect()); }
	std::string save_ext() override { return dialect_name(mSyn.dialect()); }
	bool accepts_drop() override { return mSyn.dialect() != DialectDsp; } /* DSP has no string literal */

	/* The word under the caret and its signature; else the default (an error message). */
	std::vector<StatusPart> status() override {
		State &st = *x->st;
		mSyn.update(st.ed.text(), st.ed.revision());
		const std::string w = mSyn.word_at(st.ed.caret());
		const Word *word = w.empty() ? nullptr : find_word(mSyn.dialect(), w);
		if (!word || word->sig.empty())
			return {};
		return {{word->name, RoleBarHighlight, 1}, {"  " + word->sig, RoleText, 0.55}};
	}

	/* A .joy or .dsp file sets @dialect; other extensions keep it. */
	void on_text_reset(const std::string &path) override {
		Dialect d;
		if (dialect_for_path(path, &d) && d != mSyn.dialect())
			object_attr_setsym(x, gensym("dialect"), gensym(dialect_name(d)));
	}

	void on_ready() override {
		if (px()->autorun) /* deferred: the outlet has no connections yet */
			defer_low(x, (method)joy_code_bang, nullptr, 0, nullptr);
	}

	/* Grammar, query and completion vocabulary of `d`. */
	void apply_dialect(Dialect d) {
		mSyn.set_dialect(d);
		invalidate_marks();
		std::vector<CompletionItem> vocab;
		for (const Word &w : vocabulary(d)) {
			CompletionItem it;
			it.label = it.insert = w.name;
			it.detail = w.sig;
			it.kind = w.role == RoleKeyword ? Words::KindKeyword : Words::KindFunction;
			vocab.push_back(it);
		}
		set_vocabulary(x, std::move(vocab));
	}

  private:
	t_joy_code *px() const { return (t_joy_code *)x; }

	JoySyntax mSyn;
};

} // namespace

static t_max_err dialect_set(t_joy_code *x, void *attr, long argc, t_atom *argv) {
	const std::string name = join_atoms(argc, argv);
	Dialect d;
	if (!dialect_find(name, &d)) {
		object_error((t_object *)x, "unknown dialect '%s'; available: joy dsp", name.c_str());
		return MAX_ERR_GENERIC;
	}
	x->dialect = gensym(dialect_name(d));
	if (x->base.lang) {
		static_cast<Joy *>(x->base.lang)->apply_dialect(d);
		redraw(&x->base);
	}
	return MAX_ERR_NONE;
}

static void init(t_class *c) {
	class_addmethod(c, (method)joy_code_bang, "bang", 0);

	CLASS_ATTR_SYM(c, "dialect", 0, t_joy_code, dialect);
	CLASS_ATTR_ACCESSORS(c, "dialect", NULL, dialect_set);
	CLASS_ATTR_ENUM(c, "dialect", 0, "joy dsp");
	CLASS_ATTR_DEFAULT_SAVE_PAINT(c, "dialect", 0, "joy");

	CLASS_ATTR_LONG(c, "autorun", 0, t_joy_code, autorun);
	CLASS_ATTR_STYLE(c, "autorun", 0, "onoff");
	CLASS_ATTR_DEFAULT_SAVE(c, "autorun", 0, "0");
}

void ext_main(void *r) {
	Spec s;
	s.name = "joy_code";
	s.size = sizeof(t_joy_code);
	s.create = [](t_mxcode *x) -> Language * {
		Joy *j = new Joy(x);
		j->apply_dialect(DialectJoy);
		return j;
	};
	s.init = init;
	s.label = "joy";
	s.ext = "joy";
	s.outlet_assist = "code messages for [joy], [joy~], [dsp_graph~]";
	s.chars = WordChars{joy_head, joy_tail};
	s.statusbar = true;
	s.snippets = true;
	s.color_attrs[RoleType] = "combinatorcolor";
	s.color_attrs[RoleMeta] = "constantcolor";
	s.color_attrs[RoleEscape] = "charcolor";
	register_class(s);
}
