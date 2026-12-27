# CHANGELOG

## [Unreleased]

### Added

- `mx.markdown`: `@fitimages 1` scales an image wider than the page down to its width. The default, 0, cuts it off.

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

