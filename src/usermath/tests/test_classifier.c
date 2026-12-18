#include "./../expr_internal.h"
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int classifier(Node *root_LHS, Node *root_RHS);

static const char *TOKEN_NAMES[] = {
    "NUM", "NAME", "PLUS", "MINUS", "STAR", "SLASH", "CARET",
    "LPAREN", "RPAREN", "COMMA", "EQUAL", "SEMICOL", "END"
};

static const char *TYPE_NAMES[] = {"SCAL", "IMPLI", "EXPLI", "PARA", "INVALID"};

static void print_tokens(const Token *t, int count) {
    for (int i = 0; i < count; i++) {
        printf("  [%d] %-7s pos=%d", i, TOKEN_NAMES[t[i].type], t[i].pos);
        if (t[i].type == TOK_NUM)  printf(" value=%g", t[i].value);
        if (t[i].type == TOK_NAME) printf(" name=\"%s\"", t[i].name);
        printf("\n");
    }
}

static bool close_to(float a, float b) {
    if (isnan(a) && isnan(b)) return true;
    if (isinf(a) || isinf(b)) return a == b;
    return fabsf(a - b) <= 1e-4f * (1.0f + fabsf(b));
}

/* lex -> split_equal -> parse -> classifier. Returns -1 on any failure. */
static int classify_text(const char *text) {
    ExprError err = {0};
    int count = 0;
    Token *toks = lex(text, &count, &err);
    if (!toks) return -1;

    Token *lhs, *rhs;
    int ln, rn;
    int result = -1;
    Node *L = NULL, *R = NULL;

    if (split_equal(toks, count, &lhs, &ln, &rhs, &rn, &err) == 0) {
        L = parse(lhs, ln, &err);
        R = rhs ? parse(rhs, rn, &err) : NULL;
        if (L && (!rhs || R)) result = classifier(L, R);
        free(lhs);
        free(rhs);
    }
    node_destroy(L);
    node_destroy(R);
    free(toks);
    return result;
}

typedef struct {
    const char *text;
    int   err_pos;        /* -1 = parse must succeed; >=0 = must fail at this pos;
                             -2 = must fail, pos not checked */
    float vars[EXPR_VAR_COUNT];   /* x y z u v */
    float lhs;            /* expected lhs value */
    bool  has_rhs;
    float rhs;            /* checked only if has_rhs */
    int   type;           /* ExprType, or -1 to skip the classifier check */
} Case;

static const Case CASES[] = {
    /* ---- valid: precedence / associativity ---- */
    { "1+2*3",        -1, {0},             7,        false, 0,    EXPR_SCAL },
    { "-2^2",         -1, {0},            -4,        false, 0,    EXPR_SCAL },
    { "2^3^2",        -1, {0},           512,        false, 0,    EXPR_SCAL },
    { "10-3-2",       -1, {0},             5,        false, 0,    EXPR_SCAL },
    { "2^-1",         -1, {0},             0.5f,     false, 0,    EXPR_SCAL },
    { "(1+2)*3",      -1, {0},             9,        false, 0,    EXPR_SCAL },
    /* ---- valid: functions, constants ---- */
    { "sin(PI/2)",    -1, {0},             1,        false, 0,    EXPR_SCAL },
    { "atan2(1,1)",   -1, {0},             0.785398f,false, 0,    EXPR_SCAL },
    { "max(2,7)",     -1, {0},             7,        false, 0,    EXPR_SCAL },
    { "mod(-1,3)",    -1, {0},             2,        false, 0,    EXPR_SCAL },
    /* ---- valid: variables (x y z u v) ---- */
    { "x*y+z",        -1, {2,3,4},        10,        false, 0,    -1 },
    { "u+x",          -1, {1,0,0,5},       6,        false, 0,    EXPR_INVALID },
    /* ---- valid: with '=' (lhs and rhs both evaluated) ---- */
    { "z = x*2",      -1, {3,0,5},         5,        true,  6,    EXPR_EXPLI },
    { "x = u+v",      -1, {0,0,0,1,2},     0,        true,  3,    EXPR_PARA },
    { "x^2+y^2 = 1",  -1, {3,4},          25,        true,  1,    EXPR_IMPLI },
    { "z = x+z",      -1, {1,0,2},         2,        true,  3,    EXPR_IMPLI },
    { "1 = 2",        -1, {0},             1,        true,  2,    EXPR_SCAL },
    /* ---- must fail ---- */
    { "2+",           2,  {0}, 0, false, 0, -1 },
    { "(1",           2,  {0}, 0, false, 0, -1 },
    { "1 2",          2,  {0}, 0, false, 0, -1 },
    { "sin(1,2)",     5,  {0}, 0, false, 0, -1 },
    { "atan2(1)",     7,  {0}, 0, false, 0, -1 },
    { "foo(1)",       0,  {0}, 0, false, 0, -1 },
    { "w+1",          0,  {0}, 0, false, 0, -1 },
    { "1=2=3",        3,  {0}, 0, false, 0, -1 },
    { "=1",           0,  {0}, 0, false, 0, -1 },
    { "1=",           1,  {0}, 0, false, 0, -1 },
    { "3 $ 4",        2,  {0}, 0, false, 0, -1 },
    { "3 + .",        4,  {0}, 0, false, 0, -1 },
    { "averyveryverylongname", 0, {0}, 0, false, 0, -1 },
    { "",             0,  {0}, 0, false, 0, -1 },   /* empty input */
};

