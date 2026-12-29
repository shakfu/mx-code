# mx-code

Code editor UI objects for Max/MSP: one editor, specialised per language by an adapter.

<img src="media/mx-code.png" width="800" alt="The mx.code editor in its help patcher, with line numbers and the onedark theme">

## Layout

| Path | What |
|-|-|
| `source/projects/mxcode/core/` | headless editor: text, undo, wrap, scroll, completion, palette, snippets |
| `source/projects/mxcode/syntax/` | `Syntax` interface; `TsSyntax`, its tree-sitter base |
| `source/projects/mxcode/max/` | jbox glue (`mxcode_max`): paint, input, attributes, files |
| `source/projects/mxcode/repl/` | headless REPL core: transcript, history, stack, Return rule |
| `source/projects/mxcode/max/repl/` | REPL box (`mxcode_repl`): a transcript above an input, run by a language adapter |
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

## Language-specific editors

An adapter gives the editor one language: its highlighting, completion and the messages it sends. Some languages also have a REPL, which runs each input and shows the result. This repository builds none of them; each ships with the project that runs its code.

| Language | Editor | REPL | Project |
|-|-|-|-|
| Python | `py_code` | `py_repl` | [py](https://github.com/shakfu/py) |
| Python (pocketpy) | `pktpy_code` | `pktpy_repl` | [pktpy](https://github.com/shakfu/pktpy) |
| ChucK | `ck_code` | | [chuck-max](https://github.com/shakfu/chuck-max) |
| Csound | `csnd_code` | | [csound_tilde](https://github.com/shakfu/csound_tilde) |
| Joy | `joy_code` | | [joy-max](https://github.com/shakfu/joy-max) |
| SAPF | `sapf_code` | `sapf_repl` | [sapf-max](https://github.com/shakfu/sapf-max) |
| Max messages | `max_code` | `max_repl` | [max-scripting](https://github.com/shakfu/max-scripting) |

`pktpy_code`, connected to the `pktpy` object that runs its code:

<img src="media/pktpy_code.png" width="700" alt="The pktpy_code help patcher: a Python class with syntax highlighting, connected to a pktpy object">

`pktpy_repl`, linked to a `pktpy` object by name:

<img src="media/pktpy_repl.png" width="800" alt="The pktpy_repl help patcher: a Python REPL with highlighted input, and a list of its keys">

`ck_code`, which adds, replaces and removes shreds in `chuck~`:

<img src="media/ck_code.png" width="800" alt="The ck_code help patcher: a ChucK program with syntax highlighting, connected to a chuck~ object, and a list of its keys">

`csnd_code`, which sends an instrument, a score line or a whole document to `csound~`:

<img src="media/csnd_code.png" width="800" alt="The csnd_code help patcher: a Csound document with syntax highlighting, connected to a csound~ object, and a list of its keys">

`sapf_code`, whose status bar shows the help of the word under the caret:

<img src="media/sapf_code.png" width="800" alt="The sapf_code help patcher: SAPF code with syntax highlighting, connected to a sapf~ object, and a list of its keys">

Most adapters are developed in [mx-code-adapters](https://github.com/shakfu/mx-code-adapters). To write one, see [Writing an adapter](#writing-an-adapter) and [Writing a REPL adapter](#writing-a-repl-adapter).

## mx.markdown

A comment that holds GitHub Markdown. Like `comment`, it is by default edited only in an unlocked patcher, in patching or presentation mode. Double-click to edit the source; Esc or a click elsewhere shows the page. The source opens in Max's own text field: plain text, no theme, and the box returns to its size afterwards. `@view rendered` and `@readonly 1` turn editing off.

<img src="media/mx-markdown.png" width="800" alt="Two Markdown comments in a patcher: headings and text with a border, and quotes in American Typewriter">

`@view split` shows the source beside the live page. This source is a themed editor, and it can be edited in a locked patcher. The themed editor colors headings, emphasis, code, links, lists, quotes and tables:

<img src="media/mx-markdown-split.png" width="800" alt="Split view: Markdown source on the left, the rendered page on the right">

`help/mx.markdown.maxhelp` shows lists, tasks, tables, admonitions and messages:

<img src="media/mx-markdown-help.png" width="800" alt="The mx.markdown help patcher, with a numbered list, a table, a tip and a split view">

| | |
|-|-|
| `@view` | `auto`: page, or source while editing. `split`: source left, live page right. `rendered`: page only |
| `@direction` | `auto` (default): each block follows its first letter. `ltr`, `rtl`: the whole page; code always runs left to right. The source editor always does |
| `@bgfill` | 1: theme background, hides patch cords behind the box. 0 (default): transparent, text colored to suit the patcher background |
| `@fitimages` | 1: scale an image wider than the page down to its width. 0 (default): cut it off |
| `@editlocked` | 1: in a locked patcher, double-click edits the source in the themed editor. 0 (default): no editing there |
| `@border` | 1: always draw the border. 0 (default): only while editing in place |
| `@fontname`, `@fontsize`, `@theme`, `@file` | page font, size, colors, source file |
| `set <markdown>`, `code <markdown>` | replace the source; `code` accepts the output of `mx.code` |
| `html` (or Cmd-Return in the themed editor) | send `html <page>`, a complete HTML page |
| `fit` | make the box as tall as the page |

A click on a link sends `link <url>`, and opens `http`, `https` and `mailto` links in the browser. Images load from disk only, relative to `@file` or in Max's search path. Raw HTML is shown as text.

`patchers/tests/test_markdown_images.maxpat` shows images from both places, and `@fitimages`:

<img src="media/mx-markdown-images.png" width="800" alt="Images in Markdown comments: from Max's search path, relative to @file, in a table and in a link; below, a wide image cut off with @fitimages 0 and scaled to fit with @fitimages 1">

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

## Writing a REPL adapter

See `source/projects/mxcode/max/repl/mxrepl.h`; `py_repl` in [py](https://github.com/shakfu/py) is the reference. An external subclasses `mxc::repl::Language` (input grammar, link to its engine object, runs, completeness, completion, interrupt), fills a `mxc::repl::Spec` and calls `mxc::repl::register_class`. Its `CMakeLists.txt` passes `REPL` to `mxcode_add_external`, which links `mxcode_repl` in place of `mxcode_max`.
