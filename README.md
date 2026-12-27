# mx-code

Code editor UI objects for Max/MSP: one editor, specialised per language by an adapter.

## Layout

| Path | What |
|-|-|
| `source/projects/mxcode/core/` | headless editor: text, undo, wrap, scroll, completion, palette, snippets |
| `source/projects/mxcode/syntax/` | `Syntax` interface; `TsSyntax`, its tree-sitter base |
| `source/projects/mxcode/max/` | jbox glue (`mxcode_max`): paint, input, attributes, files |
| `source/projects/mxcode/repl/` | headless console core: transcript, history, stack, Return rule |
| `source/projects/mxcode/max/repl/` | console box (`mxcode_repl`): a transcript above an input, run by a language adapter |
| `source/projects/mx.code/` | plain text editor, the reference adapter |
| `source/projects/mx.markdown/` | Markdown comment, rendered as HTML (prototype) |
| `cmake/mxcode.cmake` | `mxcode_add_external`, the CMake helper for an adapter |
| `source/thirdparty/tree-sitter/` | tree-sitter runtime |
| `source/thirdparty/md4c/` | Markdown to HTML (v0.6.0), for `mx.markdown` |
| `source/thirdparty/litehtml/` | HTML and CSS layout, for `mx.markdown` |
| `source/thirdparty/sheenbidi/` | order of right-to-left text (v3.1.0), for `mx.markdown` |
| `source/max-sdk-base/` | Max SDK |

## Build

```sh
make        # libraries, tests, externals/mx.code.mxo, externals/mx.markdown.mxo
make test   # unit tests of mxcode
```

Targets macOS and Windows.

The language adapters (`py_code`, `joy_code`, `csnd_code`, `ck_code`) live in
[mx-code-adapters](https://github.com/shakfu/mx-code-adapters).

## mx.markdown

A comment that holds GitHub Markdown. Double-click to edit the source; Esc or a click elsewhere shows the page. In an unlocked patcher the source opens in Max's own text field, like `comment`: plain text, no theme, and the box returns to its size afterwards. `@view rendered` and `@readonly 1` turn editing off.

| | |
|-|-|
| `@view` | `auto`: page, or source while editing. `split`: source left, live page right. `rendered`: page only |
| `@direction` | `auto` (default): each block follows its first letter. `ltr`, `rtl`: the whole page; code always runs left to right. Bullets and table columns still run left to right, and so does the source editor |
| `@bgfill` | 1: theme background. 0 (default): transparent, text colored to suit the patcher background |
| `@border` | 1: always draw the border. 0 (default): only while editing in place |
| `@fontname`, `@fontsize`, `@theme`, `@file` | page font, size, colors, source file |
| `set <markdown>`, `code <markdown>` | replace the source; `code` accepts the output of `mx.code` |
| `html` (or Cmd-Return in the source) | send `html <page>`, a complete HTML page |
| `fit` | make the box as tall as the page |

A click on a link sends `link <url>`, and opens `http`, `https` and `mailto` links in the browser. Images load from disk only, relative to `@file` or in Max's search path. Raw HTML is shown as text.

## Using mx-code from another project

Add it as a submodule and as a CMake subdirectory. As a subproject it builds only `mxcode_core`, `mxcode_max` and the tree-sitter runtime, and defines `mxcode_add_external`. It does not build `mx.code`, `mx.markdown` or their tests, and it leaves the parent's cache alone. Set `MAX_SDK_BASE` first to use the parent's Max SDK:

```cmake
set(MAX_SDK_BASE ${CMAKE_CURRENT_SOURCE_DIR}/source/max-sdk-base)
add_subdirectory(source/thirdparty/mx-code)
```

## Updating the projects that use mx-code

After pushing a change here, `scripts/update_hosts.py` moves every repository beside this one that has `source/thirdparty/mx-code`, as a submodule or as copied files, to `origin/main`:

```sh
scripts/update_hosts.py check                  # where each one is; changes nothing
scripts/update_hosts.py update                 # move them; --test also runs `make test` in each
scripts/update_hosts.py update py ../joy-max   # only these
scripts/update_hosts.py update --test --commit # then ask, in each, whether to commit and to push
```

Without `--commit` it never stages, commits or pushes. With it, each host gets two questions, commit and push; the commit holds only `source/thirdparty/mx-code`, and a host whose tests fail is not offered. It skips a repository whose copy of mx-code has local changes.

## Writing an adapter

See `source/projects/mxcode/max/mxcode.h` and `source/projects/mx.code/`. An external:

1. subclasses `mxc::Language`: its `Syntax` (usually a `TsSyntax` with the grammar and highlight query), and overrides for keys, emitted messages, title, title bar buttons (`actions`), status bar and diagnostics as needed;

2. optionally extends `t_mxcode`, as its first member, for its own attributes, registered in `Spec::init`;

3. fills an `mxc::Spec` and calls `mxc::register_class` from `ext_main`, linking `mxcode_max`.

Its `CMakeLists.txt` calls `mxcode_add_external` (`cmake/mxcode.cmake`):

```cmake
file(GLOB TESTS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tests/*_test.cpp)
mxcode_add_external(
    SOURCES ck_code.cpp                        # the external
    CORE_SOURCES ck_syntax.cpp shreds.cpp      # ck_code_core: headless, tested
    GRAMMARS ${CMAKE_CURRENT_SOURCE_DIR}/../../thirdparty/tree-sitter-chuck/src
    TESTS ${TESTS})                            # ck_code_tests on mxcode's harness
```

The targets are named after the folder; add includes or definitions to them after the call.

## Writing a console adapter

See `source/projects/mxcode/max/repl/mxrepl.h`; `py_repl` in [py](https://github.com/shakfu/py) is the reference. An external subclasses `mxc::repl::Language` (input grammar, link to its engine object, runs, completeness, completion, interrupt), fills a `mxc::repl::Spec` and calls `mxc::repl::register_class`. Its `CMakeLists.txt` passes `REPL` to `mxcode_add_external`, which links `mxcode_repl` in place of `mxcode_max`.
