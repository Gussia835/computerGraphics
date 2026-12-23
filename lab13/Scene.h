#pragma once
#include "Planet.h"
#include "Mesh.h"
#include <vector>

class Scene {
public:
    std::vector<Mesh> meshes;    // владелец всех уникальных мешей
    std::vector<Planet> planets;

    void init();
};
