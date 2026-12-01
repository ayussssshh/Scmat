#include "mat4.h"
#include "vec3.h"
#include <stddef.h>
#include <math.h>



Matrix4 mat4_identity(void)
{
    Matrix4 mat_identity = {0}; 

    mat_identity.m[0] = 1.0f;
    mat_identity.m[1*MATRIX4_SIZE + 1] = 1.0f;
    mat_identity.m[2*MATRIX4_SIZE + 2] = 1.0f;
    mat_identity.m[3*MATRIX4_SIZE + 3] = 1.0f;

    return mat_identity;
}




Matrix4 mat4_mul(Matrix4 a, Matrix4 b)
{
    Matrix4 result = {0};

    for (size_t i = 0; i < MATRIX4_SIZE; i++) {
    
        for (size_t j = 0; j < MATRIX4_SIZE; j++) {
        
            float sum = 0.0f;

            for (size_t k = 0; k < MATRIX4_SIZE; k++) {
                sum += a.m[i*MATRIX4_SIZE + k] * b.m[k*MATRIX4_SIZE + j];
            }

            result.m[i*MATRIX4_SIZE + j] = sum;

        }

    }

    return result;
}




Vector4 mat4_mul_vec4(Matrix4 mat, Vector4 vec)
{
    Vector4 result;

    result.x = mat.m[0]*vec.x +
               mat.m[1]*vec.y +
               mat.m[2]*vec.z +
               mat.m[3]*vec.w;
               
    result.y = mat.m[4]*vec.x +
               mat.m[5]*vec.y +
               mat.m[6]*vec.z +
               mat.m[7]*vec.w;
    
    result.z = mat.m[8]*vec.x +
               mat.m[9]*vec.y +
               mat.m[10]*vec.z +
               mat.m[11]*vec.w;

    result.w = mat.m[12]*vec.x +
               mat.m[13]*vec.y +
               mat.m[14]*vec.z +
               mat.m[15]*vec.w;

    return result;
}




Matrix4 mat4_translate(float tx, float ty, float tz){

    Matrix4 identity = mat4_identity();

    identity.m[3] = tx;
    identity.m[7] = ty;
    identity.m[11] = tz;

    return  identity;

}


Matrix4 mat4_scale(float sx, float sy, float sz){

    Matrix4 identity = mat4_identity();

    identity.m[0] = sx;
    identity.m[5] = sy;
    identity.m[10] = sz;

    return identity;

}


Matrix4 mat4_rotate(float x_angle, float y_angle, float z_angle){

    Matrix4 rotate_x = mat4_identity();
    rotate_x.m[5] = cosf(x_angle);
    rotate_x.m[6] = -sinf(x_angle);
    rotate_x.m[9] = sinf(x_angle);
    rotate_x.m[10] = cosf(x_angle);

    Matrix4 rotate_y = mat4_identity();
    rotate_y.m[0] = cosf(y_angle);
    rotate_y.m[2] = sinf(y_angle);
    rotate_y.m[8] = -sinf(y_angle);
    rotate_y.m[10] = cosf(y_angle);

    Matrix4 rotate_z = mat4_identity();
    rotate_z.m[0] = cosf(z_angle);
    rotate_z.m[1] = -sinf(z_angle);
    rotate_z.m[4] = sinf(z_angle);
    rotate_z.m[5] = cosf(z_angle);

    Matrix4 final_matrix = mat4_mul(mat4_mul(rotate_z, rotate_y), rotate_x);

    return final_matrix;

}


Matrix4 mat4_model(Vector3 position, Vector3 rotation, Vector3 scale){

    Matrix4 translate = mat4_translate(position.x, position.y, position.z);
    Matrix4 rotate = mat4_rotate(rotation.x, rotation.y, rotation.z);
    Matrix4 scaled = mat4_scale(scale.x, scale.y, scale.z);

    return mat4_mul(mat4_mul(translate, rotate), scaled);

}




Matrix4 mat4_look_at(Vector3 eye, Vector3 target, Vector3 up){

    Vector3 Direction = vec_normalize(vec_sub(eye, target));
    Vector3 right = vec_normalize(vec_cross(up, Direction));
    Vector3 true_Up = vec_cross(Direction, right);

    Matrix4 a = mat4_identity();
    a.m[0] = right.x;
    a.m[1] = right.y;
    a.m[2] = right.z;
    a.m[4] = true_Up.x;
    a.m[5] = true_Up.y;
    a.m[6] = true_Up.z;
    a.m[8] = Direction.x;
    a.m[9] = Direction.y;
    a.m[10] = Direction.z;

    Matrix4 b = mat4_identity();
    b.m[3] = -eye.x;
    b.m[7] = -eye.y;
    b.m[11] = -eye.z;

    return mat4_mul(a, b);

}



// write the prespective matrix 