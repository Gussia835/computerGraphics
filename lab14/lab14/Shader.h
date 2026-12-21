#pragma once
#include <GL/glew.h>
#include <iostream>
#include <vector>
#include "Vec3.h"

class Shader {
public:
    GLuint id;

    Shader();
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    void compile(const char* vertexSource, const char* fragmentSource);
    void use() const;
    void setMat4(const char* name, const float* value) const;
    void setInt(const char* name, int value) const;
    void setFloat(const char* name, float value) const;
    void setVec3(const char* name, const Vec3& value) const;
    void setIntArray(const char* name, const int* values, int count) const;
    void setFloatArray(const char* name, const float* values, int count) const;
    void setVec3Array(const char* name, const float* values, int count) const;
};
