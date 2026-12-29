// SPDX-License-Identifier: MIT
/* mx.markdown.cpp -- a comment that holds Markdown. The box is mx.code's
 * editor (the source) and its aside (the rendered page); @view picks which are
 * visible. The page is HTML laid out by litehtml and drawn with jgraphics, so
 * it scales, layers and prints like any other box.
 *
 * Like comment, the page is edited in place only in an unlocked patcher, unless
 * @editlocked is on. Max gives an unlocked box no clicks or keys, except through
 * its own text field. So the box has one: hidden while idle, and with the
 * source, in place of the page, while Max edits it. */

#include "mxcode/max/mxcode.h"

#include "ext_systhread.h"
#include "ext_systime.h"
#include "html_view.h"
#include "markdown.h"
#include "markdown_pairs.h"
#include "markdown_syntax.h"
#include "mxcode/core/paths.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>

namespace {

struct t_mxmd {
	t_mxcode ed; /* first */
	t_symbol *view;
	t_symbol *fontname;
	t_symbol *direction;
	long bgfill, fitimages, editlocked;
};

t_symbol *s_auto, *s_split, *s_rendered, *s_ltr, *s_rtl;

constexpr double kPad = 6;
constexpr int kSyncField = 1; /* action id */

class Markdown : public mxc::Language, public mxmd::Canvas {
  public:
	explicit Markdown(t_mxcode *x) : Language(x), mView(new mxmd::HtmlView(*this)) {
		md()->view = s_auto;
		md()->fontname = gensym("Arial");
		md()->direction = s_auto;
		md()->bgfill = md()->fitimages = md()->editlocked = 0;
	}
	~Markdown() override {
		mView.reset(); /* frees its fonts through this */
		for (auto &i : mImages)
			if (i.second)
				jgraphics_surface_destroy(i.second);
	}

	mxc::Syntax &syntax() override { return mSyntax; }

	bool key(long keycode, bool cmd, bool shift, bool alt) override {
		if (keycode == JKEY_ESC && mEditing && !x->st->comp.is_open()) {
			mEditing = false;
			return true;
		}
		if (keycode == JKEY_RETURN && cmd) {
			send_html();
			return true;
		}
		return false;
	}

	bool type_pair(uint32_t cp) override { return !in_code_block() && mxmd::type_marker(x->st->ed, cp); }
	bool backspace_pair() override { return !in_code_block() && mxmd::backspace_marker(x->st->ed); }
	bool in_code_block() {
		const mxc::Editor &ed = x->st->ed;
		mSyntax.update(ed.text(), ed.revision());
		return mSyntax.in_code_block(ed.line_of(ed.caret()));
	}

	/* ---- the page ---- */

	double editor_width(double box_w) override {
		if (field_editing())
			return 0;
		if (md()->view == s_split)
			return std::floor(box_w / 2);
		return editing_locked() ? box_w : 0;
	}

	void on_focus(bool focused) override {
		if (!focused)
			mEditing = false;
	}

	/* Also while editing in place, to show where the box is. */
	double border(t_jrgba *c) override {
		const bool editing = editing_locked() || mFieldOn;
		if (editing)
			*c = mxc::color(x, mxc::RoleCaret);
		else
			*c = {mStyle.text.r, mStyle.text.g, mStyle.text.b, 0.4};
		return x->border || editing ? 1 : 0;
	}

	void paint_aside(t_object *pv, t_jgraphics *g, const t_rect &r) override {
		mG = g;
		if (md()->bgfill)
			fill(r.x, r.y, r.width, r.height, 0, role(mxc::RoleBg));
		if (update_field(pv)) {
			mG = nullptr;
			return; /* Max draws the source */
		}
		prepare(pv, r.width);
		mScroll = std::max(0.0, std::min(mScroll, max_scroll()));
		push_clip(r.x, r.y, r.width, r.height);
		mView->draw(r.x + kPad, r.y + kPad - mScroll, r.x, r.y, r.width, r.height);
		if (max_scroll() > 0) {
			const double track = r.height - 4, total = r.height + max_scroll();
			const double h = std::max(16.0, track * r.height / total);
			mxc::Color c = mStyle.text;
			c.a = 0.3;
			fill(r.x + r.width - 5, r.y + 2 + (track - h) * mScroll / max_scroll(), 3, h, 1.5, c);
		}
		pop_clip();
		mG = nullptr;
	}

