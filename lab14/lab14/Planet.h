#pragma once
#include "Mesh.h"
#include "Texture.h"
#include "Mat4.h"

class Planet {
public:
    Mesh mesh;
    Texture texture;
    float orbitRadius;
    float orbitSpeed;
    float spinSpeed;
    float size;
    float mix;
    bool isSun;

    Planet();

    void setup(Mesh&& mesh, Texture&& texture,
        float orbitRadius, float orbitSpeed, float spinSpeed,
        float size, float mix, bool isSun);

    Mat4 getModelMatrix(float time) const;
};
