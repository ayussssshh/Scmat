#include "expr_internal.h"
#include <stdio.h>

void expr_set_error(ExprError *err, int pos, const char *msg) {
    if (!err) return;
    err->pos = pos;
    snprintf(err->message, sizeof err->message, "%s", msg);
}