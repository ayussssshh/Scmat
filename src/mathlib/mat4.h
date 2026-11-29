#pragma  once

#include "vec3.h"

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



Matrix4 mat4_identity(void);
Matrix4 mat4_mul(Matrix4 a, Matrix4 b);
Vector4 mat4_mul_vec4(Matrix4 mat, Vector4 vec);
Matrix4 mat4_translate(float tx, float ty, float tz);
Matrix4 mat4_scale(float sx, float sy, float sz);
Matrix4 mat4_rotate(float x_angle, float y_angle, float z_angle);
Matrix4 mat4_model(Vector3 position, Vector3 rotation, Vector3 scale);