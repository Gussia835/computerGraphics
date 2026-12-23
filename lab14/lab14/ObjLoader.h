#pragma once
#include "Mesh.h"
#include <string>

// Загружает 3D-модель из .obj вместе с нормалями (vn) и текстурными координатами (vt).
// Формат вершины: 11 float (pos[3], normal[3], color[3], uv[2]).
Mesh loadObjWithNormals(const std::string& filepath, bool normalizeSize = true);
