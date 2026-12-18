#include "expr.h"
#include "expr_internal.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


const char *const VAR_NAMES[EXPR_VAR_COUNT] = { "x", "y", "z", "u", "v" };



static const Token *peek(const Parser *p) {
    return &p->tok[p->i];
}


static const Token *advance(Parser *p) {
    const Token *t = &p->tok[p->i];
    if (t->type != TOK_END) p->i++;
    return t;
}


static bool expect(Parser *p, TokenType type, const char *msg) {
    if (peek(p)->type == type) {
        advance(p);
        return true;
    }
    expr_set_error(p->err, peek(p)->pos, msg);
    return false;
}



static Node *node_new(NodeType type){
    Node *n = calloc(1, sizeof(Node));
    if(!n) return NULL;
    n->type = type;
    return n;
}



Node *make_num(float value){
    Node *n = node_new(NODE_NUM);
    n->value = value;
    return n;
}


// var = 0 for x
// var = 1 for y
// var = 2 for t
Node *make_var(int var){
    Node *n = node_new(NODE_VAR);
    n->type = NODE_VAR;
    n->var = var;
    return n;
}


// for now the unary has only one type NODE_NEG but in future is can have other type so the function is flexible for that
Node *make_unary(Node *a, NodeType type){
    Node *n = node_new(type);
    if(!n){
        free(a);
        return NULL;
    }
    n->a = a;
    return n;
}


Node *make_binary(NodeType type, Node *left, Node *right){
    Node *n = node_new(type);
    if(!n){
        free(left); free(right);
        return  NULL;
    }
    n->a = left;
    n->b = right;
    return n;
}


//if the function takes only one argument , make b = NULL
Node *make_call(Node *a, Node *b, const FuncEntry *fn){
    Node *n = node_new(NODE_CALL);
    if (!n) {
        free(a); free(b);
        return NULL;
    }
    n->fn = fn;
    n->a = a;
    n->b = b;
    return n;
}



void node_destroy(Node *n){
    if(!n) return;
    node_destroy(n->a); 
    node_destroy(n->b);
    free(n);
}






#define MAX_DEPTH 256

static Node *parse_expr(Parser *p);
static Node *parse_term(Parser *p);
static Node *parse_unary(Parser *p);
static Node *parse_power(Parser *p);
static Node *parse_primary(Parser *p);

// depth guard
static bool enter(Parser *p) {
    if (++p->depth > MAX_DEPTH) {
        expr_set_error(p->err, peek(p)->pos, "expression nested too deeply");
        return false;
    }
    return true;
}


// handle '+' amd '-'
static Node *parse_expr(Parser *p){
    if(!enter(p)) return NULL;

    Node *left = parse_term(p);

    while (left && (peek(p)->type == TOK_PLUS || peek(p)->type == TOK_MINUS)) {

        NodeType t = (advance(p)->type == TOK_PLUS) ? NODE_ADD : NODE_SUB;
        Node *right = parse_term(p);

        if(!right) {
            node_destroy(left);
            left = NULL;
            break;
        }

        left = make_binary(t, left, right);

    }

    p->depth--;
    return left;
}



// handle '*' and '/'
static Node *parse_term(Parser *p){

    Node *left = parse_unary(p);

    while(left && (peek(p)->type == TOK_STAR || peek(p)->type == TOK_SLASH)){
        NodeType t = (advance(p)->type == TOK_STAR) ? NODE_MUL : NODE_DIV;

        Node *right = parse_unary(p);
        if(!right){
            node_destroy(left);
            left = NULL;
            break;
        }

        left = make_binary(t, left, right);
    }

    return left;
}



// handle negetive and '^'
static Node *parse_unary(Parser *p){

    if (peek(p)->type == TOK_MINUS) {
        if(!enter(p)) return NULL;

        advance(p);
        
        Node *operand = parse_unary(p);
        p->depth--;
        return operand ? make_unary(operand, NODE_NEG) : NULL;
    }

    return parse_power(p);
}



static Node *parse_power(Parser *p){

    Node *base = parse_primary(p);
    if(!base) return NULL;

    if(peek(p)->type == TOK_CARET){
        
        advance(p);
        Node *exponent = parse_unary(p);
        p->depth--;

        if(!exponent) {
            node_destroy(base);
            return NULL;
        }

        return make_binary(NODE_POW, base, exponent);
    }

    return base;
}



static Node *parse_call(Parser *p, const Token *name){

    const FuncEntry *fn = func_find(name->name);
    if(!fn){
        char msg[64];
        snprintf(msg, sizeof(msg), "unknown function '%s'", name->name);
        expr_set_error(p->err, name->pos, msg);
        return NULL;
    }

    advance(p);

    Node *arg[2] = {NULL, NULL};

    for(int k = 0; k < fn->argc; k++){
        if(k>0 && !expect(p, TOK_COMMA, "wrong number of argument (expected ',')") ) goto fail;
        arg[k] = parse_expr(p);
        if(!arg[k]) goto fail;
    }

    if(!expect(p, TOK_RPAREN, "expected ')' (too many arguments?)")) goto fail;

    return make_call(arg[0], arg[1], fn);

    
    fail:
        node_destroy(arg[0]);
        node_destroy(arg[1]);
        return NULL;
}



static Node *parse_name(Parser *p){
    const Token *tok = advance(p);

    if(peek(p)->type == TOK_LPAREN){
        return parse_call(p, tok);
    }

    for(int v = 0; v < EXPR_VAR_COUNT; v++){
        if(strcmp(tok->name, VAR_NAMES[v]) == 0){
            return make_var(v);
        }
    }

    float value;
    if(const_find(tok->name, &value)){
        return make_num(value);
    }

    char msg[64];
    snprintf(msg, sizeof msg, "unknown name '%s'", tok->name);
    expr_set_error(p->err, tok->pos, msg);
    return NULL;
}



static Node *parse_primary(Parser *p){

    const Token *tok = peek(p);

    switch (tok->type) {
        case TOK_NUM: {
            advance(p);
            return make_num(tok->value);
        }

        case TOK_NAME: {
            return parse_name(p);
        }

        case TOK_LPAREN: {
            advance(p);
            Node *inner = parse_expr(p);
            if(!inner) return NULL;
            if (!expect(p, TOK_RPAREN, "missing ')' to close bracket")) {
                node_destroy(inner);
                return NULL;
            }
            return inner;
        }

        default:
        expr_set_error(p->err, tok->pos,
                       tok->type == TOK_END ? "unexpected end of expression"
                                          : "unexpected token");
        return NULL;
    
    }

}


Node *parse(const Token *tok, int count, ExprError *err){
    Parser p = {.tok = tok, .count = count, .i = 0, .depth = 0, .err = err};

    Node *root = parse_expr(&p);

    if(!root) return NULL;

    if (peek(&p)->type != TOK_END) {            
        expr_set_error(err, peek(&p)->pos, "unexpected token");
        node_destroy(root);
        return NULL;
    }
    return root;
}