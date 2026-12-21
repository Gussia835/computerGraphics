#pragma once
#include <GL/glew.h>
#include <vector>

struct Mesh {
    GLuint VAO;
    GLuint VBO;
    GLuint EBO;
    int indexCount;
    bool indexed;

    Mesh();
    ~Mesh();

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;

    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    void setup(const std::vector<float>& vertices, const std::vector<unsigned int>& indices);
    void draw() const;
};