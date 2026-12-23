#include "Scene.h"
#include "Sphere.h"
#include "Texture.h"

void Scene::init() {
    planets.clear();
    lights.clear();

    // Sun — Toon lighting model
    Planet sun;
    sun.setup(createSphere(1.5f, 32, 32),
        Texture::createProcedural(256, 30.0f),
        0.0f, 0.0f, 0.2f, 1.0f, 0.5f, true,
        LightingModel::Toon);
    planets.push_back(std::move(sun));

    struct Spec {
        float orbit, speed, size, hShift;
        LightingModel model;
    };

    Spec specs[] = {
        { 3.0f,  0.9f,  0.35f, 20.0f,  LightingModel::Phong     },
        { 4.5f,  0.6f,  0.45f, 60.0f,  LightingModel::Toon      },
        { 6.0f,  0.45f, 0.5f,  200.0f, LightingModel::Phong     },
        { 8.0f,  0.3f,  0.7f,  320.0f, LightingModel::Toon      },
        { 10.0f, 0.2f,  0.9f,  40.0f,  LightingModel::OrenNayar },
    };

    for (auto& sp : specs) {
        Planet p;
        p.setup(createSphere(1.0f, 24, 24),
            Texture::createProcedural(256, sp.hShift),
            sp.orbit, sp.speed, 1.5f, sp.size, 0.75f, false,
            sp.model);
        planets.push_back(std::move(p));
    }

    // ==================== LIGHT SOURCES ====================
    // Light::point(position, color, intensity, constant, linear, quadratic)
    lights.push_back(Light::point(
        Vec3(5.0f, 5.0f, 4.0f),
        Vec3(1.0f, 0.82f, 0.62f),
        3.5f,
        1.0f, 0.14f, 0.07f));

    // Light::directional(direction, color, intensity)
    lights.push_back(Light::directional(
        Vec3(-0.35f, -0.80f, -0.45f),
        Vec3(0.55f, 0.70f, 1.0f),
        0.35f));

    // Light::spot(position, direction, color, intensity, coneAngle,
    //             constant, linear, quadratic)
    lights.push_back(Light::spot(
        Vec3(-6.0f, 6.0f, 6.0f),
        Vec3(6.0f, -6.0f, -6.0f),
        Vec3(1.0f, 0.45f, 0.45f),
        6.0f,
        36.0f,
        1.0f, 0.14f, 0.07f));
}