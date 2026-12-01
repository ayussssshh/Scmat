#include "mesh.h"
#include "mathlib/vec3.h"
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

Mesh *mesh_create(uint32_t vertex_count, uint32_t indices_count)
{
    if (vertex_count == 0 || indices_count == 0) {
        fprintf(stderr, "mesh_create: counts must be non-zero\n");
        return NULL;
    }
    if (indices_count % 3 != 0) {
        fprintf(stderr, "mesh_create: indices_count must be a multiple of 3\n");
        return NULL;
    }
    if ((size_t)vertex_count > SIZE_MAX / sizeof(Vector3) ||
        (size_t)indices_count > SIZE_MAX / sizeof(uint32_t)) {
        fprintf(stderr, "mesh_create: size overflow\n");
        return NULL;
    }

    Mesh *m = calloc(1, sizeof(Mesh));      /* pointers start NULL */
    if (!m) {
        fprintf(stderr, "mesh_create: out of memory\n");
        return NULL;
    }

    m->vertices = calloc(vertex_count, sizeof(Vector3));
    m->indices  = calloc(indices_count, sizeof(uint32_t));
    if (!m->vertices || !m->indices) {
        fprintf(stderr, "mesh_create: out of memory\n");
        mesh_destroy(m);                    /* frees whatever was built */
        return NULL;
    }

    m->vertex_count  = vertex_count;
    m->indices_count = indices_count;
    return m;
}

void mesh_destroy(Mesh *m)
{
    if (!m) return;
    free(m->indices);
    free(m->vertices);
    free(m);
}

uint32_t mesh_triangle_count(const Mesh *m)
{
    return m ? m->indices_count / 3 : 0;
}

bool mesh_bounds(const Mesh *m, Vector3 *min, Vector3 *max)
{
    if (!m || m->vertex_count == 0 || !min || !max) return false;

    *min = *max = m->vertices[0];
    for (uint32_t i = 1; i < m->vertex_count; i++) {
        Vector3 v = m->vertices[i];
        if (v.x < min->x) min->x = v.x;
        if (v.y < min->y) min->y = v.y;
        if (v.z < min->z) min->z = v.z;
        if (v.x > max->x) max->x = v.x;
        if (v.y > max->y) max->y = v.y;
        if (v.z > max->z) max->z = v.z;
    }
    return true;
}

bool mesh_set_triangle(Mesh *m, uint32_t tri,
                       uint32_t a, uint32_t b, uint32_t c)
{
    if (!m || tri >= mesh_triangle_count(m)) {
        fprintf(stderr, "mesh_set_triangle: bad triangle %u\n", tri);
        return false;
    }
    if (a >= m->vertex_count || b >= m->vertex_count || c >= m->vertex_count) {
        fprintf(stderr, "mesh_set_triangle: index out of range\n");
        return false;
    }
    m->indices[tri * 3 + 0] = a;
    m->indices[tri * 3 + 1] = b;
    m->indices[tri * 3 + 2] = c;
    return true;
}

bool mesh_validate(const Mesh *m)
{
    if (!m || !m->vertices || !m->indices) {
        fprintf(stderr, "mesh_validate: null mesh or arrays\n");
        return false;
    }
    if (m->vertex_count == 0 || m->indices_count == 0 || m->indices_count % 3 != 0) {
        fprintf(stderr, "mesh_validate: bad counts\n");
        return false;
    }
    for (uint32_t i = 0; i < m->indices_count; i++) {
        if (m->indices[i] >= m->vertex_count) {
            fprintf(stderr, "mesh_validate: indices[%u] = %u >= vertex_count %u\n",
                    i, m->indices[i], m->vertex_count);
            return false;
        }
    }
    return true;
}

void mesh_print(const Mesh *m)
{
    if (!m) { printf("mesh: NULL\n"); return; }

    printf("mesh: %u vertices, %u triangles\n",
           m->vertex_count, mesh_triangle_count(m));
    for (uint32_t i = 0; i < m->vertex_count; i++)
        printf("  v%-3u (%g, %g, %g)\n", i,
               m->vertices[i].x, m->vertices[i].y, m->vertices[i].z);
    for (uint32_t t = 0; t < mesh_triangle_count(m); t++)
        printf("  t%-3u %u %u %u\n", t,
               m->indices[t*3], m->indices[t*3+1], m->indices[t*3+2]);
}

Mesh *mesh_create_grid(uint32_t cols, uint32_t rows)
{
    if (cols < 2 || rows < 2) {
        fprintf(stderr, "mesh_create_grid: need at least 2x2 vertices\n");
        return NULL;
    }
    uint64_t verts = (uint64_t)cols * rows;
    uint64_t idx   = (uint64_t)(cols - 1) * (rows - 1) * 6;
    if (verts > UINT32_MAX || idx > UINT32_MAX) {
        fprintf(stderr, "mesh_create_grid: grid too large\n");
        return NULL;
    }

    Mesh *m = mesh_create((uint32_t)verts, (uint32_t)idx);
    if (!m) return NULL;

    uint32_t t = 0;
    for (uint32_t r = 0; r + 1 < rows; r++) {
        for (uint32_t c = 0; c + 1 < cols; c++) {
            uint32_t a = r * cols + c;
            uint32_t b = a + 1;
            uint32_t d = a + cols;
            uint32_t e = d + 1;
            mesh_set_triangle(m, t++, a, b, e);
            mesh_set_triangle(m, t++, a, e, d);
        }
    }
    return m;
}