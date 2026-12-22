#pragma once
#include "Planet.h"
#include "Mesh.h"
#include <vector>

class Scene {
public:
    Mesh sharedMesh;             // владелец меша (один на всех)
    std::vector<Planet> planets;

    void init();
};