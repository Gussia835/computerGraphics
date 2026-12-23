#include "Scene.h"
#include "ObjLoader.h"
#include "Texture.h"

void Scene::init() {
    planets.clear();
    meshes.clear();

    // Загружаем каждую уникальную модель в видеопамять ОДИН раз
    meshes.reserve(7);

    meshes.push_back(loadObj("assets/sun.obj"));     // 0: Солнце
    meshes.push_back(loadObj("assets/planet1.obj")); // 1: Планета 1
    meshes.push_back(loadObj("assets/planet2.obj")); // 2: Планета 2
    meshes.push_back(loadObj("assets/planet3.obj")); // 3: Планета 3
    meshes.push_back(loadObj("assets/planet4.obj")); // 4: Планета 4
    meshes.push_back(loadObj("assets/planet5.obj")); // 5: Планета 5
    meshes.push_back(loadObj("assets/planet6.obj")); // 6: Планета 6

    // Солнце (использует модель 0)
    Planet sun;
    sun.setup(&meshes[0],
        Texture::createProcedural(256, 30.0f),
        0.0f, 0.0f, 0.2f, 1.5f, 0.5f, true);
    planets.push_back(std::move(sun));

    // 6 планет вокруг Солнца (каждая со своей моделью, радиусом орбиты, скоростью и размером)
    struct Spec { int meshIdx; float orbit, speed, size, hShift; };
    Spec specs[] = {
        { 1, 3.0f,  0.90f, 0.35f,  20.0f }, // Планета 1
        { 2, 4.5f,  0.65f, 0.45f,  60.0f }, // Планета 2
        { 3, 6.2f,  0.48f, 0.55f, 140.0f }, // Планета 3
        { 4, 8.0f,  0.35f, 0.70f, 210.0f }, // Планета 4
        { 5, 10.0f, 0.25f, 0.85f, 280.0f }, // Планета 5
        { 6, 12.2f, 0.18f, 0.65f, 330.0f }, // Планета 6
    };

    for (auto& sp : specs) {
        Planet p;
        p.setup(&meshes[sp.meshIdx],
            Texture::createProcedural(256, sp.hShift),
            sp.orbit, sp.speed, 1.5f, sp.size, 0.75f, false);
        planets.push_back(std::move(p));
    }
}
