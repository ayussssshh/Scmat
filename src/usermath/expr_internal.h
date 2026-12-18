#pragma once
#include "expr.h"

#include <stdbool.h>
#include <stddef.h>

#define EXPR_NAME_MAX 16            /* name[] size, including the '\0' */

typedef enum {
    TOK_NUM, TOK_NAME,
    TOK_PLUS, TOK_MINUS, TOK_STAR, TOK_SLASH, TOK_CARET,
    TOK_LPAREN, TOK_RPAREN, TOK_COMMA,
    TOK_EQUAL, TOK_SEMICOL,
    TOK_END
} TokenType;

typedef struct {
    TokenType type;
    float     value;                /* TOK_NUM */
    char      name[EXPR_NAME_MAX];  /* TOK_NAME */
    int       pos;                  /* index in the source text */
    size_t    cap;                  // length of array  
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
    int var; // NODE_VAR 0 x, 1 y, 2 z, 3 u, 4 v 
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




extern const char *const VAR_NAMES[EXPR_VAR_COUNT];


Node *make_num(float value);
Node *make_var(int var);
Node *make_unary(Node *a, NodeType type);
Node *make_binary(NodeType type, Node *left, Node *right);
Node *make_call(Node *a, Node *b, const FuncEntry *fn);
void node_destroy(Node *n);

Node *parse(const Token *tok, int count, ExprError *err);



int split_equal(const Token *toks, int count, Token **lhs, int *lhs_n, Token **rhs, int *rhs_n, ExprError *err);
Expr *expr_parse(Token *toks, int count, ExprError *err);
Token **handle_semicol(const char *text, ExprError *err, size_t *out_count);
int classifier(Node *root_LHS, Node *root_RHS);


typedef enum{
    EXPR_SCAL, EXPR_IMPLI, EXPR_EXPLI, EXPR_PARA, EXPR_INVALID
} ExprType;


typedef struct{
    float lhs_value;
    float rhs_value;
} Evaluated;

Evaluated *expr_eval(const Expr *e, const float vars[EXPR_VAR_COUNT]);