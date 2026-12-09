/* Tests the PUBLIC API only (expr.h): parse a string, evaluate, destroy. */
#include "expr.h"
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#define RUN(call) do { total++; if (!(call)) failed++; } while (0)

static int total  = 0;
static int failed = 0;

static bool close_enough(float a, float b) {
    return fabsf(a - b) <= 1e-5f * fmaxf(1.0f, fabsf(b));
}

static void set_vars(float vars[EXPR_VAR_COUNT], float x, float y, float t) {
    vars[EXPR_VAR_X] = x;
    vars[EXPR_VAR_Y] = y;
    vars[EXPR_VAR_T] = t;
}

/* ---------- 1. value cases ---------- */

typedef enum { EXPECT_VALUE, EXPECT_INF, EXPECT_NAN } Kind;

typedef struct {
    const char *text;
    float x, y, t;
    Kind  kind;
    float expect;      /* only for EXPECT_VALUE */
} EvalCase;

static const EvalCase EVAL_CASES[] = {
    /* precedence and associativity */
    { "12+3*4/(2+1)",   0, 0, 0,   EXPECT_VALUE, 16.0f },
    { "-2^2",           0, 0, 0,   EXPECT_VALUE, -4.0f },
    { "2^3^2",          0, 0, 0,   EXPECT_VALUE, 512.0f },
    { "2^-1",           0, 0, 0,   EXPECT_VALUE, 0.5f },
    { "10-4-3",         0, 0, 0,   EXPECT_VALUE, 3.0f },
    { "8/4/2",          0, 0, 0,   EXPECT_VALUE, 1.0f },
    { "--5",            0, 0, 0,   EXPECT_VALUE, 5.0f },

    /* variables */
    { "x*y+1",          2, 3, 0,   EXPECT_VALUE, 7.0f },
    { "x^2 - y^2",      2, 1, 0,   EXPECT_VALUE, 3.0f },
    { "t*2",            0, 0, 1.5f, EXPECT_VALUE, 3.0f },

    /* constants (uppercase, matching funcs.c; change if you lowercased them) */
    { "2*PI",           0, 0, 0,   EXPECT_VALUE, 6.2831853f },
    { "ln(E)",          0, 0, 0,   EXPECT_VALUE, 1.0f },

    /* one-argument functions */
    { "sin(PI/2)",      0, 0, 0,   EXPECT_VALUE, 1.0f },
    { "cos(0)",         0, 0, 0,   EXPECT_VALUE, 1.0f },
    { "sqrt(16)",       0, 0, 0,   EXPECT_VALUE, 4.0f },
    { "abs(-3)",        0, 0, 0,   EXPECT_VALUE, 3.0f },
    { "floor(-0.5)",    0, 0, 0,   EXPECT_VALUE, -1.0f },
    { "fract(1.25)",    0, 0, 0,   EXPECT_VALUE, 0.25f },
    { "sign(-7)",       0, 0, 0,   EXPECT_VALUE, -1.0f },

    /* two-argument functions */
    { "atan2(1,1)",     0, 0, 0,   EXPECT_VALUE, 0.7853982f },
    { "pow(2,10)",      0, 0, 0,   EXPECT_VALUE, 1024.0f },
    { "hypot(3,4)",     0, 0, 0,   EXPECT_VALUE, 5.0f },
    { "mod(-1,3)",      0, 0, 0,   EXPECT_VALUE, 2.0f },
    { "max(x,y)",       2, 5, 0,   EXPECT_VALUE, 5.0f },
    { "min(x,y)",       2, 5, 0,   EXPECT_VALUE, 2.0f },

    /* nesting */
    { "sin(cos(x)+1)",  0, 0, 0,   EXPECT_VALUE, 0.9092974f },   /* sin(2) */
    { "sin(x)*cos(y)",  1.5707964f, 0, 0, EXPECT_VALUE, 1.0f },

    /* bad math must NOT crash; it returns inf / NaN */
    { "1/0",            0, 0, 0,   EXPECT_INF, 0 },
    { "sqrt(-1)",       0, 0, 0,   EXPECT_NAN, 0 },
    { "0/0",            0, 0, 0,   EXPECT_NAN, 0 },
};

static bool run_eval_case(const EvalCase *c) {
    ExprError err = {0};
    Expr *e = expr_parse(c->text, &err);
    if (!e) {
        printf("%-20s parse failed at %d: %s   FAIL\n", c->text, err.pos, err.message);
        return false;
    }

    float vars[EXPR_VAR_COUNT];
    set_vars(vars, c->x, c->y, c->t);
    float r = expr_eval(e, vars);

    bool ok = false;
    switch (c->kind) {
    case EXPECT_VALUE: ok = close_enough(r, c->expect); break;
    case EXPECT_INF:   ok = isinf(r);                   break;
    case EXPECT_NAN:   ok = isnan(r);                   break;
    }

    if (c->kind == EXPECT_VALUE)
        printf("%-20s = %-10g (expected %-10g) %s\n", c->text, r, c->expect, ok ? "PASS" : "FAIL");
    else
        printf("%-20s = %-10g (expected %s) %s\n", c->text, r,
               c->kind == EXPECT_INF ? "inf" : "nan", ok ? "PASS" : "FAIL");

    expr_destroy(e);
    return ok;
}

