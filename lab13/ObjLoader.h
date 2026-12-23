#pragma once
#include "Mesh.h"
#include <string>

// Загружает 3D-модель из файла Wavefront OBJ.
// Параметр normalizeSize = true автоматически центрирует модель и подгоняет её размер под радиус 1.0,
// чтобы она корректно вписывалась в орбиты солнечной системы.
Mesh loadObj(const std::string& filepath, bool normalizeSize = true);