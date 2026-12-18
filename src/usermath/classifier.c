#include "expr.h"
#include "expr_internal.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>



int split_equal(const Token *toks, int count, Token **lhs, int *lhs_n, Token **rhs, int *rhs_n, ExprError *err){

    *lhs = NULL;  *lhs_n = 0;
    *rhs = NULL;  *rhs_n = 0;

    int eq = -1;
    for (int i = 0; i < count; i++) {
        if (toks[i].type == TOK_EQUAL) {
            if (eq >= 0) {
                expr_set_error(err, i, "multiple '=' in expression");
                return -1;
            }
            eq = i;
        }
    }

    /* No '=': whole expression is the LHS */
    if (eq < 0) {
        *lhs = malloc(count * sizeof(Token));
        if (!*lhs) {
            expr_set_error(err, 0, "out of memory");
            return -1;
        }
        memcpy(*lhs, toks, count * sizeof(Token));
        *lhs_n = count;
        return 0;
    }

    int left_count  = eq;               /* tokens before '=' */
    int right_count = count - eq - 1;   /* tokens after '=', includes end token */

    if (left_count == 0) {
        expr_set_error(err, eq, "missing left side of '='");
        return -1;
    }
    if (right_count <= 1) {             /* only the end token is left */
        expr_set_error(err, eq, "missing right side of '='");
        return -1;
    }

    *lhs = malloc((left_count + 1) * sizeof(Token));   /* +1 for end token */
    *rhs = malloc(right_count * sizeof(Token));
    if (!*lhs || !*rhs) {
        free(*lhs);  *lhs = NULL;
        free(*rhs);  *rhs = NULL;
        expr_set_error(err, 0, "out of memory");
        return -1;
    }

    memcpy(*lhs, toks, left_count * sizeof(Token));
    (*lhs)[left_count] = toks[count - 1];              /* end token */
    *lhs_n = left_count + 1;

    memcpy(*rhs, toks + eq + 1, right_count * sizeof(Token));
    *rhs_n = right_count;

    return 0;
}



static void collect_vars(const Node *node, int *vars, int *count){
    if(node == NULL) return;

    if(node->type == NODE_VAR){
        for (int i = 0; i < *count; i++) {
            if(vars[i] == node->var) return; // var already added
        }
        if(*count < EXPR_VAR_COUNT){
            vars[(*count)++] = node->var;
        }
        return;
    }

    collect_vars(node->a, vars, count);
    collect_vars(node->b, vars, count);
}



int *create_lhs_var_arr(const Node *root_LHS, int *out_count){
    *out_count = 0;

    int *vars = malloc(EXPR_VAR_COUNT * sizeof *vars); 
    if (vars == NULL) return NULL;

    for(int i = 0; i < EXPR_VAR_COUNT; i++){
        vars[i] = -1;
    }

    collect_vars(root_LHS, vars, out_count);
    return vars;
}


int *create_rhs_var_arr(const Node *root_RHS, int *out_count){
    *out_count = 0;

    int *vars = malloc(EXPR_VAR_COUNT * sizeof *vars);
    if (vars == NULL) return NULL;

    collect_vars(root_RHS, vars, out_count);
    return vars;
}


static int has_var(const int *vars, int count, int v){
    for (int i = 0; i < count; i++)
        if (vars[i] == v) return 1;
    return 0;
}

static int has_param(const int *vars, int count){
    return has_var(vars, count, EXPR_VAR_U) ||
           has_var(vars, count, EXPR_VAR_V);
}

static int has_space(const int *vars, int count){
    return has_var(vars, count, EXPR_VAR_X) ||
           has_var(vars, count, EXPR_VAR_Y) ||
           has_var(vars, count, EXPR_VAR_Z);
}

// vars array look like [0,1,-1,-1,-1] -1 is for the var is not present

int classifier(Node *root_LHS, Node *root_RHS){
    int lhs_count = 0, rhs_count = 0;
    int result = EXPR_INVALID;

    int *lhs_vars = create_lhs_var_arr(root_LHS, &lhs_count);
    int *rhs_vars = create_rhs_var_arr(root_RHS, &rhs_count);
    if (lhs_vars == NULL || rhs_vars == NULL) goto done;

    // scalar: no variables anywhere
    if (lhs_count == 0 && rhs_count == 0) {
        result = EXPR_SCAL;
        goto done;
    }

    int lhs_bare_space = root_LHS != NULL
                      && root_LHS->type == NODE_VAR
                      && has_space(lhs_vars, lhs_count);

    // parametric: x = f(u,v)
    if (lhs_bare_space && rhs_count > 0
        && has_param(rhs_vars, rhs_count)
        && !has_space(rhs_vars, rhs_count)) {
        result = EXPR_PARA;
        goto done;
    }

    // parameters anywhere else are invalid
    if (has_param(lhs_vars, lhs_count) || has_param(rhs_vars, rhs_count)) {
        result = EXPR_INVALID;
        goto done;
    }

    // explicit: z = f(x,y), with z absent from the RHS
    if (lhs_bare_space && !has_var(rhs_vars, rhs_count, root_LHS->var)) {
        result = EXPR_EXPLI;
        goto done;
    }

    // spatial variables only, not explicit
    result = EXPR_IMPLI;

done:
    free(lhs_vars);   // free(NULL) is safe
    free(rhs_vars);
    return result;
}