/* ---------- 2. error cases through the public API ---------- */

typedef struct { const char *text; int pos; } ErrCase;

static const ErrCase ERR_CASES[] = {
    { "",          0 },
    { "1 +",       3 },
    { "(1+2",      4 },
    { "1+2)",      3 },
    { "sin(x,y)",  5 },
    { "atan2(x)",  7 },
    { "foo(x)",    0 },
    { "sin",       0 },
    { "2x",        1 },
    { "3 $ 4",     2 },
};

static bool run_err_case(const ErrCase *c) {
    ExprError err = {0};
    Expr *e = expr_parse(c->text, &err);

    bool ok = (e == NULL) && (err.pos == c->pos) && (err.message[0] != '\0');
    printf("\"%s\"  ->  ", c->text);
    if (e) printf("parsed, but should have failed");
    else   printf("error at %d: %s", err.pos, err.message);
    printf("   %s\n", ok ? "PASS" : "FAIL");

    expr_destroy(e);    /* NULL is fine */
    return ok;
}

/* ---------- 3. lifecycle ---------- */

/* one Expr, many evaluations: the whole point of "parse once, evaluate many" */
static bool test_reuse(void) {
    Expr *e = expr_parse("x*x", NULL);
    if (!e) { printf("reuse: parse failed   FAIL\n"); return false; }

    bool ok = true;
    float vars[EXPR_VAR_COUNT];
    for (int i = 0; i <= 4; i++) {
        set_vars(vars, (float)i, 0, 0);
        ok = ok && close_enough(expr_eval(e, vars), (float)(i * i));
    }
    printf("one Expr evaluated at x = 0..4   %s\n", ok ? "PASS" : "FAIL");
    expr_destroy(e);
    return ok;
}

/* two Exprs alive at the same time must not interfere */
static bool test_two_alive(void) {
    Expr *a = expr_parse("x+1", NULL);
    Expr *b = expr_parse("x*2", NULL);
    bool ok = (a != NULL && b != NULL);

    if (ok) {
        float vars[EXPR_VAR_COUNT];
        set_vars(vars, 10, 0, 0);
        ok = close_enough(expr_eval(a, vars), 11.0f)
          && close_enough(expr_eval(b, vars), 20.0f)
          && close_enough(expr_eval(a, vars), 11.0f);
    }
    printf("two Exprs alive at once   %s\n", ok ? "PASS" : "FAIL");
    expr_destroy(a);
    expr_destroy(b);
    return ok;
}

/* err == NULL is allowed on both good and bad input */
static bool test_null_err(void) {
    Expr *bad  = expr_parse("1 +", NULL);
    Expr *good = expr_parse("1 + 1", NULL);

    bool ok = (bad == NULL) && (good != NULL);
    if (good) {
        float vars[EXPR_VAR_COUNT] = {0};
        ok = ok && close_enough(expr_eval(good, vars), 2.0f);
    }
    printf("err == NULL accepted   %s\n", ok ? "PASS" : "FAIL");
    expr_destroy(good);
    return ok;
}

static bool test_destroy_null(void) {
    expr_destroy(NULL);     /* must not crash */
    printf("expr_destroy(NULL)   PASS\n");
    return true;
}

/* an ExprError reused after a failure must be cleared by a later success */
static bool test_error_reset(void) {
    ExprError err = {0};
    Expr *bad = expr_parse("1 +", &err);
    Expr *good = expr_parse("1 + 1", &err);

    bool ok = (bad == NULL) && (good != NULL) && (err.message[0] == '\0');
    printf("error message cleared on a later success   %s\n", ok ? "PASS" : "FAIL");
    expr_destroy(good);
    return ok;
}

int main(void) {
    printf("--- values ---\n");
    for (size_t i = 0; i < sizeof EVAL_CASES / sizeof EVAL_CASES[0]; i++)
        RUN(run_eval_case(&EVAL_CASES[i]));

    printf("\n--- errors ---\n");
    for (size_t i = 0; i < sizeof ERR_CASES / sizeof ERR_CASES[0]; i++)
        RUN(run_err_case(&ERR_CASES[i]));

    printf("\n--- lifecycle ---\n");
    RUN(test_reuse());
    RUN(test_two_alive());
    RUN(test_null_err());
    RUN(test_destroy_null());
    RUN(test_error_reset());

    printf("\n%d/%d passed\n", total - failed, total);
    return failed ? 1 : 0;
}
