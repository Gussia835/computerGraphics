#include "Sphere.h"
#include <cmath>

static const float PI_SPHERE = 3.14159265359f;

Mesh createSphere(float radius, int stacks, int slices) {
    std::vector<float> verts;
    std::vector<unsigned int> indices;

    for (int i = 0; i <= stacks; ++i) {
        float phi = PI_SPHERE * (float)i / (float)stacks;
        float sinPhi = sinf(phi);
        float cosPhi = cosf(phi);

        for (int j = 0; j <= slices; ++j) {
            float theta = 2.0f * PI_SPHERE * (float)j / (float)slices;
            float nx = sinPhi * cosf(theta);
            float ny = cosPhi;
            float nz = sinPhi * sinf(theta);

            float x = radius * nx;
            float y = radius * ny;
            float z = radius * nz;

            float u = (float)j / (float)slices;
            float v = (float)i / (float)stacks;

            // position
            verts.push_back(x);
            verts.push_back(y);
            verts.push_back(z);

            // normal (outward for a sphere)
            verts.push_back(nx);
            verts.push_back(ny);
            verts.push_back(nz);

            // base color
            verts.push_back(1.0f);
            verts.push_back(1.0f);
            verts.push_back(1.0f);

            // texture coordinates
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
