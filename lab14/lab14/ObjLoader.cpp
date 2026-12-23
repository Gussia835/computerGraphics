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

struct Vec3f { float x, y, z; };
struct Vec2f { float u, v; };

// Разбирает токен грани вида "v", "v/vt", "v//vn" или "v/vt/vn"
static void parseFaceIndices(const std::string& token, int& vIdx, int& vtIdx, int& vnIdx) {
    vIdx = 0; vtIdx = 0; vnIdx = 0;

    size_t s1 = token.find('/');
    if (s1 == std::string::npos) {
        vIdx = std::stoi(token);
        return;
    }

    vIdx = std::stoi(token.substr(0, s1));

    size_t s2 = token.find('/', s1 + 1);
    if (s2 == std::string::npos) {
        std::string vtStr = token.substr(s1 + 1);
        if (!vtStr.empty()) vtIdx = std::stoi(vtStr);
    }
    else {
        std::string vtStr = token.substr(s1 + 1, s2 - s1 - 1);
        if (!vtStr.empty()) vtIdx = std::stoi(vtStr);

        std::string vnStr = token.substr(s2 + 1);
        if (!vnStr.empty()) vnIdx = std::stoi(vnStr);
    }
}

static Vec3f computeFaceNormal(const Vec3f& a, const Vec3f& b, const Vec3f& c) {
    float ux = b.x - a.x, uy = b.y - a.y, uz = b.z - a.z;
    float vx = c.x - a.x, vy = c.y - a.y, vz = c.z - a.z;
    float nx = uy * vz - uz * vy;
    float ny = uz * vx - ux * vz;
    float nz = ux * vy - uy * vx;
    float len = std::sqrt(nx * nx + ny * ny + nz * nz);
    if (len > 1e-6f) { nx /= len; ny /= len; nz /= len; }
    else { nx = 0.0f; ny = 1.0f; nz = 0.0f; }
    return { nx, ny, nz };
}