	void mouse_aside(mxc::Mouse kind, t_object *pv, t_pt pt, long modifiers, double dy) override {
		if (field_editing())
			return;
		prepare(pv, x->st->full_w - x->st->box_w);
		const double px = pt.x - kPad, py = pt.y - kPad + mScroll;
		switch (kind) {
		case mxc::Mouse::Move:
			if (mView->move(px, py))
				mxc::redraw(x);
			jmouse_setcursor(pv, (t_object *)x, mView->over_link() ? JMOUSE_CURSOR_POINTINGHAND : JMOUSE_CURSOR_ARROW);
			break;
		case mxc::Mouse::Leave:
			if (mView->leave())
				mxc::redraw(x);
			break;
		case mxc::Mouse::Wheel:
			mScroll = std::max(0.0, std::min(max_scroll(), mScroll - dy * x->fontsize * 1.4 * x->scrollspeed));
			mxc::redraw(x);
			break;
		case mxc::Mouse::Down:
			if (modifiers & (eRightButton | ePopupMenu))
				break;
			mView->down(px, py);
			if (!mView->over_link() && double_click(pt) && md()->view == s_auto && md()->editlocked && !x->readonly)
				mEditing = true;
			mxc::redraw(x);
			break;
		case mxc::Mouse::Up: {
			const std::string url = mView->up(px, py);
			mxc::redraw(x);
			if (!url.empty())
				follow(url); /* last: the outlet may free the box */
			break;
		}
		case mxc::Mouse::Drag:
			break;
		}
	}

	/* ---- the text field ---- */

	void on_ready() override {
		t_object *f = field();
		if (!f)
			return;
		object_attr_setchar(f, gensym("visible"), 0); /* only the idle text; the page is there */
		textfield_set_editonclick(f, 0);
		textfield_set_selectallonedit(f, 0); /* else the first key replaces the source */
		textfield_set_wordwrap(f, 1);
		textfield_set_wantsreturn(f, 1);
		textfield_set_textmargins(f, kPad, kPad, kPad, kPad);
		object_attr_setchar(f, gensym("dontsave"), 1); /* jsave has the source */
		keep_size();
		sync_field();
	}

	void on_save() override { take_field(); }

	void action(int id) override {
		if (id == kSyncField)
			sync_field();
	}

	/* The field's text, when Max changed it, becomes the source. */
	void take_field() {
		if (!field() || !field_changed())
			return;
		mFieldText = field_text();
		mxc::replace_text(x, mFieldText);
		mFieldRev = x->st->ed.revision();
	}

	t_jrgba text_color() const { return {mStyle.text.r, mStyle.text.g, mStyle.text.b, 1}; }

	/* ---- messages ---- */

	void send_html() {
		const std::string s = mxmd::page(mxmd::to_html(x->st->ed.text(), direction()), mxmd::style_sheet(style(nullptr)));
		t_atom a;
		atom_setsym(&a, gensym(s.c_str()));
		outlet_anything((t_outlet *)x->outlet, gensym("html"), 1, &a);
	}

	/* Makes the box as tall as the page. */
	void fit() {
		t_size s;
		if (jbox_get_patching_size((t_object *)x, &s) != MAX_ERR_NONE)
			return;
		const double w = s.width - editor_width(s.width);
		prepare(nullptr, w);
		s.height = std::ceil(mView->height() + 2 * kPad);
		jbox_set_patching_size((t_object *)x, &s);
	}

	/* ---- Canvas ---- */

