#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "mathlib/vec3.h"


typedef struct{
    Vector3 *vertices;
    uint32_t vertex_count;
    uint32_t *indices;
    uint32_t indices_count;
} Mesh;



Mesh    *mesh_create(uint32_t vertex_count, uint32_t indices_count);
void     mesh_destroy(Mesh *m);
uint32_t mesh_triangle_count(const Mesh *m);
bool     mesh_bounds(const Mesh *m, Vector3 *min, Vector3 *max);
bool     mesh_set_triangle(Mesh *m, uint32_t tri, uint32_t a, uint32_t b, uint32_t c);
bool     mesh_validate(const Mesh *m);
void     mesh_print(const Mesh *m);
Mesh    *mesh_create_grid(uint32_t cols, uint32_t rows);