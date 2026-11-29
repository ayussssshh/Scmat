#include <math.h>
#include <stdbool.h>
#include <stdio.h>

#include "mathlib/mat4.h"
#include "mathlib/vec3.h"

#define PI_F 3.14159265358979f
#define EPS  1e-5f

/* local-space square: 4 vertices, 2 triangles (indices never change) */
static const Vector3 LOCAL_VERTS[4] = {
    {-1.0f, -1.0f, 0.0f}, { 1.0f, -1.0f, 0.0f},
    { 1.0f,  1.0f, 0.0f}, {-1.0f,  1.0f, 0.0f},
};
static const unsigned TRI_INDICES[6] = { 0, 1, 2,  0, 2, 3 };

typedef struct {
    const char *name;
    Vector3 scale, rotation, position;
    Vector3 expected[4];
    float   expected_edge;      /* length of edge v0 -> v1 */
} TestCase;

static const TestCase CASES[] = {
    { "translate to (5,0,0)",
      {1,1,1}, {0,0,0}, {5,0,0},
      {{4,-1,0}, {6,-1,0}, {6,1,0}, {4,1,0}}, 2.0f },

    { "scale 2, move to (0,0,3)",
      {2,2,2}, {0,0,0}, {0,0,3},
      {{-2,-2,3}, {2,-2,3}, {2,2,3}, {-2,2,3}}, 4.0f },

    { "rotate z 90 deg, move to (5,0,0)",
      {1,1,1}, {0,0,PI_F/2}, {5,0,0},
      {{6,-1,0}, {6,1,0}, {4,1,0}, {4,-1,0}}, 2.0f },

    { "rotate x 90 deg, at origin",
      {1,1,1}, {PI_F/2,0,0}, {0,0,0},
      {{-1,0,-1}, {1,0,-1}, {1,0,1}, {-1,0,1}}, 2.0f },

    { "scale 2 + rotate z 90 + move to (5,0,0)",
      {2,2,2}, {0,0,PI_F/2}, {5,0,0},
      {{7,-2,0}, {7,2,0}, {3,2,0}, {3,-2,0}}, 4.0f },
};

static bool close_to(float a, float b)
{
    return fabsf(a - b) < EPS;
}

/* local point -> world point: Vector3 -> Vector4 (w = 1) -> matrix -> Vector3 */
static Vector3 transform_point(Matrix4 model, Vector3 v)
{
    Vector4 p = { .x = v.x, .y = v.y, .z = v.z, .w = 1.0f };
    Vector4 q = mat4_mul_vec4(model, p);

    Vector3 out = { .x = q.x, .y = q.y, .z = q.z };
    return out;
}

static bool run_case(const TestCase *tc)
{
    Matrix4 model = mat4_model(tc->position, tc->rotation, tc->scale);
    Vector3 world[4];
    bool ok = true;

    printf("== %s ==\n", tc->name);

    for (int i = 0; i < 4; i++) {
        world[i] = transform_point(model, LOCAL_VERTS[i]);

        bool match = close_to(world[i].x, tc->expected[i].x) &&
                     close_to(world[i].y, tc->expected[i].y) &&
                     close_to(world[i].z, tc->expected[i].z);
        if (!match) ok = false;

        printf("  v%d: (%7.4f, %7.4f, %7.4f)   expected (%g, %g, %g)  %s\n",
               i, world[i].x, world[i].y, world[i].z,
               tc->expected[i].x, tc->expected[i].y, tc->expected[i].z,
               match ? "ok" : "WRONG");
    }

    for (int t = 0; t < 2; t++) {
        unsigned a = TRI_INDICES[t*3 + 0];
        unsigned b = TRI_INDICES[t*3 + 1];
        unsigned c = TRI_INDICES[t*3 + 2];
        printf("  triangle %d (v%u v%u v%u): (%.2f,%.2f,%.2f) (%.2f,%.2f,%.2f) (%.2f,%.2f,%.2f)\n",
               t, a, b, c,
               world[a].x, world[a].y, world[a].z,
               world[b].x, world[b].y, world[b].z,
               world[c].x, world[c].y, world[c].z);
    }

    float edge = vec_length(vec_sub(world[1], world[0]));
    bool edge_ok = close_to(edge, tc->expected_edge);
    if (!edge_ok) ok = false;
    printf("  edge v0-v1 length: %.4f (expected %g)  %s\n",
           edge, tc->expected_edge, edge_ok ? "ok" : "WRONG");

    printf("  => %s\n\n", ok ? "PASS" : "FAIL");
    return ok;
}

int main(void)
{
    int failed = 0;
    size_t count = sizeof CASES / sizeof CASES[0];

    for (size_t i = 0; i < count; i++) {
        if (!run_case(&CASES[i])) failed++;
    }

    printf("%d of %zu cases failed\n", failed, count);
    return failed == 0 ? 0 : 1;
}