	void *make_font(const mxmd::FontSpec &f, double *ascent, double *descent) override {
		t_jfont *o = jfont_create(f.family.c_str(), f.italic ? JGRAPHICS_FONT_SLANT_ITALIC : JGRAPHICS_FONT_SLANT_NORMAL,
								  f.bold ? JGRAPHICS_FONT_WEIGHT_BOLD : JGRAPHICS_FONT_WEIGHT_NORMAL, f.size);
		t_jgraphics_font_extents e = {};
		if (o)
			jfont_extents(o, &e);
		if (e.ascent > 0 && e.descent >= 0) {
			*ascent = e.ascent;
			*descent = e.descent;
		}
		return o;
	}
	void free_font(void *font) override {
		if (font)
			jfont_destroy((t_jfont *)font);
	}
	double text_width(void *font, const char *utf8) override {
		double w = 0, h = 0;
		if (font)
			jfont_text_measure((t_jfont *)font, utf8, &w, &h);
		return w;
	}
	void text(void *font, const char *utf8, double tx, double baseline, const mxc::Color &c) override {
		if (!font)
			return;
		source(c);
		jgraphics_select_jfont(mG, (t_jfont *)font);
		jgraphics_move_to(mG, tx, baseline);
		jgraphics_show_text(mG, utf8);
	}
	void fill(double rx, double ry, double w, double h, double radius, const mxc::Color &c) override {
		source(c);
		path(rx, ry, w, h, radius);
		jgraphics_fill(mG);
	}
	void stroke(double rx, double ry, double w, double h, double radius, double line, const mxc::Color &c) override {
		source(c);
		jgraphics_set_line_width(mG, line);
		path(rx, ry, w, h, radius);
		jgraphics_stroke(mG);
	}
	bool image_size(const std::string &src, double *w, double *h) override {
		t_jsurface *s = surface(src);
		if (!s)
			return false;
		*w = jgraphics_image_surface_get_width(s);
		*h = jgraphics_image_surface_get_height(s);
		return *w > 0 && *h > 0;
	}
	void image(const std::string &src, double rx, double ry, double w, double h) override {
		double iw, ih;
		if (image_size(src, &iw, &ih))
			jgraphics_image_surface_draw(mG, surface(src), t_rect{0, 0, iw, ih}, t_rect{rx, ry, w, h});
	}
	void push_clip(double rx, double ry, double w, double h) override {
		jgraphics_save(mG);
		jgraphics_clip(mG, rx, ry, w, h);
	}
	void pop_clip() override { jgraphics_restore(mG); }

  private:
	t_mxmd *md() const { return (t_mxmd *)x; }

	t_object *field() const { return jbox_get_textfield((t_object *)x); }
	std::string field_text() const {
		char *t = nullptr;
		long size = 0; /* the capacity */
		object_method(field(), gensym("gettextptr"), &t, &size);
		return t && size > 0 ? std::string(t, strnlen(t, (size_t)size)) : mFieldText;
	}
	bool field_editing() const { return field() && object_attr_getlong(field(), gensym("isediting")); }
	bool editing_locked() const { return mEditing && md()->editlocked && md()->view == s_auto; }
	bool field_allowed() const { return !x->readonly && md()->view != s_rendered; }

	/* From paint, which Max calls when editing starts and ends; no other event
	 * covers both. Changes to the text or the box size wait until after it. */
	bool update_field(t_object *pv) {
		if (!field())
			return false;
		const bool on = field_editing();
		if (on != mFieldOn) {
			mFieldOn = on;
			mResized = !on;
			mEditing = false;
		}
		if (on)
			return true;
		mResized |= field_changed();
		if (!mResized)
			keep_size();
		if (mResized || (field_stale() && !patcherview_get_locked(pv)))
			mxc::queue_action(x, kSyncField);
		return false;
	}

	/* Max's undo of an edit restores the field, and tells the box nothing. */
	bool field_changed() const {
		return field_text() != mFieldText;
	}

	bool field_stale() const {
		return mFieldRev != x->st->ed.revision() || mFieldAllowed != field_allowed();
	}

	void sync_field() {
		t_object *f = field();
		if (!f || field_editing())
			return;
		if (!mResized)
			keep_size();
		take_field();
		if (field_stale()) {
			mFieldRev = x->st->ed.revision();
			mFieldAllowed = field_allowed();
			mFieldText = x->st->ed.text();
			object_attr_setchar(f, gensym("editwhenunlocked"), mFieldAllowed);
			object_method(f, gensym("settext"), mFieldText.c_str());
		}
		restore_size();
		mResized = false;
	}

	/* Max fits the box to the field's text; the box keeps the size it had. */
	void keep_size() {
		jbox_get_patching_size((t_object *)x, &mSize);
		jbox_get_presentation_size((t_object *)x, &mPresSize);
	}
	void restore_size() {
		t_object *b = (t_object *)x;
		t_size s;
		if (jbox_get_patching_size(b, &s) == MAX_ERR_NONE && (s.width != mSize.width || s.height != mSize.height))
			jbox_set_patching_size(b, &mSize);
		if (jbox_get_presentation_size(b, &s) == MAX_ERR_NONE &&
			(s.width != mPresSize.width || s.height != mPresSize.height))
			jbox_set_presentation_size(b, &mPresSize);
	}

	mxc::Color role(int r) const {
		const t_jrgba &c = x->colors[r];
		return {c.red, c.green, c.blue, c.alpha};
	}

