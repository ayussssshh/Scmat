#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>


#include "expr_internal.h"




static float f_sign(float x){
    return (x > 0) - (x < 0);
}


static float f_fract(float x){
    return x - floorf(x);
}


static float f_mod(float x, float y){
    return x - y * floorf(x / y);
}


static float f_min(float x, float y){
    if(x<y) return x;
    return y;
}


static float f_max(float x, float y){
    if(x>y) return x;
    return y;
}


static const FuncEntry FUNC[] = {
    /* trig */
    {"sin",   1, sinf,   NULL},
    {"cos",   1, cosf,   NULL},
    {"tan",   1, tanf,   NULL},
    {"asin",  1, asinf,  NULL},
    {"acos",  1, acosf,  NULL},
    {"atan",  1, atanf,  NULL},
    {"atan2", 2, NULL,   atan2f},
    /* hyperbolic */
    {"sinh",  1, sinhf,  NULL},
    {"cosh",  1, coshf,  NULL},
    {"tanh",  1, tanhf,  NULL},
    /* exp / log */
    {"exp",   1, expf,   NULL},
    {"ln",    1, logf,   NULL},
    {"log2",  1, log2f,  NULL},
    {"log10", 1, log10f, NULL},
    /* powers / roots */
    {"sqrt",  1, sqrtf,  NULL},
    {"cbrt",  1, cbrtf,  NULL},
    {"pow",   2, NULL,   powf},
    {"hypot", 2, NULL,   hypotf},
    /* sign / rounding */
    {"abs",   1, fabsf,  NULL},
    {"sign",  1, f_sign, NULL},
    {"floor", 1, floorf, NULL},
    {"ceil",  1, ceilf,  NULL},
    {"round", 1, roundf, NULL},
    {"fract", 1, f_fract,NULL},
    /* two-value */
    {"min",   2, NULL,   f_min},
    {"max",   2, NULL,   f_max},
    {"mod",   2, NULL,   f_mod},
};





const FuncEntry *func_find(const char *name){
    for (size_t i = 0; i<sizeof(FUNC)/sizeof(FUNC[0]); i++) {
        if(strcmp(name, FUNC[i].name) == 0) return &FUNC[i];
    }
    fprintf(stderr, "find_func: function not find");
    return NULL;
}



static const ConstEntry CONSTENTS[] = {
    {"PI",        3.14159265358979323846f},
    {"E",         2.71828182845904523536f},
    {"TAU",       6.28318530717958647692f},
    {"PHI",       1.61803398874989484820f},
    {"SQRT2",     1.41421356237309504880f},
    {"SQRT3",     1.73205080756887729352f},
    {"SQRT5",     2.23606797749978969640f},
    {"LN2",       0.69314718055994530942f},
    {"LN10",      2.30258509299404568402f},
    {"LOG2E",     1.44269504088896340736f},
    {"LOG10E",    0.43429448190325182765f},
    {"INV_PI",    0.31830988618379067154f},
    {"TWO_PI",    6.28318530717958647692f},
    {"TWO_SQRTPI",1.12837916709551257390f},
    {"SQRT1_2",   0.70710678118654752440f},
    {"DEG_TO_RAD",0.01745329251994329577f},
    {"RAD_TO_DEG",57.2957795130823208768f},
    {"INF",       INFINITY},
    {"NAN",       NAN},
};

    

bool const_find(const char *name, float *out){
    for(size_t i = 0; i<sizeof(CONSTENTS)/sizeof(CONSTENTS[0]); i++){
        if(strcmp(name, CONSTENTS[i].name) == 0){
            *out = CONSTENTS[i].value;
            return true;
        }
    }
    return false;
}
