#include "expr.h"
#include "expr_internal.h"

#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void expr_set_error(ExprError *err, int pos, const char *msg) {
  if (!err)
    return;
  err->pos = pos;
  snprintf(err->message, sizeof err->message, "%s", msg);
}

typedef struct Expr {
    Node *root_LHS;
    Node *root_RHS;   /* NULL when there is no '=' */
    ExprType expr_type;
} Expr;

Expr *expr_parse(Token *toks, int count, ExprError *err)
{
    if (err) {
        err->message[0] = '\0';
    }

    Token *lhs = NULL, *rhs = NULL;
    int lhs_n = 0, rhs_n = 0;
    Node *root_LHS = NULL;
    Node *root_RHS = NULL;
    Expr *expr = NULL;

    if (split_equal(toks, count, &lhs, &lhs_n, &rhs, &rhs_n, err) != 0)
        goto fail;

    root_LHS = parse(lhs, lhs_n, err);
    if (!root_LHS) {
        if (err && err->message[0] == '\0')
            expr_set_error(err, 0, "out of memory");
        goto fail;
    }

    if (rhs) {
        root_RHS = parse(rhs, rhs_n, err);
        if (!root_RHS) {
            if (err && err->message[0] == '\0')
                expr_set_error(err, 0, "out of memory");
            goto fail;
        }
    }

    expr = malloc(sizeof(Expr));
    if (!expr) {
        expr_set_error(err, 0, "out of memory");
        goto fail;
    }
    expr->root_LHS = root_LHS;
    expr->root_RHS = root_RHS;
    expr->expr_type = classifier(root_LHS, root_RHS);

    free(lhs);
    free(rhs);
    free(toks);
    return expr;

fail:
    node_destroy(root_LHS);   /* must accept NULL */
    node_destroy(root_RHS);
    free(lhs);
    free(rhs);
    free(toks);
    return NULL;
}

static float eval_node(const Node *n, const float *vars) {

  if (!n) return NAN;

  switch (n->type) {
  case NODE_NUM: {
    return n->value;
  }
  case NODE_VAR: {
    return vars[n->var];
  }
  case NODE_NEG: {
    return -eval_node(n->a, vars);
  }

  case NODE_ADD: {
    return eval_node(n->a, vars) + eval_node(n->b, vars);
  }
  case NODE_SUB: {
    return eval_node(n->a, vars) - eval_node(n->b, vars);
  }
  case NODE_MUL: {
    return eval_node(n->a, vars) * eval_node(n->b, vars);
  }
  case NODE_DIV: {
    return eval_node(n->a, vars) / eval_node(n->b, vars);
  }
  case NODE_POW: {
    return powf(eval_node(n->a, vars), eval_node(n->b, vars));
  }

  case NODE_CALL: {
    if (n->fn->argc == 1) {
      return n->fn->f1(eval_node(n->a, vars));
    }
    return n->fn->f2(eval_node(n->a, vars), eval_node(n->b, vars));
  }
  }
  return NAN;
}

Evaluated *expr_eval(const Expr *e, const float vars[EXPR_VAR_COUNT]) {
  Evaluated *eval = malloc(sizeof(Evaluated));
  if (!eval) {
    fprintf(stderr, "memory allcation fail in expr_eval");
    return NULL;
  }
  eval->lhs_value = eval_node(e->root_LHS, vars);
  eval->rhs_value = eval_node(e->root_RHS, vars);
  return eval;
}

void expr_destroy(Expr *expr)
{
    if (!expr) return;
    node_destroy(expr->root_LHS);
    node_destroy(expr->root_RHS);
    free(expr);
}




typedef  struct{

  Expr **childs;
  size_t child_count;

} Program;


Token **handle_semicol(const char *text, ExprError *err, size_t *out_count)
{
    int count = 0;
    *out_count = 0;

    Token *toks = lex(text, &count, err);
    if (!toks || count <= 0) return NULL;

    Token **childs = NULL;
    size_t n_childs = 0, cap_childs = 0;
    size_t start = 0;

    for (size_t i = 0; i < (size_t)count; i++) {
        TokenType t = toks[i].type;               
        if (t != TOK_SEMICOL && t != TOK_END) continue;

        if (t == TOK_END && i == start) break;

        size_t len = i - start + 1;              

        Token *seg = malloc(len * sizeof(Token));
        if (!seg) goto fail;
        memcpy(seg, &toks[start], len * sizeof(Token));
        seg[len - 1].type = TOK_END;              
        seg[0].cap = len;                        

        if (n_childs == cap_childs) {
            size_t new_cap = cap_childs ? cap_childs * 2 : 4;
            Token **tmp = realloc(childs, new_cap * sizeof(Token *));
            if (!tmp) { free(seg); goto fail; }
            childs = tmp;
            cap_childs = new_cap;
        }
        childs[n_childs++] = seg;
        start = i + 1;
    }

    free(toks);                                   
    *out_count = n_childs;
    return childs;

fail:
    for (size_t k = 0; k < n_childs; k++) free(childs[k]);
    free(childs);
    free(toks);
    return NULL;
}




Program *create_program(const char *text, ExprError *err){
  
  size_t out_count;

  Token **toks_arr = handle_semicol(text, err, &out_count);

  Program *program = malloc(sizeof(Program));

  if(!program){
    fprintf(stderr, "memory fail in create_program");
    return NULL;
  }

  Expr **node_arr = malloc(out_count * sizeof(Expr));

    if(!node_arr){
    fprintf(stderr, "memory fail in create_program");
    free(program);
    return NULL;
  }

  for (size_t i = 0; i < out_count; i++) {
    node_arr[i] = expr_parse(toks_arr[i], toks_arr[i][0].cap, err);
  }

  program->child_count = out_count;
  program->childs = node_arr;

  return program;
}