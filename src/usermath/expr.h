#pragma once



typedef struct { char message[128]; int pos; } ExprError;

enum {EXPR_VAR_X, EXPR_VAR_Y, EXPR_VAR_Z ,EXPR_VAR_U, EXPR_VAR_V, EXPR_VAR_COUNT};

void expr_set_error(ExprError *err, int pos, const char *msg);


typedef struct Expr Expr;

void expr_destroy(Expr *e);