	mxmd::Direction direction() const {
		const t_symbol *d = md()->direction;
		return d == s_rtl ? mxmd::Direction::Rtl : d == s_ltr ? mxmd::Direction::Ltr : mxmd::Direction::Auto;
	}

	/* With a background, the theme's colors; without one, black or white text by
	 * the patcher's own background. */
	mxmd::Style style(t_object *pv) const {
		mxmd::Style s;
		s.font = mxc::sym_str(md()->fontname);
		s.size = std::max(6.0, std::min(48.0, x->fontsize));
		s.fit_images = md()->fitimages != 0;
		if (md()->bgfill) {
			s.text = role(mxc::RoleText);
			s.link = role(mxc::RoleMatch);
			s.link.a = 1;
			return s;
		}
		t_jrgba bg = {0.9, 0.9, 0.9, 1};
		if (t_object *p = jbox_get_patcher((t_object *)x)) {
			/* jpatcher_get_editing_bgcolor is declared by the SDK, not exported by Max. */
			t_symbol *attr = gensym(pv && !patcherview_get_locked(pv) ? "editing_bgcolor" : "locked_bgcolor");
			if (!object_attr_get(p, attr) || object_attr_getjrgba(p, attr, &bg) != MAX_ERR_NONE)
				jpatcher_get_bgcolor(p, &bg);
		}
		const bool dark = 0.299 * bg.red + 0.587 * bg.green + 0.114 * bg.blue < 0.5;
		s.text = dark ? mxc::Color{0.92, 0.92, 0.92, 1} : mxc::Color{0.1, 0.1, 0.1, 1};
		s.link = dark ? mxc::Color{0.45, 0.72, 1, 1} : mxc::Color{0.02, 0.35, 0.8, 1};
		return s;
	}

	/* Brings the page up to date with the text, the colors and the width. */
	void prepare(t_object *pv, double w) {
		const mxmd::Style s = style(pv);
		const int rev = x->st->ed.revision();
		const bool editable = !x->readonly && (md()->editlocked || !pv || !patcherview_get_locked(pv));
		const bool hint = x->st->ed.length() == 0 && md()->view == s_auto && editable;
		if (rev != mRev || hint != mHint || md()->direction != mDirection || !(s == mStyle)) {
			mView->set(hint ? "<p>Double-click to write Markdown.</p>" : mxmd::to_html(x->st->ed.text(), direction()),
					   mxmd::style_sheet(s));
			mRev = rev;
			mHint = hint;
			mDirection = md()->direction;
			mStyle = s;
		}
		mView->layout(w - 2 * kPad);
	}

	double max_scroll() const { return std::max(0.0, mView->height() + 2 * kPad - x->st->box_h); }

	bool double_click(t_pt pt) {
		const unsigned now = systime_ms();
		const bool twice = now - mClickT <= 400 && std::fabs(pt.x - mClick.x) <= 4 && std::fabs(pt.y - mClick.y) <= 4;
		mClickT = twice ? 0 : now;
		mClick = pt;
		return twice;
	}

	void follow(const std::string &url) {
		if (url[0] == '#') {
			double y = 0;
			if (mView->find(url.substr(1), &y))
				mScroll = std::max(0.0, std::min(max_scroll(), y));
			return;
		}
		t_atom a;
		atom_setsym(&a, gensym(url.c_str()));
		t_object *max = (t_object *)gensym("max")->s_thing;
		if (mxmd::is_web_url(url) && max)
			typedmess(max, gensym("launchbrowser"), 1, &a);
		outlet_anything((t_outlet *)x->outlet, gensym("link"), 1, &a);
	}

	/* The image at `src`, relative to @file or in Max's search path. Null (also
	 * remembered) when there is none. */
	t_jsurface *surface(const std::string &src) {
		auto it = mImages.find(src);
		if (it != mImages.end())
			return it->second;
		t_jsurface *&s = mImages[src];
		s = nullptr;
		const std::string rel = mxmd::image_path(src), file = mxc::resolve(x->file);
		if (rel.empty())
			return nullptr;
		std::string full = mxc::resolve(gensym(rel.c_str()));
		if (!mxc::is_absolute_path(rel) && !file.empty())
			full = file.substr(0, file.find_last_of('/') + 1) + rel;
		char name[MAX_PATH_CHARS];
		short vol = 0;
		if (path_frompathname(full.c_str(), &vol, name) == MAX_ERR_NONE)
			s = jgraphics_image_surface_create_from_file(name, vol);
		return s;
	}

