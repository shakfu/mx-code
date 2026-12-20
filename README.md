# mx-code

Code editor UI objects for Max/MSP: one editor, specialised per language by an adapter.

## Layout

| Path | What |
|-|-|
| `source/projects/mxcode/core/` | headless editor: text, undo, wrap, scroll, completion, palette, snippets |
| `source/projects/mxcode/syntax/` | `Syntax` interface; `TsSyntax`, its tree-sitter base |
| `source/projects/mxcode/max/` | jbox glue (`mxcode_max`): paint, input, attributes, files |
| `source/projects/mx.code/` | plain text editor, the reference adapter |
| `source/projects/py_code/` | Python editor for [py]: tree-sitter-python, LSP client |
| `source/projects/joy_code/` | Joy and DSP editor for [joy], [joy~], [dsp_graph~] |
| `source/projects/csnd_code/` | Csound editor for [csound~]: sends orc, score or csd |
| `source/projects/ck_code/` | ChucK editor for [chuck~]: adds, replaces and removes its shreds |
| `source/thirdparty/tree-sitter/` | tree-sitter runtime |
| `source/max-sdk-base/` | Max SDK |

## Build

```sh
make        # libraries, tests, externals/mx.code.mxo
make test   # unit tests of mxcode and each adapter
```

Targets macOS and Windows. The Windows build is cross-compile-checked only.
`py_code` starts its language server with `lsp/process_posix.cpp` or
`lsp/process_win.cpp`; `-DPYC_LSP=OFF` builds it without one.

## Writing an adapter

See `source/projects/mxcode/max/mxcode.h` and `source/projects/mx.code/`. An external:

1. subclasses `mxc::Language`: its `Syntax` (usually a `TsSyntax` with the grammar and highlight query), and overrides for keys, emitted messages, title, status bar and diagnostics as needed;
2. optionally extends `t_mxcode`, as its first member, for its own attributes, registered in `Spec::init`;
3. fills an `mxc::Spec` and calls `mxc::register_class` from `ext_main`, linking `mxcode_max`.