Mesh loadObjWithNormals(const std::string& filepath, bool normalizeSize) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "[ObjLoader] Не найден файл: " << filepath << " (подставлена резервная сфера)\n";
        return createSphere(1.0f, 24, 24);
    }

    std::vector<Vec3f> positions;
    std::vector<Vec3f> normals;
    std::vector<Vec2f> texCoords;

    std::vector<float> verts;
    std::vector<unsigned int> indices;

    // Ключ дедупликации: (индекс позиции, индекс UV, индекс нормали)
    std::map<std::tuple<int, int, int>, unsigned int> uniqueVertices;

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;

        std::istringstream iss(line);
        std::string prefix;
        iss >> prefix;

        if (prefix == "v") {
            Vec3f p{};
            if (iss >> p.x >> p.y >> p.z) positions.push_back(p);
        }
        else if (prefix == "vn") {
            Vec3f n{};
            if (iss >> n.x >> n.y >> n.z) {
                float len = std::sqrt(n.x * n.x + n.y * n.y + n.z * n.z);
                if (len > 1e-6f) { n.x /= len; n.y /= len; n.z /= len; }
                normals.push_back(n);
            }
        }
        else if (prefix == "vt") {
            Vec2f uv{};
            if (iss >> uv.u >> uv.v) {
                uv.v = 1.0f - uv.v; // переворот V для OpenGL
                texCoords.push_back(uv);
            }
        }
        else if (prefix == "f") {
            std::vector<std::tuple<int, int, int>> faceVerts;
            std::string token;

            while (iss >> token) {
                int rawV = 0, rawVt = 0, rawVn = 0;
                parseFaceIndices(token, rawV, rawVt, rawVn);

                int vIdx = (rawV > 0) ? (rawV - 1) : ((int)positions.size() + rawV);
                int vtIdx = (rawVt != 0 && !texCoords.empty())
                    ? ((rawVt > 0) ? (rawVt - 1) : ((int)texCoords.size() + rawVt)) : -1;
                int vnIdx = (rawVn != 0 && !normals.empty())
                    ? ((rawVn > 0) ? (rawVn - 1) : ((int)normals.size() + rawVn)) : -1;

                if (vIdx >= 0 && vIdx < (int)positions.size()) {
                    faceVerts.emplace_back(vIdx, vtIdx, vnIdx);
                }
            }

            // Триангуляция многоугольника веером
            for (size_t i = 1; i + 1 < faceVerts.size(); ++i) {
                std::tuple<int, int, int> tri[3] = { faceVerts[0], faceVerts[i], faceVerts[i + 1] };

                // Запасная нормаль грани на случай, если в OBJ нет строк vn
                Vec3f fallbackN = computeFaceNormal(
                    positions[std::get<0>(tri[0])],
                    positions[std::get<0>(tri[1])],
                    positions[std::get<0>(tri[2])]
                );

                for (int k = 0; k < 3; ++k) {
                    auto key = tri[k];
                    auto it = uniqueVertices.find(key);
                    if (it != uniqueVertices.end()) {
                        indices.push_back(it->second);
                    }
                    else {
                        unsigned int newIndex = (unsigned int)(verts.size() / 11);
                        Vec3f pos = positions[std::get<0>(key)];

                        // Нормаль из файла vn или вычисленная нормаль грани
                        Vec3f norm = fallbackN;
                        int vnId = std::get<2>(key);
                        if (vnId >= 0 && vnId < (int)normals.size()) {
                            norm = normals[vnId];
                        }

                        // UV из файла vt или сферическая генерация
                        float u = 0.0f, v = 0.0f;
                        int vtId = std::get<1>(key);
                        if (vtId >= 0 && vtId < (int)texCoords.size()) {
                            u = texCoords[vtId].u;
                            v = texCoords[vtId].v;
                        }
                        else if (texCoords.empty() || (std::abs(u) < 1e-4f && std::abs(v) < 1e-4f)) {
                            float len = std::sqrt(pos.x * pos.x + pos.y * pos.y + pos.z * pos.z);
                            if (len > 1e-5f) {
                                u = 0.5f + std::atan2(pos.z, pos.x) / (2.0f * 3.14159265f);
                                v = 0.5f - std::asin(std::max(-1.0f, std::min(1.0f, pos.y / len))) / 3.14159265f;
                            }
                        }
                        else {
                            float len = std::sqrt(pos.x * pos.x + pos.y * pos.y + pos.z * pos.z);
                            if (len > 1e-5f) {
                                u = 0.5f + std::atan2(pos.z, pos.x) / (2.0f * 3.14159265f);
                                v = 0.5f - std::asin(std::max(-1.0f, std::min(1.0f, pos.y / len))) / 3.14159265f;
                            }
                        }

                        // Строго 11 float на вершину (как в Mesh.h):
                        // 0..2: pos, 3..5: normal, 6..8: color, 9..10: uv
                        verts.push_back(pos.x);
                        verts.push_back(pos.y);
                        verts.push_back(pos.z);

                        verts.push_back(norm.x);
                        verts.push_back(norm.y);
                        verts.push_back(norm.z);

                        verts.push_back(1.0f);
                        verts.push_back(1.0f);
                        verts.push_back(1.0f);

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
        return createSphere(1.0f, 24, 24);
    }

    // Нормализация размера и центрирование модели в (0, 0, 0)
    if (normalizeSize) {
        float minX = 1e9f, minY = 1e9f, minZ = 1e9f;
        float maxX = -1e9f, maxY = -1e9f, maxZ = -1e9f;

        for (size_t i = 0; i < verts.size(); i += 11) {
            minX = std::min(minX, verts[i]);     maxX = std::max(maxX, verts[i]);
            minY = std::min(minY, verts[i + 1]); maxY = std::max(maxY, verts[i + 1]);
            minZ = std::min(minZ, verts[i + 2]); maxZ = std::max(maxZ, verts[i + 2]);
        }

        float cx = (minX + maxX) * 0.5f;
        float cy = (minY + maxY) * 0.5f;
        float cz = (minZ + maxZ) * 0.5f;

        float maxExtent = std::max({ maxX - minX, maxY - minY, maxZ - minZ });
        float scaleFactor = (maxExtent > 1e-6f) ? (2.0f / maxExtent) : 1.0f;

        for (size_t i = 0; i < verts.size(); i += 11) {
            verts[i] = (verts[i] - cx) * scaleFactor;
            verts[i + 1] = (verts[i + 1] - cy) * scaleFactor;
            verts[i + 2] = (verts[i + 2] - cz) * scaleFactor;
        }
    }

    std::cout << "[ObjLoader] Loaded '" << filepath << "': verts=" << (verts.size() / 11)
        << ", tris=" << (indices.size() / 3)
        << ", file_normals=" << normals.size() << "\n";

    Mesh mesh;
    mesh.setup(verts, indices);
    return mesh;
}
