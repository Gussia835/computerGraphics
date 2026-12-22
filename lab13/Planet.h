#pragma once
#include "Mesh.h"
#include "Texture.h"
#include "Mat4.h"

class Planet {
public:
    const Mesh* mesh = nullptr;
    Texture texture;
    float orbitRadius;
    float orbitSpeed;
    float spinSpeed;
    float size;
    float mix;
    bool isSun;

    Planet();

    void setup(const Mesh* mesh, Texture&& texture,
        float orbitRadius, float orbitSpeed, float spinSpeed,
        float size, float mix, bool isSun);

    Mat4 getModelMatrix(float time) const;
};