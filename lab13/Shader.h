#pragma once
#include <GL/glew.h>
#include <iostream>
#include <vector>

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
};