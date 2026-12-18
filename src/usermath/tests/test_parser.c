#include "expr_internal.h"
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------- tree to text ---------- */

typedef struct { char *buf; size_t cap; size_t len; } Out;

static void put(Out *o, const char *fmt, ...) {
    if (o->len >= o->cap) return;
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(o->buf + o->len, o->cap - o->len, fmt, ap);
    va_end(ap);
    if (n > 0) o->len += (size_t)n;
}

//static const char *VAR_NAMES[] = { "x", "y", "t" };

static void print_tree(const Node *n, Out *o);

static void print_binary(const Node *n, const char *op, Out *o) {
    put(o, "(");
    print_tree(n->a, o);
    put(o, " %s ", op);
    print_tree(n->b, o);
    put(o, ")");
}

static void print_tree(const Node *n, Out *o) {
    switch (n->type) {
    case NODE_NUM: put(o, "%g", (double)n->value);      break;
    case NODE_VAR: put(o, "%s", VAR_NAMES[n->var]);     break;
    case NODE_NEG: put(o, "(-"); print_tree(n->a, o); put(o, ")"); break;
    case NODE_ADD: print_binary(n, "+", o); break;
    case NODE_SUB: print_binary(n, "-", o); break;
    case NODE_MUL: print_binary(n, "*", o); break;
    case NODE_DIV: print_binary(n, "/", o); break;
    case NODE_POW: print_binary(n, "^", o); break;
    case NODE_CALL:
        put(o, "%s(", n->fn->name);
        print_tree(n->a, o);
        if (n->fn->argc == 2) { put(o, ", "); print_tree(n->b, o); }
        put(o, ")");
        break;
    }
}

/* ---------- test table ---------- */

typedef struct {
    const char *text;
    const char *expect;   /* expected printed tree, or NULL if an error is expected */
    int         err_pos;  /* expected error position (only when expect == NULL), -1 = don't check */
} Case;

static const Case CASES[] = {
    /* good input */
    { "42",              "42",                          0 },
    { "1+2*3",           "(1 + (2 * 3))",               0 },
    { "1-2-3",           "((1 - 2) - 3)",               0 },
    { "-2^2",            "(-(2 ^ 2))",                  0 },
    { "2^3^2",           "(2 ^ (3 ^ 2))",               0 },
    { "2^-1",            "(2 ^ (-1))",                  0 },
    { "--x",             "(-(-x))",                     0 },
    { "12+3*4/(2+1)",    "(12 + ((3 * 4) / (2 + 1)))",  0 },
    { "2*(3+4)",         "(2 * (3 + 4))",               0 },
    { "sin(x)",          "sin(x)",                      0 },
    { "atan2(y,x)",      "atan2(y, x)",                 0 },
    { "sin(cos(x)+1)",   "sin((cos(x) + 1))",           0 },
    { "2*PI",            "(2 * 3.14159)",               0 },  /* change PI to pi if your table is lowercase */

    /* bad input */
    { "",                NULL, 0 },
    { "-",               NULL, 1 },
    { "1 +",             NULL, 3 },
    { "(1+2",            NULL, 4 },
    { "1+2)",            NULL, 3 },
    { "sin(x,y)",        NULL, 5 },
    { "atan2(x)",        NULL, 7 },
    { "sin()",           NULL, 4 },
    { "foo(x)",          NULL, 0 },
    { "sin",             NULL, 0 },
    { "pie",             NULL, 0 },
    { "2x",              NULL, 1 },
    { "3 $ 4",           NULL, 2 },   /* lexer error */
    { "3 + .",           NULL, 4 },   /* lexer error */
};

static bool run_case(const Case *c) {
    ExprError err = {0};
    int count = 0;
    char buf[256] = "";
    bool got_error = false;
    Node *root = NULL;

    Token *toks = lex(c->text, &count, &err);
    if (!toks) {
        got_error = true;
    } else {
        root = parse(toks, count, &err);
        if (!root) got_error = true;
    }

    if (root) {
        Out o = { buf, sizeof buf, 0 };
        print_tree(root, &o);
    }

    printf("\"%s\"\n", c->text);
    if (got_error) printf("  error at %d: %s\n", err.pos, err.message);
    else           printf("  %s\n", buf);

    bool ok;
    if (c->expect == NULL)
        ok = got_error && (c->err_pos < 0 || err.pos == c->err_pos);
    else
        ok = !got_error && strcmp(buf, c->expect) == 0;

    printf("  %s\n\n", ok ? "PASS" : "FAIL");

    node_destroy(root);     /* both accept NULL */
    free(toks);
    return ok;
}

/* 300 nested brackets must give an error, not a crash */
static bool run_depth_case(void) {
    char text[700];
    int n = 0;
    for (int i = 0; i < 300; i++) text[n++] = '(';
    text[n++] = '1';
    for (int i = 0; i < 300; i++) text[n++] = ')';
    text[n] = '\0';

    ExprError err = {0};
    int count = 0;
    Token *toks = lex(text, &count, &err);
    Node *root = toks ? parse(toks, count, &err) : NULL;

    bool ok = (root == NULL);
    printf("300 nested brackets\n  %s (%s)\n\n",
           ok ? "PASS" : "FAIL",
           ok ? err.message : "parsed, but the depth guard should have stopped it");

    node_destroy(root);
    free(toks);
    return ok;
}

int main(void) {
    int total = (int)(sizeof CASES / sizeof CASES[0]) + 1;
    int failed = 0;

    for (size_t i = 0; i < sizeof CASES / sizeof CASES[0]; i++)
        if (!run_case(&CASES[i])) failed++;
    if (!run_depth_case()) failed++;

    printf("%d/%d passed\n", total - failed, total);
    return failed ? 1 : 0;
}