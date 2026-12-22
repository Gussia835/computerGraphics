#include "Scene.h"
#include "Sphere.h"
#include "Texture.h"

void Scene::init() {
    planets.clear();

    // ОДИН раз создаём/загружаем меш.
    // Когда товарищ принесёт loadObj — заменит эту строку на:
    //   sharedMesh = loadObj("assets/planet.obj");
    sharedMesh = createSphere(1.0f, 24, 24);

    // Солнце
    Planet sun;
    sun.setup(&sharedMesh,
        Texture::createProcedural(256, 30.0f),
        0.0f, 0.0f, 0.2f, 1.5f, 0.5f, true);
    planets.push_back(std::move(sun));

    struct Spec { float orbit, speed, size, hShift; };
    Spec specs[] = {
        { 3.0f,  0.9f,  0.35f, 20.0f },
        { 4.5f,  0.6f,  0.45f, 60.0f },
        { 6.0f,  0.45f, 0.5f,  200.0f },
        { 8.0f,  0.3f,  0.7f,  320.0f },
        { 10.0f, 0.2f,  0.9f,  40.0f },
    };

    for (auto& sp : specs) {
        Planet p;
        p.setup(&sharedMesh,
            Texture::createProcedural(256, sp.hShift),
            sp.orbit, sp.speed, 1.5f, sp.size, 0.75f, false);
        planets.push_back(std::move(p));
    }
}