#pragma once
#include "expr.h"

#include <stdbool.h>

#define EXPR_NAME_MAX 16            /* name[] size, including the '\0' */

typedef enum {
    TOK_NUM, TOK_NAME,
    TOK_PLUS, TOK_MINUS, TOK_STAR, TOK_SLASH, TOK_CARET,
    TOK_LPAREN, TOK_RPAREN, TOK_COMMA,
    TOK_END
} TokenType;

typedef struct {
    TokenType type;
    float     value;                /* TOK_NUM */
    char      name[EXPR_NAME_MAX];  /* TOK_NAME */
    int       pos;                  /* index in the source text */
} Token;

/* lexer.c */
Token *lex(const char *text, int *count, ExprError *err);


typedef struct{
    const char *name;
    int argc;
    float (*f1)(float);
    float (*f2)(float, float);  
} FuncEntry;

const FuncEntry *func_find(const char *name);
bool const_find(const char *name, float *out);


typedef struct{
    const char *name;
    float value;
} ConstEntry;


typedef enum {
    NODE_NUM, NODE_VAR, NODE_NEG, NODE_ADD, NODE_SUB, NODE_MUL, NODE_DIV, NODE_POW, NODE_CALL
} NodeType;

typedef struct Node{
    NodeType type;
    float value; // NODE_NUM
    int var; // NODE_VAR 0 x, 1 y, 2 t 
    const FuncEntry *fn;
    struct Node *a, *b;
} Node;


typedef struct Parser{
    const Token *tok;
    int count; // how many token are there
    int i; //index of current token
    int depth; // recursion guard
    ExprError *err; 
} Parser;




static const char *VAR_NAMES[EXPR_VAR_COUNT] = { "x", "y", "t" };


Node *make_num(float value);
Node *make_var(int var);
Node *make_unary(Node *a, NodeType type);
Node *make_binary(NodeType type, Node *left, Node *right);
Node *make_call(Node *a, Node *b, const FuncEntry *fn);
void node_destroy(Node *n);

Node *parse(const Token *tok, int count, ExprError *err);