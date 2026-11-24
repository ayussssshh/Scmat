#include "vec3.h"


#include <math.h>



// vec_first + vec_second

Vector3 vec_add(Vector3 vec_first, Vector3 vec_second)
{

    Vector3 vec_result = {
        .x = vec_first.x + vec_second.x,
        .y = vec_first.y + vec_second.y,
        .z = vec_first.z + vec_second.z,
    };

    return vec_result;

}



Vector3 vec_flip(Vector3 vec)
{
    Vector3 vec_result = {
        .x = -vec.x,
        .y = -vec.y,
        .z = -vec.z,
    };

    return vec_result;

}



// vec_first - vec_second

Vector3 vec_sub(Vector3 vec_first, Vector3 vec_second)
{

    Vector3 vec_result = vec_add(vec_first, vec_flip(vec_second));

    return vec_result;

}


Scalar vec_dot(Vector3 vec_first, Vector3 vec_second)
{

    Scalar sca_result = (vec_first.x * vec_second.x) +
                        (vec_first.y * vec_second.y) +
                        (vec_first.z * vec_second.z);

    return sca_result;
}



Vector3 vec_cross(Vector3 vec_first, Vector3 vec_second)
{
    Vector3 cro_result = {
        .x = vec_first.y*vec_second.z - vec_first.z*vec_second.y,
        .y = vec_first.z*vec_second.x - vec_first.x*vec_second.z,
        .z = vec_first.x*vec_second.y - vec_first.y*vec_second.x,
    };

    return cro_result;

}



Scalar vec_length(Vector3 vec)
{

    Scalar len_result = sqrtf(vec.x*vec.x + vec.y*vec.y + vec.z*vec.z);

    return len_result;
}



Vector3 vec_normalize(Vector3 vec)
{
    Scalar len = vec_length(vec);

    if (len < 1e-8f) {
        Vector3 zero = { .x = 0.0f, .y = 0.0f, .z = 0.0f };
        return zero;
    }

    Vector3 nor_result = {
        .x = vec.x / len,
        .y = vec.y / len,
        .z = vec.z / len,
    };

    return nor_result;
}



Vector3 vec_scale(Vector3 vec, Scalar number)
{

    Vector3 scaled_result = {
        .x = vec.x*number,
        .y = vec.y*number,
        .z = vec.z*number,
    };

    return scaled_result;

}