static bool run_case(const Case *c) {
    ExprError err = {0};
    int count = 0;
    bool ok = true;

    printf("\"%s\"\n", c->text);
    Token *toks = lex(c->text, &count, &err);
    if (toks) print_tokens(toks, count);

    Expr *e = toks ? expr_parse(toks, count, &err) : NULL;  /* takes toks */

    if (c->err_pos != -1) {                 /* failure expected */
        if (e) { printf("  expected an error, got an Expr\n"); ok = false; }
        else {
            printf("  error at %d: %s\n", err.pos, err.message);
            if (err.message[0] == '\0') ok = false;
            if (c->err_pos >= 0 && err.pos != c->err_pos) ok = false;
        }
        if (e) expr_destroy(e);
        printf("  %s\n\n", ok ? "PASS" : "FAIL");
        return ok;
    }

    if (!e) {
        printf("  unexpected error at %d: %s\n  FAIL\n\n", err.pos, err.message);
        return false;
    }

    Evaluated *ev = expr_eval(e, c->vars);
    if (!ev) { printf("  eval returned NULL\n"); ok = false; }
    else {
        printf("  lhs=%g", ev->lhs_value);
        if (c->has_rhs) printf(" rhs=%g", ev->rhs_value);
        printf("\n");
        if (!close_to(ev->lhs_value, c->lhs)) { printf("  lhs expected %g\n", c->lhs); ok = false; }
        if (c->has_rhs && !close_to(ev->rhs_value, c->rhs)) { printf("  rhs expected %g\n", c->rhs); ok = false; }
        free(ev);
    }
    expr_destroy(e);

    if (c->type >= 0) {
        int t = classify_text(c->text);
        printf("  type=%s\n", t >= 0 ? TYPE_NAMES[t] : "(failed)");
        if (t != c->type) { printf("  type expected %s\n", TYPE_NAMES[c->type]); ok = false; }
    }

    printf("  %s\n\n", ok ? "PASS" : "FAIL");
    return ok;
}

/* nesting depth: 100 levels must parse, 300 must hit the guard */
static bool run_depth(int depth, bool should_parse) {
    size_t n = (size_t)depth * 2 + 2;
    char *s = malloc(n);
    memset(s, '(', depth);
    s[depth] = '1';
    memset(s + depth + 1, ')', depth);
    s[n - 1] = '\0';

    ExprError err = {0};
    int count = 0;
    Token *toks = lex(s, &count, &err);
    Expr *e = toks ? expr_parse(toks, count, &err) : NULL;
    bool ok = (e != NULL) == should_parse;

    printf("depth %d: %s\n  %s\n\n", depth, e ? "parsed" : err.message, ok ? "PASS" : "FAIL");
    expr_destroy(e);
    free(s);
    return ok;
}

/* semicolon splitting: how many segments, and each ends with TOK_END */
static bool run_semicol(const char *text, size_t expect) {
    ExprError err = {0};
    size_t n = 0;
    Token **segs = handle_semicol(text, &err, &n);
    bool ok = (n == expect);

    for (size_t i = 0; i < n; i++) {
        size_t len = segs[i][0].cap;
        if (segs[i][len - 1].type != TOK_END) ok = false;
        free(segs[i]);
    }
    free(segs);

    printf("\"%s\" -> %zu segments (expected %zu)\n  %s\n\n", text, n, expect, ok ? "PASS" : "FAIL");
    return ok;
}

int main(void) {
    int failed = 0, total = 0;

    for (size_t i = 0; i < sizeof CASES / sizeof CASES[0]; i++, total++)
        if (!run_case(&CASES[i])) failed++;

    total += 2;
    if (!run_depth(100, true))  failed++;
    if (!run_depth(300, false)) failed++;

    total += 3;
    if (!run_semicol("x=1;y=2", 2))   failed++;
    if (!run_semicol("x=1;y=2;", 2))  failed++;   /* trailing ';' -> no empty child */
    if (!run_semicol("z=x*2", 1))     failed++;

    printf("%d/%d passed\n", total - failed, total);
    return failed ? 1 : 0;
}