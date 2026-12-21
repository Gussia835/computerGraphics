#pragma once
#include "Planet.h"
#include <vector>

class Scene {
public:
    std::vector<Planet> planets;

    void init();
};