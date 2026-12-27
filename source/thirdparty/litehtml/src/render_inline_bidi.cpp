// Local addition, see VENDOR.md: right-to-left text.
// Lines are wrapped in logical order first. Then this moves their items to visual order.
#include "render_inline_context.h"
#include "document.h"
#include "document_container.h"
#include "el_text.h"
#include <algorithm>
#include <cstring>
#include <map>

namespace
{
	using namespace litehtml;

	// What is moved as a whole: an item, or a part of a text item with one embedding level.
	struct piece
	{
		line_box_item* item;
		string text;
		pixel_t width = 0;
		int level = -1;			// -1: the start or end of an inline element
		pixel_t x = 0;
		std::vector<render_item*> inside; // the inline elements around it
	};

	bool is_start(const line_box_item& item)
	{
		return item.get_type() == line_box_item::type_inline_start || item.get_type() == line_box_item::type_inline_continue;
	}

	// Rule L2 of the Unicode bidirectional algorithm.
	std::vector<size_t> visual_order(const std::vector<piece>& pieces)
	{
		std::vector<size_t> order(pieces.size());
		int highest = 0;
		for(size_t i = 0; i < order.size(); i++)
		{
			order[i] = i;
			highest = std::max(highest, pieces[i].level);
		}
		for(int level = highest; level > 0; level--)
		{
			for(size_t i = 0; i < order.size(); i++)
			{
				size_t end = i;
				while(end < order.size() && pieces[order[end]].level >= level) end++;
				std::reverse(order.begin() + i, order.begin() + end);
				i = std::max(i, end);
			}
		}
		return order;
	}

	// A start goes with the piece after it, an end with the piece before it.
	void set_marker_levels(std::vector<piece>& pieces)
	{
		int next = -1;
		for(auto p = pieces.rbegin(); p != pieces.rend(); ++p)
		{
			if(p->level >= 0) next = p->level;
			else if(is_start(*p->item)) p->level = next;
		}
		int last = -1;
		for(auto& p : pieces)
		{
			if(p.level < 0) p.level = std::max(last, 0);
			last = p.level;
		}
	}
}

void litehtml::render_item_inline_context::reorder_bidi()
{
	document_container* container = src_el()->get_document()->container();

	// The paragraph as it reads. Inline code is isolated, so its own order does not depend on the text around it.
	string text;
	std::vector<size_t> ends;
	for(const auto& line : m_line_boxes)
	{
		for(const auto& item : line->items())
		{
			const auto& el = item->get_el()->src_el();
			if(item->get_type() != line_box_item::type_text_part)
			{
				if(el->tag() == _code_ && item->get_type() != line_box_item::type_inline_continue)
				{
					text += is_start(*item) ? "\xE2\x81\xA6" : "\xE2\x81\xA9"; // LRI, PDI
				}
			} else if(el->is_break())
			{
				text += "\n";
			} else if(auto t = dynamic_cast<const el_text*>(el.get()))
			{
				text += t->shown_text();
			} else
			{
				text += "\xEF\xBF\xBC"; // object replacement character
			}
			ends.push_back(text.size());
		}
		text += line->ends_with_break() ? "\n" : " ";
	}

	const char* dir = nullptr;
	for(element::ptr el = src_el(); el && !dir; el = el->parent()) dir = el->get_attr("dir");
	std::vector<unsigned char> levels;
	if(!container->bidi_levels(text, dir && !strcmp(dir, "rtl"), levels) || levels.size() != text.size())
	{
		return;
	}

	struct boxes
	{
		position::vector old, now;
		size_t line = 0;
	};
	std::map<render_item*, boxes> inlines;
	std::vector<render_item*> open;
	size_t begin = 0;
	auto end = ends.begin();

	for(const auto& line : m_line_boxes)
	{
		if(line->items().empty())
		{
			begin++;
			continue;
		}

		std::vector<piece> pieces;
		std::vector<render_item*> on_line;
		for(const auto& item : line->items())
		{
			render_item* el = item->get_el().get();
			const size_t stop = *end++;
			if(item->get_type() != line_box_item::type_text_part)
			{
				if(is_start(*item))
				{
					open.push_back(el);
					on_line.push_back(el);
					if(!inlines.count(el)) el->get_inline_boxes(inlines[el].old);
				}
				pieces.push_back({item.get(), "", item->width(), -1, 0, open});
				if(!is_start(*item) && !open.empty()) open.pop_back();
			} else if(begin == stop || !dynamic_cast<el_text*>(el->src_el().get()))
			{
				pieces.push_back({item.get(), "", item->width(), begin == stop ? -1 : levels[begin], 0, open});
			} else
			{
				for(size_t from = begin; from < stop;)
				{
					size_t to = from;
					while(to < stop && levels[to] == levels[from]) to++;
					piece p{item.get(), text.substr(from, to - from), item->width(), levels[from], 0, open};
					if(to - from < stop - begin)
					{
						p.width = container->text_width(p.text.c_str(), el->src_el()->css().get_font());
					}
					pieces.push_back(p);
					from = to;
				}
			}
			begin = stop;
		}
		begin++; // the space or line feed between lines
		open.clear();
		set_marker_levels(pieces);

		const auto order = visual_order(pieces);
		pixel_t x = line->items().front()->left();
		for(size_t i : order)
		{
			pieces[i].x = x;
			x += pieces[i].width;
		}

		for(size_t i = 0; i < pieces.size();)
		{
			line_box_item* item = pieces[i].item;
			size_t next = i;
			pixel_t left = pieces[i].x;
			for(; next < pieces.size() && pieces[next].item == item; next++) left = std::min(left, pieces[next].x);
			item->pos().x += left - item->left();
			if(!pieces[i].text.empty())
			{
				std::vector<el_text::visual_run> runs;
				bool as_is = next - i == 1;
				for(size_t k = i; k < next; k++)
				{
					string shown = pieces[k].level % 2 ? container->bidi_display(pieces[k].text) : pieces[k].text;
					as_is = as_is && shown == pieces[k].text;
					runs.push_back({shown, pieces[k].x - left, pieces[k].width});
				}
				if(!as_is) static_cast<el_text*>(item->get_el()->src_el().get())->set_visual_runs(std::move(runs));
			}
			i = next;
		}

		// Backgrounds and links: one box for each group of neighbours.
		for(render_item* el : on_line)
		{
			boxes& b = inlines[el];
			if(b.line >= b.old.size()) continue;
			position box = b.old[b.line++];
			bool in_box = false;
			for(size_t i : order)
			{
				const piece& p = pieces[i];
				if(std::find(p.inside.begin(), p.inside.end(), el) == p.inside.end())
				{
					if(in_box) b.now.push_back(box);
					in_box = false;
				} else if(in_box)
				{
					box.width = p.x + p.width - box.x;
				} else
				{
					box.x = p.x;
					box.width = p.width;
					in_box = true;
				}
			}
			if(in_box) b.now.push_back(box);
		}
	}

	for(auto& i : inlines) i.first->set_inline_boxes(i.second.now);
}