	void source(const mxc::Color &c) { jgraphics_set_source_rgba(mG, c.r, c.g, c.b, c.a); }
	void path(double rx, double ry, double w, double h, double radius) {
		if (radius <= 0)
			jgraphics_rectangle(mG, rx, ry, w, h);
		else if (2 * radius >= w && 2 * radius >= h)
			jgraphics_ellipse(mG, rx, ry, w, h);
		else
			jgraphics_rectangle_rounded(mG, rx, ry, w, h, 2 * radius, 2 * radius);
	}

	mxmd::MarkdownSyntax mSyntax;
	std::map<std::string, t_jsurface *> mImages;
	std::unique_ptr<mxmd::HtmlView> mView;
	mxmd::Style mStyle;
	t_jgraphics *mG = nullptr; /* during paint_aside */
	int mRev = -1;
	bool mHint = false;
	bool mEditing = false;	/* in the themed editor, see @editlocked */
	t_symbol *mDirection = nullptr;
	bool mFieldOn = false;	/* Max is editing the text field */
	bool mResized = false;	/* Max changed the text; the size is not restored yet */
	int mFieldRev = -1;		/* the source the field has, */
	std::string mFieldText; /* its text, and whether it can be edited */
	bool mFieldAllowed = false;
	t_size mSize = {0, 0}, mPresSize = {0, 0};
	double mScroll = 0;
	unsigned mClickT = 0;
	t_pt mClick = {0, 0};
};

Markdown *lang(t_mxmd *x) { return static_cast<Markdown *>(x->ed.lang); }

/* The editor and the page belong to the main thread; messages may not arrive on it. */
bool deferred(t_mxmd *x, method m, t_symbol *s, long argc, t_atom *argv) {
	if (systhread_ismainthread())
		return false;
	defer_low(x, m, s, (short)argc, argv);
	return true;
}

void md_set(t_mxmd *x, t_symbol *s, long argc, t_atom *argv) {
	if (!deferred(x, (method)md_set, s, argc, argv))
		mxc::replace_text(&x->ed, mxc::join_atoms(argc, argv));
}

void md_html_out(t_mxmd *x, t_symbol *s, long argc, t_atom *argv) {
	if (!deferred(x, (method)md_html_out, s, argc, argv))
		lang(x)->send_html();
}

void md_fit(t_mxmd *x, t_symbol *s, long argc, t_atom *argv) {
	if (!deferred(x, (method)md_fit, s, argc, argv))
		lang(x)->fit();
}

/* Max calls it when editing of the text field ends with a change. */
void md_enter(t_mxmd *x) { lang(x)->take_field(); }

/* Max asks for the color of the source it edits; else it uses @textcolor. */
void md_gettextdisplaycolor(t_mxmd *x, t_jrgba *c) { *c = lang(x)->text_color(); }

long md_keyfilter(t_mxmd *x, t_object *patcherview, long *keycode, long *modifiers, long *textcharacter) {
	if (*keycode != JKEY_ESC)
		return 1;
	t_atom rv;
	object_method_typed(patcherview, gensym("endeditbox"), 0, nullptr, &rv);
	return 0;
}

void init(t_class *c) {
	class_addmethod(c, (method)md_enter, "enter", A_CANT, 0);
	class_addmethod(c, (method)md_gettextdisplaycolor, "gettextdisplaycolor", A_CANT, 0);
	class_addmethod(c, (method)md_keyfilter, "keyfilter", A_CANT, 0);
	class_addmethod(c, (method)md_set, "set", A_GIMME, 0);
	class_addmethod(c, (method)md_set, "code", A_GIMME, 0); /* mx.code's output */
	class_addmethod(c, (method)md_html_out, "html", A_GIMME, 0);
	class_addmethod(c, (method)md_fit, "fit", A_GIMME, 0);

	/* This box evaluates and checks nothing, and has no status bar. */
	for (const char *unused : {"blink", "blinkduration", "blinkcolor", "barhighlight", "functioncolor", "bracketcolor",
							   "errorcolor", "warningcolor"})
		CLASS_ATTR_INVISIBLE(c, unused, 0);

	CLASS_ATTR_SYM(c, "view", 0, t_mxmd, view);
	CLASS_ATTR_LABEL(c, "view", 0, "View");
	CLASS_ATTR_CATEGORY(c, "view", 0, "Appearance");
	CLASS_ATTR_ENUM(c, "view", 0, "auto split rendered");
	CLASS_ATTR_DEFAULT_SAVE_PAINT(c, "view", 0, "auto");

	CLASS_ATTR_SYM(c, "fontname", 0, t_mxmd, fontname);
	CLASS_ATTR_LABEL(c, "fontname", 0, "Page Font");
	CLASS_ATTR_CATEGORY(c, "fontname", 0, "Appearance");
	CLASS_ATTR_STYLE(c, "fontname", 0, "font");
	CLASS_ATTR_DEFAULT_SAVE_PAINT(c, "fontname", 0, "Arial");

	CLASS_ATTR_SYM(c, "direction", 0, t_mxmd, direction);
	CLASS_ATTR_LABEL(c, "direction", 0, "Text Direction");
	CLASS_ATTR_CATEGORY(c, "direction", 0, "Appearance");
	CLASS_ATTR_ENUM(c, "direction", 0, "auto ltr rtl");
	CLASS_ATTR_DEFAULT_SAVE_PAINT(c, "direction", 0, "auto");

	CLASS_ATTR_LONG(c, "bgfill", 0, t_mxmd, bgfill);
	CLASS_ATTR_LABEL(c, "bgfill", 0, "Fill Page Background");
	CLASS_ATTR_CATEGORY(c, "bgfill", 0, "Appearance");
	CLASS_ATTR_STYLE(c, "bgfill", 0, "onoff");
	CLASS_ATTR_DEFAULT_SAVE_PAINT(c, "bgfill", 0, "0");

	CLASS_ATTR_LONG(c, "fitimages", 0, t_mxmd, fitimages);
	CLASS_ATTR_LABEL(c, "fitimages", 0, "Fit Images to Page Width");
	CLASS_ATTR_CATEGORY(c, "fitimages", 0, "Appearance");
	CLASS_ATTR_STYLE(c, "fitimages", 0, "onoff");
	CLASS_ATTR_DEFAULT_SAVE_PAINT(c, "fitimages", 0, "0");

	CLASS_ATTR_LONG(c, "editlocked", 0, t_mxmd, editlocked);
	CLASS_ATTR_LABEL(c, "editlocked", 0, "Edit When Locked");
	CLASS_ATTR_CATEGORY(c, "editlocked", 0, "Behavior");
	CLASS_ATTR_STYLE(c, "editlocked", 0, "onoff");
	CLASS_ATTR_DEFAULT_SAVE_PAINT(c, "editlocked", 0, "0");
}

} // namespace

