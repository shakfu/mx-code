/**
 * @file Joy language grammar for tree-sitter
 * @author Joy Language Authors
 * @license MIT
 */

/// <reference types="tree-sitter-cli/dsl" />
// @ts-check

module.exports = grammar({
  name: 'joy',

  externals: $ => [
    $.block_comment,
    $.interpolated_string,
    $.shell_escape,
    $._implicit_end,
    $._error_sentinel,
  ],

  extras: $ => [
    /\s/,
    $.line_comment,
    $.block_comment,
  ],

  word: $ => $.symbol,

  rules: {
    source_file: $ => repeat($._item),

    _item: $ => choice(
      $.definition,
      $.statement,
      $.module_declaration,
      $.library_keyword,
      $.shell_escape,
      $.semicolon,
      // Standalone period (end of program)
      '.',
    ),

    // Library/Module keywords (LIBRA, DEFINE, HIDE, IN, END, MODULE, etc.)
    library_keyword: $ => choice(
      'LIBRA',
      'DEFINE',
      'HIDE',
      'IN',
      'END',
      'PRIVATE',
      'PUBLIC',
      'CONST',
      'INLINE',
    ),

    module_declaration: $ => seq('MODULE', field('name', $.symbol)),

    // Definitions: name == body, ended by . ; END or a library keyword
    definition: $ => seq(
      field('name', $.symbol),
      '==',
      optional(field('body', $._body)),
      choice('.', ';', 'END', $._implicit_end),
    ),

    _body: $ => repeat1($._expression),

    // A statement is one or more expressions followed by a period
    statement: $ => seq(
      repeat1($._expression),
      choice('.', 'END'),
    ),

    // Expressions
    _expression: $ => choice(
      $._literal,
      $.quotation,
      $.set_literal,
      $.dict_literal,
      $.native_vector,
      $.native_matrix,
      $.symbol,
      $.operator,
    ),

    // Literals
    _literal: $ => choice(
      $.integer,
      $.float,
      $.character,
      $.string,
      $.interpolated_string,
      $.boolean,
      $.null,
    ),

    integer: $ => token(prec(1, seq(
      optional('-'),
      choice(/0[xX][0-9a-fA-F]+/, /[0-9]+/),
    ))),

    float: $ => token(prec(1, seq(
      optional('-'),
      /[0-9]+/,
      choice(
        seq('.', /[0-9]+/, optional(/[eE][+-]?[0-9]+/)),
        /[eE][+-]?[0-9]+/,
      ),
    ))),

    character: $ => token(seq(
      "'",
      choice(
        /[^\\]/,
        /\\[0-9]{1,3}/,
        /\\(.|\n)/,
      ),
    )),

    string: $ => token(seq(
      '"',
      repeat(choice(
        /[^"\\]/,
        /\\[0-9]{1,3}/,
        /\\(.|\n)/,
      )),
      '"',
    )),

    boolean: $ => choice('true', 'false'),

    null: $ => 'null',

    // Quotations/lists: [...]
    quotation: $ => seq(
      '[',
      repeat($._quotation_item),
      ']',
    ),

    _quotation_item: $ => choice(
      $._expression,
      $.cons_operator,
    ),

    cons_operator: $ => ':',

    // Set literal: {...}
    set_literal: $ => seq(
      '{',
      repeat($._expression),
      '}',
    ),

    // Dictionary literal: {"k": v ...} or the empty {:}
    dict_literal: $ => seq(
      '{',
      choice(':', repeat1($.dict_entry)),
      '}',
    ),

    dict_entry: $ => seq(
      field('key', $.string),
      ':',
      field('value', $._expression),
    ),

    // Native vector: v[1 2 3]
    native_vector: $ => seq(
      'v[',
      repeat($._number),
      ']',
    ),

    // Native matrix: m[[1 2] [3 4]]
    native_matrix: $ => seq(
      'm[',
      repeat($.matrix_row),
      ']',
    ),

    matrix_row: $ => seq(
      '[',
      repeat($._number),
      ']',
    ),

    _number: $ => choice($.integer, $.float),

    // Symbols: scan.c reads any run outside "#'().;[]{}, plus one .member
    symbol: $ => /[^\s"#'().;\[\]{}0-9][^\s"#'().;\[\]{}]*(\.[A-Za-z0-9=_\-][^\s"#'().;\[\]{}]*)?/,

    // Symbolic operators (non-alphabetic)
    operator: $ => choice(
      // Arithmetic
      '+', '-', '*', '/',
      // Comparison
      '=', '<', '>', '<=', '>=', '!=',
      // Conversion operators starting with > or ending with >
      '>set', '>dict', '>vec', '>mat', '>list', '>json', 'json>',
      // Vector operators
      'v+', 'v-', 'v*', 'v/',
      // Matrix operators
      'm+', 'm-', 'm*', 'm/',
    ),

    // Semicolon separator
    semicolon: $ => ';',

    // Line comment: # ...
    line_comment: $ => token(seq('#', /.*/)),
  },
});
