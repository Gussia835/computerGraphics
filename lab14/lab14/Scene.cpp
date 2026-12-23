#include "Scene.h"
#include "ObjLoader.h"
#include "Texture.h"

void Scene::init() {
    planets.clear();
    lights.clear();

    // 1. Центральный объект (бюст) с реальной текстурой tex1.jpg
    Planet centerObj;
    centerObj.setup(
        loadObjWithNormals("assets/obj1.obj"),
        Texture::loadFromFile("assets/tex1.jpg", 30.0f),
        0.0f, 0.0f, 0.25f, 1.6f, 1.0f, true,
        LightingModel::Toon
    );
    planets.push_back(std::move(centerObj));

    // 2. Остальные 5 объектов композиции
    struct SceneItem {
        const char* objPath;
        const char* texPath;
        float orbit, orbitSpeed, spinSpeed, size, hueShift;
        LightingModel model;
    };

    SceneItem items[] = {
        { "assets/obj2.obj", "assets/tex2.jpg", 3.2f,  0.65f, 1.2f, 0.65f,  20.0f, LightingModel::Phong     },
        { "assets/obj3.obj", "assets/tex3.jpg", 5.0f,  0.45f, 1.0f, 0.75f, 110.0f, LightingModel::OrenNayar },
        { "assets/obj4.obj", "assets/tex4.jpg", 6.8f,  0.35f, 0.8f, 0.80f, 190.0f, LightingModel::Toon      },
        { "assets/obj5.obj", "assets/tex5.jpg", 8.6f,  0.25f, 1.4f, 0.85f, 260.0f, LightingModel::Phong     },
        { "assets/obj6.obj", "assets/tex6.jpg", 10.5f, 0.18f, 0.9f, 0.95f, 320.0f, LightingModel::OrenNayar },
    };

    for (const auto& item : items) {
        Planet p;
        p.setup(
            loadObjWithNormals(item.objPath),
            Texture::loadFromFile(item.texPath, item.hueShift),
            item.orbit, item.orbitSpeed, item.spinSpeed, item.size, 1.0f, false,
            item.model
        );
        planets.push_back(std::move(p));
    }

    // ==================== ИСТОЧНИКИ СВЕТА ====================
    // 1. Точечный источник (Point) — клавиша 1
    lights.push_back(Light::point(
        Vec3(4.0f, 4.0f, 4.0f),
        Vec3(1.0f, 0.85f, 0.65f),
        4.0f,
        1.0f, 0.14f, 0.07f));

    // 2. Направленный источник (Directional) — клавиша 2
    lights.push_back(Light::directional(
        Vec3(-0.35f, -0.80f, -0.45f),
        Vec3(0.55f, 0.70f, 1.0f),
        0.4f));

    // 3. Прожекторный источник (Spot) — клавиша 3
    lights.push_back(Light::spot(
        Vec3(-6.0f, 6.0f, 6.0f),
        Vec3(6.0f, -6.0f, -6.0f),
        Vec3(1.0f, 0.45f, 0.45f),
        7.0f,
        36.0f,
        1.0f, 0.14f, 0.07f));
}
