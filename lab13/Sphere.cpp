#include "Sphere.h"
#include <cmath>

static const float PI_SPHERE = 3.14159265359f;

Mesh createSphere(float radius, int stacks, int slices) {
    std::vector<float> verts;
    std::vector<unsigned int> indices;

    for (int i = 0; i <= stacks; ++i) {
        float phi = PI_SPHERE * (float)i / (float)stacks;
        for (int j = 0; j <= slices; ++j) {
            float theta = 2.0f * PI_SPHERE * (float)j / (float)slices;
            float x = radius * sinf(phi) * cosf(theta);
            float y = radius * cosf(phi);
            float z = radius * sinf(phi) * sinf(theta);
            float u = (float)j / (float)slices;
            float v = (float)i / (float)stacks;
            verts.push_back(x);
            verts.push_back(y);
            verts.push_back(z);
            verts.push_back(1.0f);
            verts.push_back(1.0f);
            verts.push_back(1.0f);
            verts.push_back(u);
            verts.push_back(v);
        }
    }

    for (int i = 0; i < stacks; ++i) {
        for (int j = 0; j < slices; ++j) {
            int a = i * (slices + 1) + j;
            int b = a + slices + 1;
            indices.push_back((unsigned int)a);
            indices.push_back((unsigned int)b);
            indices.push_back((unsigned int)(a + 1));
            indices.push_back((unsigned int)b);
            indices.push_back((unsigned int)(b + 1));
            indices.push_back((unsigned int)(a + 1));
        }
    }

    Mesh mesh;
    mesh.setup(verts, indices);
    return mesh;
}