#include "Texture.h"
#include <vector>
#include <cmath>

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
            hsvToRgb(fmodf(u * 360.0f + hShift, 360.0f), 0.8f, 0.9f, r, g, b);
            float stripe = 0.7f + 0.3f * sinf(v * 20.0f);
            size_t idx = ((size_t)y * (size_t)size + (size_t)x) * 3;
            data[idx + 0] = (unsigned char)(r * stripe * 255.0f);
            data[idx + 1] = (unsigned char)(g * stripe * 255.0f);
            data[idx + 2] = (unsigned char)(b * stripe * 255.0f);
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

void Texture::bind(int slot) const {
    glActiveTexture(GL_TEXTURE0 + slot);
    glBindTexture(GL_TEXTURE_2D, id);
}
