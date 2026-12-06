#include "./../expr_internal.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static const char *TOKEN_NAMES[] = {
    "NUM", "NAME", "PLUS", "MINUS", "STAR", "SLASH",
    "CARET", "LPAREN", "RPAREN", "COMMA", "END"
};

static void print_tokens(const Token *t, int count) {
    for (int i = 0; i < count; i++) {
        printf("  [%d] %-6s pos=%d", i, TOKEN_NAMES[t[i].type], t[i].pos);
        if (t[i].type == TOK_NUM)  printf(" value=%g", t[i].value);
        if (t[i].type == TOK_NAME) printf(" name=\"%s\"", t[i].name);
        printf("\n");
    }
}

typedef struct {
    const char *text;
    int expect_count;    /* tokens incl. END, or -1 if an error is expected */
    int expect_err_pos;  /* only used when expect_count == -1 */
} Case;

static const Case CASES[] = {
    { "12 + 3*x",                  6, 0 },
    { "sin(x)",                    5, 0 },
    { "atan2(y,x)",                7, 0 },
    { ".5",                        2, 0 },
    { "1e3",                       2, 0 },
    { "2e",                        3, 0 },   /* NUM 2, NAME e, END */
    { "",                          1, 0 },   /* just END */
    { "  x  ",                     2, 0 },
    { "3 + .",                    -1, 4 },
    { "3 $ 4",                    -1, 2 },
    { "averyveryverylongname",    -1, 0 },
};

static bool run_case(const Case *c) {
    ExprError err = {0};
    int count = 0;
    Token *toks = lex(c->text, &count, &err);

    printf("\"%s\"\n", c->text);
    if (toks) print_tokens(toks, count);
    else      printf("  error at %d: %s\n", err.pos, err.message);

    bool ok;
    if (c->expect_count < 0) ok = (toks == NULL && err.pos == c->expect_err_pos);
    else                     ok = (toks != NULL && count == c->expect_count);

    printf("  %s\n\n", ok ? "PASS" : "FAIL");
    free(toks);                      /* free(NULL) is fine */
    return ok;
}

int main(void) {
    int failed = 0;
    int total = (int)(sizeof CASES / sizeof CASES[0]);
    for (int i = 0; i < total; i++)
        if (!run_case(&CASES[i])) failed++;

    printf("%d/%d passed\n", total - failed, total);
    return failed ? 1 : 0;
}