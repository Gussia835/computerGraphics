#pragma once
#include "Planet.h"
#include "Light.h"
#include <vector>

class Scene {
public:
    std::vector<Planet> planets;
    std::vector<Light> lights;

    void init();
};
