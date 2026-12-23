#include "ObjLoader.h"
#include "Sphere.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <map>
#include <tuple>

struct Vec3 { float x, y, z; };
struct Vec2 { float u, v; };

// Разбирает элемент грани формата "v", "v/vt", "v//vn" или "v/vt/vn"
static void parseFaceToken(const std::string& token, int& vIdx, int& vtIdx) {
    vIdx = 0;
    vtIdx = 0;

    size_t firstSlash = token.find('/');
    if (firstSlash == std::string::npos) {
        vIdx = std::stoi(token);
        return;
    }

    vIdx = std::stoi(token.substr(0, firstSlash));

    size_t secondSlash = token.find('/', firstSlash + 1);
    if (secondSlash == std::string::npos) {
        std::string vtStr = token.substr(firstSlash + 1);
        if (!vtStr.empty()) vtIdx = std::stoi(vtStr);
    }
    else {
        std::string vtStr = token.substr(firstSlash + 1, secondSlash - firstSlash - 1);
        if (!vtStr.empty()) vtIdx = std::stoi(vtStr);
    }
}

Mesh loadObj(const std::string& filepath, bool normalizeSize) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "[ObjLoader] Не удалось открыть файл: " << filepath
            << ". Используется резервная сфера.\n";
        return createSphere(1.0f, 16, 16);
    }

    std::vector<Vec3> positions;
    std::vector<Vec2> texCoords;

    std::vector<float> verts;
    std::vector<unsigned int> indices;

    // Словарь для дедупликации одинаковых пар (индекс вершины, индекс UV) в EBO
    std::map<std::pair<int, int>, unsigned int> uniqueVertices;

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;

        std::istringstream iss(line);
        std::string prefix;
        iss >> prefix;

        if (prefix == "v") {
            Vec3 p{};
            if (iss >> p.x >> p.y >> p.z) {
                positions.push_back(p);
            }
        }
        else if (prefix == "vt") {
            Vec2 uv{};
            if (iss >> uv.u >> uv.v) {
                // В OpenGL ось V текстуры направлена снизу вверх, а в OBJ часто сверху вниз
                uv.v = 1.0f - uv.v;
                texCoords.push_back(uv);
            }
        }
        else if (prefix == "f") {
            std::vector<std::pair<int, int>> faceVerts;
            std::string token;

            while (iss >> token) {
                int rawV = 0, rawVt = 0;
                parseFaceToken(token, rawV, rawVt);

                // Переводим 1-based индексы OBJ (и отрицательные индексы) в 0-based
                int vIdx = (rawV > 0) ? (rawV - 1) : ((int)positions.size() + rawV);
                int vtIdx = -1;
                if (rawVt != 0 && !texCoords.empty()) {
                    vtIdx = (rawVt > 0) ? (rawVt - 1) : ((int)texCoords.size() + rawVt);
                }

                if (vIdx >= 0 && vIdx < (int)positions.size()) {
                    faceVerts.push_back({ vIdx, vtIdx });
                }
            }

            // Триангуляция полигона веером: (0, 1, 2), (0, 2, 3), ...
            for (size_t i = 1; i + 1 < faceVerts.size(); ++i) {
                std::pair<int, int> tri[3] = { faceVerts[0], faceVerts[i], faceVerts[i + 1] };

                for (int k = 0; k < 3; ++k) {
                    auto key = tri[k];
                    auto it = uniqueVertices.find(key);
                    if (it != uniqueVertices.end()) {
                        indices.push_back(it->second);
                    }
                    else {
                        unsigned int newIndex = (unsigned int)(verts.size() / 8);
                        Vec3 pos = positions[key.first];

                        float u = 0.0f, v = 0.0f;
                        if (key.second >= 0 && key.second < (int)texCoords.size()) {
                            u = texCoords[key.second].u;
                            v = texCoords[key.second].v;
                        }
                        else {
                            // Если в OBJ нет vt, генерируем сферические UV автоматически
                            float len = std::sqrt(pos.x * pos.x + pos.y * pos.y + pos.z * pos.z);
                            if (len > 1e-5f) {
                                u = 0.5f + std::atan2(pos.z, pos.x) / (2.0f * 3.14159265f);
                                v = 0.5f - std::asin(std::max(-1.0f, std::min(1.0f, pos.y / len))) / 3.14159265f;
                            }
                        }

                        // Формат вершины проекта (8 float): X, Y, Z, R, G, B, U, V
                        verts.push_back(pos.x);
                        verts.push_back(pos.y);
                        verts.push_back(pos.z);
                        verts.push_back(1.0f); // R
                        verts.push_back(1.0f); // G
                        verts.push_back(1.0f); // B
                        verts.push_back(u);
                        verts.push_back(v);

                        uniqueVertices[key] = newIndex;
                        indices.push_back(newIndex);
                    }
                }
            }
        }
    }

    if (verts.empty() || indices.empty()) {
        std::cerr << "[ObjLoader] Файл пуст или не содержит полигонов: " << filepath << "\n";
        return createSphere(1.0f, 16, 16);
    }

    // Центрируем и масштабируем модель до радиуса ~1.0, чтобы планеты не вылетали за экран
    if (normalizeSize) {
        float minX = 1e9f, minY = 1e9f, minZ = 1e9f;
        float maxX = -1e9f, maxY = -1e9f, maxZ = -1e9f;

        for (size_t i = 0; i < verts.size(); i += 8) {
            minX = std::min(minX, verts[i]);     maxX = std::max(maxX, verts[i]);
            minY = std::min(minY, verts[i + 1]); maxY = std::max(maxY, verts[i + 1]);
            minZ = std::min(minZ, verts[i + 2]); maxZ = std::max(maxZ, verts[i + 2]);
        }

        float cx = (minX + maxX) * 0.5f;
        float cy = (minY + maxY) * 0.5f;
        float cz = (minZ + maxZ) * 0.5f;

        float maxExtent = std::max({ maxX - minX, maxY - minY, maxZ - minZ });
        float scaleFactor = (maxExtent > 1e-6f) ? (2.0f / maxExtent) : 1.0f;

        for (size_t i = 0; i < verts.size(); i += 8) {
            verts[i] = (verts[i] - cx) * scaleFactor;
            verts[i + 1] = (verts[i + 1] - cy) * scaleFactor;
            verts[i + 2] = (verts[i + 2] - cz) * scaleFactor;
        }
    }

    std::cout << "[ObjLoader] Загружен '" << filepath << "': вершин = "
        << (verts.size() / 8) << ", треугольников = " << (indices.size() / 3) << "\n";

    Mesh mesh;
    mesh.setup(verts, indices);
    return mesh;
}
