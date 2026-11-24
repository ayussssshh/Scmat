#pragma  once


#include <stddef.h>



#define MATRIX4_SIZE 4
#define MATRIX4_ELEMENT_COUNT (MATRIX4_SIZE * MATRIX4_SIZE)

typedef struct { float m[16]; } Matrix4;


typedef struct{
    float x, y, z, w;
} Vector4;


/*
    i is the row index
    j is the column index
*/

typedef struct{
    size_t i, j;
} Index;

