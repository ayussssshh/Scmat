#pragma once

typedef struct { char message[128]; int pos; } ExprError;

void expr_set_error(ExprError *err, int pos, const char *msg);