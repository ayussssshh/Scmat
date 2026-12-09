#pragma once

typedef struct { char message[128]; int pos; } ExprError;

enum {EXPR_VAR_X, EXPR_VAR_Y, EXPR_VAR_T, EXPR_VAR_COUNT};

void expr_set_error(ExprError *err, int pos, const char *msg);


typedef struct Expr Expr;

Expr *expr_parse(const char *text, ExprError *err);
float expr_eval(const Expr *e, const float var[EXPR_VAR_COUNT]);
void expr_destroy(Expr *e);