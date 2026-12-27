# TODO

## Critical

## High

- [ ] `mx.markdown`: table text ignores `@fontsize`. Fixed on `rtl-markdown`: `font-size:1em` in the `table` rule of `markdown.cpp`, with a test.

- [ ] Merge `rtl-markdown` (right-to-left text, `@direction`). Works on macOS.
  - [ ] First, test in Max on Windows with `patchers/test_markdown_rtl.maxpat`: do Arabic letters join? CI cannot check this.

## Medium

- [ ] Update the projects that use mx-code: `scripts/update_hosts.py update --test --commit`, after pushing `main`.

- [ ] Add a `package-info.json`, so that Max shows the package's name and version. Take the version from `CMakeLists.txt`.

- [ ] Write the version into the Windows externals. Only the macOS bundles have it.

## Low

- [ ] `rtl-markdown`: in a right-to-left list, an English task has its checkbox on the left and a Hebrew task on the right. Alternative: all on the right, as bullets are.

- [ ] Say "REPL" in place of "console" in the source comments, as the README does.

- [ ] Retake `media/sapf_code.png`: the editor covers the `stop` message. The help patch in sapf-max is fixed.
