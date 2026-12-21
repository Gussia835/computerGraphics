#include "Scene.h"
#include "Sphere.h"
#include "Texture.h"

void Scene::init() {
    planets.clear();
    lights.clear();

    // Demo objects (taken from lab13). Each object has a texture and a normal per vertex.
    Planet sun;
    sun.setup(createSphere(1.5f, 32, 32),
        Texture::createProcedural(256, 30.0f),
        0.0f, 0.0f, 0.2f, 1.0f, 0.5f, true);
    planets.push_back(std::move(sun));

    struct Spec {
        float orbit, speed, size, hShift;
    };

    Spec specs[] = {
        { 3.0f,  0.9f,  0.35f, 20.0f },
        { 4.5f,  0.6f,  0.45f, 60.0f },
        { 6.0f,  0.45f, 0.5f, 200.0f },
        { 8.0f,  0.3f,  0.7f, 320.0f },
        { 10.0f, 0.2f,  0.9f, 40.0f },
    };

    for (auto& sp : specs) {
        Planet p;
        p.setup(createSphere(1.0f, 24, 24),
            Texture::createProcedural(256, sp.hShift),
            sp.orbit, sp.speed, 1.5f, sp.size, 0.75f, false);
        planets.push_back(std::move(p));
    }

    // ==================== LIGHT SOURCES ====================
    // Parameters can be changed here and at runtime (see console help).
    // Light::point(position, color, intensity, constant, linear, quadratic)
    lights.push_back(Light::point(
        Vec3(5.0f, 5.0f, 4.0f),          // position
        Vec3(1.0f, 0.82f, 0.62f),        // color
        3.5f,                            // intensity
        1.0f, 0.14f, 0.07f));            // attenuation

    // Light::directional(direction, color, intensity)
    // 'direction' is the direction in which the parallel rays travel.
    lights.push_back(Light::directional(
        Vec3(-0.35f, -0.80f, -0.45f),    // direction of rays
        Vec3(0.55f, 0.70f, 1.0f),        // color
        0.35f));                         // intensity

    // Light::spot(position, direction, color, intensity, coneAngle,
    //             constant, linear, quadratic)
    // 'coneAngle' is the full cone apex angle in degrees.
    lights.push_back(Light::spot(
        Vec3(-6.0f, 6.0f, 6.0f),         // position
        Vec3(6.0f, -6.0f, -6.0f),        // cone axis direction (aimed at origin)
        Vec3(1.0f, 0.45f, 0.45f),        // color
        6.0f,                            // intensity
        36.0f,                           // cone width (full angle, degrees)
        1.0f, 0.14f, 0.07f));            // attenuation
}
