/**
 * @file Tree-sitter grammar for the libdsp RPN dialect (dsp_graph~, joy~ dsp, .dsp files)
 * @license MIT
 *
 * Line-oriented: a newline ends a definition, as in dsp_func_load_text.
 * Lexing follows libdsp's tok_next: numbers as strtod reads them (a leading
 * '-' joins the number), names [A-Za-z_][A-Za-z0-9_]*, any other character
 * is a one-character symbol.
 */

/// <reference types="tree-sitter-cli/dsl" />
// @ts-check

module.exports = grammar({
  name: 'joydsp',

  extras: $ => [/[ \t\r\f\v]/, $.comment],

  word: $ => $.identifier,

  rules: {
    source_file: $ => seq(
      repeat(seq(optional($._line), $._newline)),
      optional($._line),
    ),

    _line: $ => choice($.definition, $.param_definition, $.expression),

    _newline: _ => /\n/,

    // def <name> <body...>
    definition: $ => seq(
      'def',
      field('name', $.identifier),
      field('body', $.body),
    ),

    // def param <name> <default>
    param_definition: $ => seq(
      'def',
      'param',
      field('name', $.identifier),
      field('default', $.number),
    ),

    body: $ => repeat1($._term),

    expression: $ => repeat1($._term),

    _term: $ => choice(
      $.number,
      $.identifier,
      $.operator,
      $.binding,
      $.param,
    ),

    // let <name>   |   let | n1 n2 ... |
    binding: $ => seq(
      'let',
      choice(field('name', $.identifier), $.binding_list),
    ),

    binding_list: $ => seq('|', repeat(field('name', $.identifier)), '|'),

    // <default> param <name>
    param: $ => seq('param', field('name', $.identifier)),

    number: _ => /-?(\d+\.?\d*|\.\d+)([eE][+-]?\d+)?/,

    identifier: _ => /[A-Za-z_][A-Za-z0-9_]*/,

    operator: _ => /[+\-*\/%]/,

    comment: _ => token(seq('#', /[^\n]*/)),
  },
});
