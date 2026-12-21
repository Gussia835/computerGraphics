#pragma once
#include <GL/glew.h>
#include <vector>

// Vertex layout (11 floats):
// location 0: position (3)
// location 1: normal   (3)
// location 2: color    (3)
// location 3: uv       (2)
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
