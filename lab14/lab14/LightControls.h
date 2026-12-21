#pragma once
#include "Scene.h"

// Runtime configuration of light sources from the keyboard.
class LightControls {
public:
    static int findLight(const Scene& scene, LightType type);
    static void onKey(Scene& scene, int& selectedLight, int key, int action);
    static void printHelp();
    static void printSelected(const Scene& scene, int selectedLight);
};
