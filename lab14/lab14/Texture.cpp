#include "Texture.h"
#include <vector>
#include <cmath>
#include <iostream>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

static void hsvToRgb(float h, float s, float v, float& r, float& g, float& b) {
    float c = v * s;
    float hp = h / 60.0f;
    float x = c * (1.0f - fabsf(fmodf(hp, 2.0f) - 1.0f));
    float m = v - c;
    float rp, gp, bp;
    if (hp < 1) { rp = c; gp = x; bp = 0; }
    else if (hp < 2) { rp = x; gp = c; bp = 0; }
    else if (hp < 3) { rp = 0; gp = c; bp = x; }
    else if (hp < 4) { rp = 0; gp = x; bp = c; }
    else if (hp < 5) { rp = x; gp = 0; bp = c; }
    else { rp = c; gp = 0; bp = x; }
    r = rp + m; g = gp + m; b = bp + m;
}

Texture::Texture() : id(0) {}

Texture::~Texture() {
    if (id) glDeleteTextures(1, &id);
}

Texture::Texture(Texture&& other) noexcept : id(other.id) {
    other.id = 0;
}

Texture& Texture::operator=(Texture&& other) noexcept {
    if (this != &other) {
        if (id) glDeleteTextures(1, &id);
        id = other.id;
        other.id = 0;
    }
    return *this;
}

Texture Texture::createProcedural(int size, float hShift) {
    std::vector<unsigned char> data((size_t)size * (size_t)size * 3);
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            float u = (float)x / (float)(size - 1);
            float v = (float)y / (float)(size - 1);
            float r, g, b;
            hsvToRgb(fmodf(u * 360.0f + hShift, 360.0f), 0.85f, 0.95f, r, g, b);

            // Чёткий клетчатый узор (8x8 клеток), чтобы текстура сразу бросалась в глаза
            int cellX = (int)(u * 8.0f);
            int cellY = (int)(v * 8.0f);
            float pattern = ((cellX + cellY) % 2 == 0) ? 1.0f : 0.35f;

            size_t idx = ((size_t)y * (size_t)size + (size_t)x) * 3;
            data[idx + 0] = (unsigned char)(r * pattern * 255.0f);
            data[idx + 1] = (unsigned char)(g * pattern * 255.0f);
            data[idx + 2] = (unsigned char)(b * pattern * 255.0f);
        }
    }

    Texture tex;
    glGenTextures(1, &tex.id);
    glBindTexture(GL_TEXTURE_2D, tex.id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, size, size, 0, GL_RGB, GL_UNSIGNED_BYTE, data.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return tex;
}

Texture Texture::loadFromFile(const char* path, float fallbackHueShift) {
    int w = 0, h = 0, ch = 0;
    // В ObjLoader мы уже переворачиваем V (uv.v = 1.0f - uv.v), поэтому здесь flip не включаем
    stbi_set_flip_vertically_on_load(false);
    unsigned char* img = stbi_load(path, &w, &h, &ch, 0);
    if (!img) {
        std::cout << "[Texture] Файл не найден: " << path << " -> использую процедурную\n";
        return createProcedural(256, fallbackHueShift);
    }

    GLenum fmt = (ch == 4) ? GL_RGBA : (ch == 1 ? GL_RED : GL_RGB);
    Texture tex;
    glGenTextures(1, &tex.id);
    glBindTexture(GL_TEXTURE_2D, tex.id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // защита от сдвига строк при ширине, не кратной 4
    glTexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, fmt, GL_UNSIGNED_BYTE, img);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_image_free(img);
    return tex;
}

void Texture::bind(int slot) const {
    glActiveTexture(GL_TEXTURE0 + slot);
    glBindTexture(GL_TEXTURE_2D, id);
}
