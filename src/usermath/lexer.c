#include "expr.h"
#include "expr_internal.h"
#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static void emit(Token *tok, int *n, TokenType type, int pos, float value) {

  tok[*n] = (Token){0};
  tok[*n].type = type;
  tok[*n].pos = pos;
  tok[*n].value = value;

  (*n)++;
}

static bool single_char_token(char c, TokenType *out) {

  switch (c) {
  case '+':
    *out = TOK_PLUS;
    return true;
  case '-':
    *out = TOK_MINUS;
    return true;
  case '*':
    *out = TOK_STAR;
    return true;
  case '/':
    *out = TOK_SLASH;
    return true;
  case '^':
    *out = TOK_CARET;
    return true;
  case '(':
    *out = TOK_LPAREN;
    return true;
  case ')':
    *out = TOK_RPAREN;
    return true;
  case ',':
    *out = TOK_COMMA;
    return true;
  case '=':
    *out = TOK_EQUAL;
    return true;
  case ';':
    *out = TOK_SEMICOL;
    return true;
  default:
    return false;
  }
}

Token *lex(const char *text, int *count, ExprError *err) {

  size_t cap = strlen(text) + 1;

  Token *tok = malloc(cap * sizeof(Token));


  if (!tok) {
    expr_set_error(err, 0, "out of memory");
    return NULL;
  }

  int n = 0;
  int i = 0;

  while (text[i] != '\0') {

    char c = text[i];

    // whitespace
    if (c == ' ' || c == '\t') {
      i++;
      continue;
    }

    // number
    if (isdigit((unsigned char)c) || c == '.') {
      char *end;
      float v = strtof(text + i, &end);
      if (end == text + i) {
        expr_set_error(err, i, "invalid number");
        free(tok);
        return NULL;
      }

      emit(tok, &n, TOK_NUM, i, v);
      i = (int)(end - text);
      continue;
    }

    /* name: starts with a letter, then letters, digits, '_' */
    if (isalpha((unsigned char)c)) {
      int start = i;
      while (isalnum((unsigned char)text[i]) || text[i] == '_')
        i++;
      int len = i - start;
      if (len >= EXPR_NAME_MAX) {
        expr_set_error(err, start, "name too long");
        free(tok);
        return NULL;
      }
      emit(tok, &n, TOK_NAME, start, 0.0f);
      memcpy(tok[n - 1].name, text + start, (size_t)len);
      tok[n - 1].name[len] = '\0';
      continue;
    }

    /* operators and brackets */
    TokenType t;
    if (single_char_token(c, &t)) {
      emit(tok, &n, t, i, 0.0f);
      i++;
      continue;
    }

    /* anything else */
    char msg[64];
    snprintf(msg, sizeof msg, "unexpected character '%c'", c);
    expr_set_error(err, i, msg);
    free(tok);
    return NULL;
  }

  emit(tok, &n, TOK_END, i, 0.0f);
  *count = n;
  tok[0].cap = (size_t)n;
  return tok;
}

