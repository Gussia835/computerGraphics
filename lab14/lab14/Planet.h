#pragma once
#include "Mesh.h"
#include "Texture.h"
#include "Mat4.h"

enum class LightingModel : int {
    Phong = 0,
    Toon = 1,
    OrenNayar = 2
};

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
    LightingModel lightingModel;

    Planet();

    void setup(Mesh&& mesh, Texture&& texture,
        float orbitRadius, float orbitSpeed, float spinSpeed,
        float size, float mix, bool isSun,
        LightingModel lightingModel = LightingModel::Phong);

    Mat4 getModelMatrix(float time) const;
};