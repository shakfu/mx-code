/**
 * External scanner for Joy language
 * Handles:
 * - Block comments (* ... *), not nested
 * - String interpolation $"...${...}..."
 * - Shell escapes: $ at column 0 (scan.c), to the end of the line
 * - A zero-width definition end before a library keyword (readterm)
 */

#include "tree_sitter/parser.h"
#include <string.h>
#include <wctype.h>

enum TokenType {
  BLOCK_COMMENT,
  INTERPOLATED_STRING,
  SHELL_ESCAPE,
  IMPLICIT_END,
  ERROR_SENTINEL,
};

// The keywords in scan.c that end a term; END is a terminator token itself.
static const char *const end_keywords[] = {
  "LIBRA", "DEFINE", "HIDE", "IN", "MODULE", "PRIVATE", "PUBLIC", "CONST",
  "INLINE",
};

// Peeks at the next word without consuming it.
static bool next_is_end_keyword(TSLexer *lexer) {
  char word[8];
  unsigned len = 0;

  lexer->mark_end(lexer);
  while (lexer->lookahead >= 'A' && lexer->lookahead <= 'Z') {
    if (len == sizeof word - 1) {
      return false;
    }
    word[len++] = (char)lexer->lookahead;
    lexer->advance(lexer, false);
  }
  word[len] = 0;
  if (!lexer->eof(lexer) && !iswspace(lexer->lookahead) &&
      !strchr("\"#'().;[]{}", (int)lexer->lookahead)) {
    return false;
  }
  for (unsigned i = 0; i < sizeof end_keywords / sizeof *end_keywords; i++) {
    if (strcmp(word, end_keywords[i]) == 0) {
      return true;
    }
  }
  return false;
}

void *tree_sitter_joy_external_scanner_create(void) {
  return NULL;
}

void tree_sitter_joy_external_scanner_destroy(void *payload) {
}

unsigned tree_sitter_joy_external_scanner_serialize(void *payload, char *buffer) {
  return 0;
}

void tree_sitter_joy_external_scanner_deserialize(void *payload, const char *buffer, unsigned length) {
}

static void advance(TSLexer *lexer) {
  lexer->advance(lexer, false);
}

static void skip(TSLexer *lexer) {
  lexer->advance(lexer, true);
}

static bool scan_block_comment(TSLexer *lexer) {
  // We've already seen '(' - check for '*'
  if (lexer->lookahead != '(') {
    return false;
  }
  advance(lexer);

  if (lexer->lookahead != '*') {
    return false;
  }
  advance(lexer);

  // No nesting: scan.c ends the comment at the first "*)".
  while (!lexer->eof(lexer)) {
    if (lexer->lookahead == '*') {
      advance(lexer);
      if (lexer->lookahead == ')') {
        advance(lexer);
        return true;
      }
    } else {
      advance(lexer);
    }
  }

  return false;
}

// Called after '$"' has been consumed.
static bool scan_interpolated_string(TSLexer *lexer) {
  while (!lexer->eof(lexer)) {
    if (lexer->lookahead == '"') {
      advance(lexer);
      return true;
    } else if (lexer->lookahead == '\\') {
      // Escape sequence
      advance(lexer);
      if (!lexer->eof(lexer)) {
        advance(lexer);
      }
    } else if (lexer->lookahead == '$') {
      advance(lexer);
      if (lexer->lookahead == '{') {
        advance(lexer);
        // Scan until matching '}'
        int brace_depth = 1;
        int bracket_depth = 0;
        while (brace_depth > 0 && !lexer->eof(lexer)) {
          if (lexer->lookahead == '{') {
            brace_depth++;
            advance(lexer);
          } else if (lexer->lookahead == '}') {
            brace_depth--;
            if (brace_depth > 0) {
              advance(lexer);
            } else {
              advance(lexer);  // consume closing }
            }
          } else if (lexer->lookahead == '[') {
            bracket_depth++;
            advance(lexer);
          } else if (lexer->lookahead == ']') {
            bracket_depth--;
            advance(lexer);
          } else if (lexer->lookahead == '"') {
            // Nested string in interpolation
            advance(lexer);
            while (!lexer->eof(lexer) && lexer->lookahead != '"') {
              if (lexer->lookahead == '\\') {
                advance(lexer);
                if (!lexer->eof(lexer)) advance(lexer);
              } else {
                advance(lexer);
              }
            }
            if (lexer->lookahead == '"') advance(lexer);
          } else {
            advance(lexer);
          }
        }
      }
      // else: literal $ not followed by {, continue
    } else {
      advance(lexer);
    }
  }

  return false;  // Unterminated string
}

bool tree_sitter_joy_external_scanner_scan(
  void *payload,
  TSLexer *lexer,
  const bool *valid_symbols
) {
  // Skip whitespace
  while (iswspace(lexer->lookahead)) {
    skip(lexer);
  }

  if (valid_symbols[IMPLICIT_END] && !valid_symbols[ERROR_SENTINEL] &&
      lexer->lookahead >= 'A' && lexer->lookahead <= 'Z') {
    lexer->result_symbol = IMPLICIT_END;
    return next_is_end_keyword(lexer);
  }

  if (valid_symbols[BLOCK_COMMENT] && lexer->lookahead == '(') {
    lexer->result_symbol = BLOCK_COMMENT;
    return scan_block_comment(lexer);
  }

  if (lexer->lookahead == '$' &&
      (valid_symbols[INTERPOLATED_STRING] || valid_symbols[SHELL_ESCAPE])) {
    bool line_start = lexer->get_column(lexer) == 0;
    advance(lexer);
    if (lexer->lookahead == '"') {
      if (!valid_symbols[INTERPOLATED_STRING]) {
        return false;
      }
      advance(lexer);
      lexer->result_symbol = INTERPOLATED_STRING;
      return scan_interpolated_string(lexer);
    }
    // Elsewhere, $ is an ordinary symbol.
    if (!line_start || !valid_symbols[SHELL_ESCAPE]) {
      return false;
    }
    while (!lexer->eof(lexer) && lexer->lookahead != '\n') {
      advance(lexer);
    }
    lexer->result_symbol = SHELL_ESCAPE;
    return true;
  }

  return false;
}
