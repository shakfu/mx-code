# Vendored litehtml

`include/` and `src/` of [litehtml](https://github.com/litehtml/litehtml) at `8836bc1bc35ca0cfd71dc0386ef841d5cbc3bd5e` (2026-01-10), without its CMake files. Later commits triple the size of the sources; the v0.9 release lays text out in whole pixels.

Local changes:

- `include/litehtml/os_types.h`: the argument order of `_snprintf_s` (upstream `d4cbcba7`).
- `src/render_inline_bidi.cpp` (new): right-to-left text. Called from `render_inline_context`; uses `document_container::bidi_levels` and `bidi_display`, `el_text::visual_run`, `line_box::ends_with_break`, `element::is_rtl`. List markers (`html_tag.cpp`) and table columns (`render_table.cpp`) are mirrored.
- `src/style.cpp`: `text-decoration: none` shifted by -1.

Known upstream crashes at this commit need `colspan`/`rowspan` attributes or CSS gradients (fixed in `70dac22f`, `ead904b7`). `mx.markdown` escapes raw HTML, so its pages contain neither. Take those fixes before allowing raw HTML.
