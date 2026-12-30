# CHANGELOG

## [Unreleased]

### Added

- `mx.markdown`: right-to-left text, such as Arabic and Hebrew. With `@direction auto` (default) each block follows its first letter; `ltr` and `rtl` set the whole page. Lists, quotes and tables are mirrored. Code and the source editor stay left to right. Each word is drawn on its own, because Max drops a letter when it draws a whole right-to-left phrase. Tested on macOS only.

## [0.3.0] - 2026-12-30

### Added

- `mx.markdown`: `@autoclose` also handles `*`, `_`, `~` and the backtick in the themed editor, outside code blocks. Each encloses a selection. Without one, the closing marker appears with the first letter of the word, not with the marker, because until then a `*` may be a list item or a product. A single `~` does not pair, because it is common in paths. An adapter can add such pairs with `Language::type_pair`.

### Changed

- The inspector groups the attributes of every editor and REPL under Appearance, Behavior, Color and File, with readable labels. An adapter can name its colors with `Spec::color_labels`. The reference pages of `mx.code` and `mx.markdown` list the attributes by category and say what each one does, and which ones have no effect; the inspector hides those.

### Fixed

- The Max package includes the licenses of the libraries built into the externals, in `licenses`.

- Dead keys work in every editor and REPL on macOS: `~` then `n` types an n with a tilde, and a backtick or `~` can be typed on a French keyboard. Max calls the `key` method only for the second key, with its plain character, so the accent was lost. A passive key monitor now records the dead key.

## [0.2.0] - 2026-12-29

### Added

- `mx.markdown`: `@fitimages 1` scales an image wider than the page down to its width. The default, 0, cuts it off.

- `@theme nocolor`: grey, with no syntax colors, in every editor and REPL. Errors and warnings keep their colors.

- `mx.markdown`: syntax highlighting in the themed editor (`@view split` and `@editlocked 1`). It is a line scanner over a tree-sitter grammar, because Markdown needs two grammars and `TsSyntax` runs one. Emphasis that spans lines, underlined headings and indented code are not colored. `patchers/tests/test_markdown_syntax.maxpat` shows each case.

### Changed

- `mx.markdown`: by default the page can be edited only in an unlocked patcher, like `comment`. `@editlocked 1` restores the double-click that opens the themed editor in a locked patcher. The editor in `@view split` still works in a locked patcher. An empty box shows its hint only where a double-click edits.

## [0.1.0] - 2026-12-27

### Added

- `mxcode`: a code editor library for Max. A language adapter supplies the syntax and the messages; the library supplies undo, wrapping, completion, snippets, themes, `@file` and the Max box. The text core has no Max dependency, so it is tested without Max.

- `TsSyntax`: a tree-sitter base for an adapter's highlighting, indentation, bracket matching and evaluation blocks.

- `mxcode_repl`: a REPL box, with a transcript above an input, history and completion.

- `mxcode_add_external`: a CMake helper that builds an adapter, its grammar and its tests. It also works when mx-code is a subdirectory of another project.

- `mx.code`: a plain text editor, the reference adapter. The language editors are in [mx-code-adapters](https://github.com/shakfu/mx-code-adapters).

- `mx.markdown` (prototype): a comment that holds GitHub Markdown and shows it as a page. It has a split view, clickable links, and in-place editing in locked and unlocked patchers.

- `@file` is found in Max's search path as well as by absolute path. A file that is found replaces the text saved in the patcher.

- `@border` for the editor, the REPL box (default 1) and `mx.markdown` (default 0, like `comment`).

- Optional title bar buttons, which an adapter defines with `actions`.

- `scripts/update_hosts.py`: moves the projects that use mx-code to `origin/main`. With `--commit` it asks before each commit and each push.

- Builds and tests on macOS and Windows in CI, which also assembles a Max package.

- Reference pages for `mx.code` and `mx.markdown`, in `docs/refpages`. The CI package includes them.

