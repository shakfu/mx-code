#ifndef LH_EL_TEXT_H
#define LH_EL_TEXT_H

#include "element.h"
#include "document.h"

namespace litehtml
{
	class el_text : public element
	{
	public:
		struct visual_run
		{
			string text;
			pixel_t x; // from the left of the element
			pixel_t width;
		};
	protected:
		std::vector<visual_run> m_visual_runs; // empty: the text is drawn whole
		string			m_text;
		string			m_transformed_text;
		size			m_size;
		bool			m_use_transformed;
		bool			m_draw_spaces;
	public:
		el_text(const char* text, const document::ptr& doc);

		void				get_text(string& text) const override;
		void				compute_styles(bool recursive) override;
		bool				is_text() const override { return true; }
		const string&		shown_text() const { return m_use_transformed ? m_transformed_text : m_text; }
		void				set_visual_runs(std::vector<visual_run> runs) { m_visual_runs = std::move(runs); }

		void draw(uint_ptr hdc, pixel_t x, pixel_t y, const position *clip, const std::shared_ptr<render_item> &ri) override;
		string				dump_get_name() override;
		std::vector<std::tuple<string, string>> dump_get_attrs() override;
	protected:
		void				get_content_size(size& sz, pixel_t max_width) override;
	};
}

#endif  // LH_EL_TEXT_H
