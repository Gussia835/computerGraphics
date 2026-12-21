#include "LightControls.h"
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>
#include <iostream>

namespace {
    const float POSITION_STEP = 0.25f;
    const float DIRECTION_STEP = 5.0f;
    const float INTENSITY_STEP = 0.25f;
    const float CONE_STEP = 2.0f;

    void printVec3(const char* label, const Vec3& v) {
        std::cout << label << "=(" << v.x << ", " << v.y << ", " << v.z << ")";
    }
}

int LightControls::findLight(const Scene& scene, LightType type) {
    for (int i = 0; i < (int)scene.lights.size(); ++i) {
        if (scene.lights[i].type == type) return i;
    }
    return -1;
}

void LightControls::printHelp() {
    std::cout << "=== Lab 14: light source controls ===\n"
        "  1 / 2 / 3      - select Point / Directional / Spot light\n"
        "  Arrow keys     - move point/spot light in X and Z\n"
        "  PageUp/PageDn  - move point/spot light in Y\n"
        "  Q / E          - rotate direction left/right (directional/spot)\n"
        "  R / F          - raise/lower direction (directional/spot)\n"
        "  + / -          - change selected light intensity\n"
        "  [ / ]          - decrease/increase spot cone width\n"
        "  H              - show help and current light parameters\n"
        "  Camera: mouse + WASD + Space/LeftShift + mouse wheel, Esc - exit\n"
        "=====================================\n";
}

void LightControls::printSelected(const Scene& scene, int selectedLight) {
    if (selectedLight < 0 || selectedLight >= (int)scene.lights.size()) {
        std::cout << "No light selected.\n";
        return;
    }

    const Light& l = scene.lights[selectedLight];
    std::cout << "[" << selectedLight << ": " << l.typeName() << "] ";

    if (l.type != LightType::Directional) {
        printVec3("position", l.position);
        std::cout << " ";
    }
    if (l.type != LightType::Point) {
        printVec3("direction", l.direction);
        std::cout << " ";
    }

    std::cout << "color=(" << l.color.x << ", " << l.color.y << ", " << l.color.z << ") "
        << "intensity=" << l.intensity;

    if (l.type == LightType::Spot) {
        std::cout << " cone=" << l.coneAngle << " deg";
    }
    std::cout << "\n";
}

void LightControls::onKey(Scene& scene, int& selectedLight, int key, int action) {
    if (action != GLFW_PRESS) return;
    if (scene.lights.empty()) return;

    if (key == GLFW_KEY_1 || key == GLFW_KEY_2 || key == GLFW_KEY_3) {
        LightType type = (key == GLFW_KEY_1) ? LightType::Point
            : (key == GLFW_KEY_2) ? LightType::Directional
            : LightType::Spot;
        int index = findLight(scene, type);
        if (index < 0) {
            std::cout << "No " << (key == GLFW_KEY_1 ? "point" : key == GLFW_KEY_2 ? "directional" : "spot")
                << " light in the scene.\n";
        } else {
            selectedLight = index;
            std::cout << "Selected: ";
            printSelected(scene, selectedLight);
        }
        return;
    }

    if (key == GLFW_KEY_H) {
        printHelp();
        printSelected(scene, selectedLight);
        return;
    }

    if (selectedLight < 0 || selectedLight >= (int)scene.lights.size()) return;
    Light& light = scene.lights[selectedLight];
    bool changed = false;

    // Position (point and spot only; directional has no position).
    if (key == GLFW_KEY_LEFT || key == GLFW_KEY_RIGHT ||
        key == GLFW_KEY_UP || key == GLFW_KEY_DOWN ||
        key == GLFW_KEY_PAGE_UP || key == GLFW_KEY_PAGE_DOWN) {
        if (light.type == LightType::Directional) {
            std::cout << "Directional light has no position.\n";
            return;
        }

        if (key == GLFW_KEY_LEFT) light.position.x -= POSITION_STEP;
        if (key == GLFW_KEY_RIGHT) light.position.x += POSITION_STEP;
        if (key == GLFW_KEY_DOWN) light.position.z -= POSITION_STEP;
        if (key == GLFW_KEY_UP) light.position.z += POSITION_STEP;
        if (key == GLFW_KEY_PAGE_DOWN) light.position.y -= POSITION_STEP;
        if (key == GLFW_KEY_PAGE_UP) light.position.y += POSITION_STEP;
        changed = true;
    }

    // Direction (directional and spot only; point shines in all directions).
    if (key == GLFW_KEY_Q || key == GLFW_KEY_E || key == GLFW_KEY_R || key == GLFW_KEY_F) {
        if (light.type == LightType::Point) {
            std::cout << "Point light shines in all directions (no direction parameter).\n";
            return;
        }

        float yaw = 0.0f, pitch = 0.0f;
        if (key == GLFW_KEY_Q) yaw = -DIRECTION_STEP;
        if (key == GLFW_KEY_E) yaw = DIRECTION_STEP;
        if (key == GLFW_KEY_R) pitch = DIRECTION_STEP;
        if (key == GLFW_KEY_F) pitch = -DIRECTION_STEP;
        light.rotateDirection(yaw, pitch);
        changed = true;
    }

    // Intensity (all types).
    if (key == GLFW_KEY_EQUAL || key == GLFW_KEY_KP_ADD) {
        light.intensity = std::min(light.intensity + INTENSITY_STEP, 100.0f);
        changed = true;
    }
    if (key == GLFW_KEY_MINUS || key == GLFW_KEY_KP_SUBTRACT) {
        light.intensity = std::max(light.intensity - INTENSITY_STEP, 0.0f);
        changed = true;
    }

    // Cone width (spot only).
    if (key == GLFW_KEY_LEFT_BRACKET || key == GLFW_KEY_RIGHT_BRACKET) {
        if (light.type != LightType::Spot) {
            std::cout << "Cone width is used only by a spot light.\n";
            return;
        }

        float delta = (key == GLFW_KEY_RIGHT_BRACKET) ? CONE_STEP : -CONE_STEP;
        light.coneAngle = std::clamp(light.coneAngle + delta, 1.0f, 179.0f);
        changed = true;
    }

    if (changed) {
        printSelected(scene, selectedLight);
    }
}