void ext_main(void *r) {
	s_auto = gensym("auto");
	s_split = gensym("split");
	s_rendered = gensym("rendered");
	s_ltr = gensym("ltr");
	s_rtl = gensym("rtl");
	mxc::Spec s;
	s.name = "mx.markdown";
	s.size = sizeof(t_mxmd);
	s.create = [](t_mxcode *x) -> mxc::Language * { return new Markdown(x); };
	s.init = init;
	s.label = "markdown";
	s.ext = "md";
	s.hint = "Markdown | esc: show the page";
	s.inlet_assist = "set <markdown>, html, fit";
	s.outlet_assist = "link <url>, html <page>";
	s.width = 300;
	s.height = 120;
	s.titlebar = s.linenumbers = s.border = false;
	s.textfield = true;
	/* Not caretcolor: an attribute adds a method get<name>, and Max calls
	 * getcaretcolor(box, t_jrgba *) on a box that has a text field. */
	s.color_attrs[mxc::RoleCaret] = "cursorcolor";
	s.color_labels[mxc::RoleKeyword] = "Heading Color";
	s.color_labels[mxc::RoleBuiltin] = "Emphasis Color";
	s.color_labels[mxc::RoleType] = "Link Text Color";
	s.color_labels[mxc::RoleMeta] = "URL, Fence and Admonition Color";
	s.color_labels[mxc::RoleString] = "Code Color";
	s.color_labels[mxc::RoleEscape] = "Backslash Escape Color";
	s.color_labels[mxc::RoleNumber] = "Task Box Color";
	s.color_labels[mxc::RoleSpecial] = "Strong Emphasis Color";
	s.color_labels[mxc::RoleComment] = "Quote, Rule and Struck Text Color";
	s.color_labels[mxc::RoleOperator] = "List Marker and Table Line Color";
	s.color_labels[mxc::RoleMatch] = "Matching Bracket and Page Link Color";
	s.color_labels[mxc::RoleBar] = "Completion Popup Color";
	mxc::register_class(s);
}
