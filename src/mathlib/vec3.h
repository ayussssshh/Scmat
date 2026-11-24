#pragma once



/*
    x is x*î
    y is y*ĵ
    z is z*k̂
*/ 

typedef struct{
    float x , y, z;
} Vector3;


typedef float Scalar ;



Vector3 vec_add(Vector3 vec_first, Vector3 vec_second);
Vector3 vec_flip(Vector3 vec);
Vector3 vec_sub(Vector3 vec_first, Vector3 vec_second);
Scalar vec_dot(Vector3 vec_first, Vector3 vec_second);
Vector3 vec_cross(Vector3 vec_first, Vector3 vec_second);
Scalar vec_length(Vector3 vec);
Vector3 vec_normalize(Vector3 vec);
Vector3 vec_scale(Vector3 vec, Scalar number);