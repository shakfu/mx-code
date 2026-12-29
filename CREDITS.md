# Credits

## sc_code, by @gus74vv

[@gus74vv](https://github.com/gus74vv) wrote `sc_code`, the in-patch SuperCollider editor of [sc3-tilde](https://github.com/gus74vv/sc3-tilde) (GPL-3.0). I was so impressed with his editor that the first version of `py_code`, the Python editor in [py](https://github.com/shakfu/py), was derived from `sc_code`.

I saw a strong need for a general editor library for language implementations in Max: one that used tree-sitter for parsing and syntax highlighting, and didn't re-invent the wheel for each language. This led to `mx-code`, a complete rewrite under the MIT license. It emerged as a generalization of a second `py_code` implementation, written from this [behavioural spec](https://github.com/shakfu/py/blob/main/docs/dev/py_code-spec.md). mx-code still follows much of `sc_code`'s design:

- a code editor drawn in a Max box, whose outlet sends the evaluated code to a language object

- Shift-Return, Cmd-Return and Cmd-Shift-Return to evaluate, as in the SuperCollider IDE, with a flash of what was sent

- a text core without Max, tested on its own

- the set of named themes, with One Dark as the default, and a color attribute per role

- snippet files (`### key`, used as `snip.key`)

- the handling of files dropped from the Finder

Thanks to @gus74vv for `sc_code` and for the inspiration!

## SheenBidi

`mx.markdown` uses [SheenBidi](https://github.com/Tehreer/SheenBidi) to order right-to-left text, under the [Apache License 2.0](https://www.apache.org/licenses/LICENSE-2.0). Its notice:

> SheenBidi
> Copyright (C) 2014-2026 Muhammad Tayyab Akram
>
> This product includes software developed by Muhammad Tayyab Akram.
