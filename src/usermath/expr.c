#include "expr.h"
#include "expr_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

void expr_set_error(ExprError *err, int pos, const char *msg) {
    if (!err) return;
    err->pos = pos;
    snprintf(err->message, sizeof err->message, "%s", msg);
}


struct Expr{
    Node *root;
};


Expr *expr_parse(const char *text, ExprError *err){

    if(err){
        err->message[0] = '\0';
    }

    int count = 0;
    Token *toks = lex(text, &count, err);
    if(!toks) return NULL;

    Node *root = parse(toks, count, err);

    free(toks);

    if(!root){
        if (err->message[0] == '\0') {
            expr_set_error(err, 0, "out of memory");
        }
        return NULL;
    }

    Expr *expr = malloc(sizeof(Expr));
    if(!expr){
        node_destroy(root);
        return NULL;
    } 
    expr->root = root;
    return expr;
}



static float eval_node(const Node *n, const float *vars){

    switch (n->type) {
        case NODE_NUM:{
            return n->value;
        }
        case NODE_VAR:{
            return vars[n->var];
        }
        case NODE_NEG:{
            return -eval_node(n->a, vars);
        }

        case NODE_ADD:{
            return eval_node(n->a, vars) + eval_node(n->b, vars);
        }
        case NODE_SUB:{
            return eval_node(n->a, vars) - eval_node(n->b, vars);
        }
        case NODE_MUL:{
            return eval_node(n->a, vars) * eval_node(n->b, vars);
        }
        case NODE_DIV:{
            return eval_node(n->a, vars) / eval_node(n->b, vars);
        }
        case NODE_POW:{
            return powf(eval_node(n->a, vars), eval_node(n->b, vars));
        }

        case NODE_CALL:{
            if(n->fn->argc == 1){
                return n->fn->f1(eval_node(n->a, vars));
            }
            return n->fn->f2(eval_node(n->a, vars), eval_node(n->b, vars));
        }
        return NAN;
    }

}


float expr_eval(const Expr *e, const float vars[EXPR_VAR_COUNT]){
    return eval_node(e->root, vars);
}

void expr_destroy(Expr *e) {
    if (!e) return;
    node_destroy(e->root);
    free(e);
}