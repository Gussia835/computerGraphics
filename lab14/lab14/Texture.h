#pragma once
#include <GL/glew.h>

class Texture {
public:
    GLuint id;

    Texture();
    ~Texture();

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    Texture(Texture&& other) noexcept;
    Texture& operator=(Texture&& other) noexcept;

    static Texture createProcedural(int size, float hShift);
    static Texture loadFromFile(const char* path, float fallbackHueShift = 0.0f);
    void bind(int slot) const;
};
