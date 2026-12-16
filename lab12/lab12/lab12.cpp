#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>

// stb_image — одна header-файл. Положите stb_image.h рядом с .cpp
// Скачать: https://github.com/nothings/stb/blob/master/stb_image.h
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#pragma comment(lib, "opengl32.lib")

const float PI = 3.14159265359f;

// ==================== ШЕЙДЕРЫ ====================

const char* VertexShaderTetra = R"(
    #version 330 core
    layout(location = 0) in vec3 aPos;
    layout(location = 1) in vec3 aColor;
    out vec3 vColor;
    uniform vec3 uOffset;
    uniform float uAspect;
    void main() {
        float angleY = 0.55;
        float angleX = 0.35;
        mat3 rotY = mat3(
             cos(angleY), 0.0, sin(angleY),
             0.0,         1.0, 0.0,
            -sin(angleY), 0.0, cos(angleY)
        );
        mat3 rotX = mat3(
            1.0, 0.0,          0.0,
            0.0, cos(angleX), -sin(angleX),
            0.0, sin(angleX),  cos(angleX)
        );
        vec3 pos = rotX * rotY * aPos + uOffset;
        gl_Position = vec4(pos.x / uAspect, pos.y, pos.z * 0.5, 1.0);
        vColor = aColor;
    }
)";

const char* VertexShaderCircle = R"(
    #version 330 core
    layout(location = 0) in vec2 aPos;
    layout(location = 1) in vec3 aColor;
    out vec3 vColor;
    uniform vec2 uScale;
    uniform vec2 uOffset;
    uniform float uAspect;
    void main() {
        vec2 pos = aPos * uScale + uOffset;
        gl_Position = vec4(pos.x / uAspect, pos.y, 0.0, 1.0);
        vColor = aColor;
    }
)";

// Вершинный шейдер для куба (используется в задачах 2 и 3)
const char* VertexShaderCube = R"(
    #version 330 core
    layout(location = 0) in vec3 aPos;
    layout(location = 1) in vec3 aColor;
    layout(location = 2) in vec2 aTexCoord;
    out vec3 vColor;
    out vec2 vTexCoord;
    uniform float uAspect;
    uniform vec3 uOffset;
    void main() {
        float angleY = 0.6;
        float angleX = 0.35;
        mat3 rotY = mat3(
             cos(angleY), 0.0, sin(angleY),
             0.0,         1.0, 0.0,
            -sin(angleY), 0.0, cos(angleY)
        );
        mat3 rotX = mat3(
            1.0, 0.0,          0.0,
            0.0, cos(angleX), -sin(angleX),
            0.0, sin(angleX),  cos(angleX)
        );
        vec3 pos = rotX * rotY * aPos + uOffset;
        gl_Position = vec4(pos.x / uAspect, pos.y, pos.z * 0.5, 1.0);
        vColor = aColor;
        vTexCoord = aTexCoord;
    }
)";

// Фрагментный шейдер для круга и тетраэдра
const char* FragShaderSource = R"(
    #version 330 core
    in vec3 vColor;
    out vec4 FragColor;
    void main() {
        FragColor = vec4(vColor, 1.0);
    }
)";

// Фрагментный шейдер для задачи 2: куб + 1 текстура + смешение с цветом
const char* FragShaderCube = R"(
    #version 330 core
    in vec3 vColor;
    in vec2 vTexCoord;
    out vec4 FragColor;
    uniform sampler2D uTexture;
    uniform float uMix; // 0 = только цвет вершин, 1 = только текстура
    void main() {
        vec4 texColor = texture(uTexture, vTexCoord);
        vec3 col = mix(vColor, texColor.rgb, uMix);
        FragColor = vec4(col, 1.0);
    }
)";

// Фрагментный шейдер для задачи 3: куб + 2 текстуры + регулируемая пропорция
const char* FragShaderCube2Tex = R"(
    #version 330 core
    in vec3 vColor;
    in vec2 vTexCoord;
    out vec4 FragColor;
    uniform sampler2D uTex1;
    uniform sampler2D uTex2;
    uniform float uBlend; // 0 = только tex1, 1 = только tex2
    void main() {
        vec4 c1 = texture(uTex1, vTexCoord);
        vec4 c2 = texture(uTex2, vTexCoord);
        vec3 col = mix(c1.rgb, c2.rgb, uBlend);
        FragColor = vec4(col, 1.0);
    }
)";

// ==================== ГЛОБАЛЬНЫЕ ПЕРЕМЕННЫЕ ====================

GLuint ProgramTetra, ProgramCircle, ProgramCube, ProgramCube2Tex;
GLuint VAO_Tetra, VBO_Tetra;
GLuint VAO_Circle, VBO_Circle;
GLuint VAO_Cube, VBO_Cube;

GLuint tex1 = 0, tex2 = 0;

GLint locTetraAspect, locTetraOffset;
GLint locCircleAspect, locCircleScale, locCircleOffset;
GLint locCubeAspect, locCubeOffset, locCubeMix, locCubeTex;
GLint locCube2Aspect, locCube2Offset, locCube2Blend, locCube2Tex1, locCube2Tex2;

float offsetX = 0.0f, offsetY = 0.0f, offsetZ = 0.0f;
float circOffsetX = 0.0f, circOffsetY = 0.0f;
float circScaleX = 1.0f, circScaleY = 1.0f;

float cubeOffsetX = 0.0f, cubeOffsetY = 0.0f, cubeOffsetZ = 0.0f;
float texMix = 0.5f;   // задача 2
float texBlend = 0.5f; // задача 3

int currentTask = 4;

// ==================== УТИЛИТЫ ====================

void ShaderLog(GLuint shader) {
    GLint infologLen = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infologLen);
    if (infologLen > 1) {
        std::vector<char> infoLog(infologLen);
        glGetShaderInfoLog(shader, infologLen, NULL, infoLog.data());
        std::cout << "Shader log: " << infoLog.data() << std::endl;
    }
}

GLuint CompileProgram(const char* vertSrc, const char* fragSrc) {
    GLuint vShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vShader, 1, &vertSrc, NULL);
    glCompileShader(vShader);
    ShaderLog(vShader);

    GLuint fShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fShader, 1, &fragSrc, NULL);
    glCompileShader(fShader);
    ShaderLog(fShader);

    GLuint prog = glCreateProgram();
    glAttachShader(prog, vShader);
    glAttachShader(prog, fShader);
    glLinkProgram(prog);

    int link_ok;
    glGetProgramiv(prog, GL_LINK_STATUS, &link_ok);
    if (!link_ok) std::cout << "Error link shaders\n";

    glDeleteShader(vShader);
    glDeleteShader(fShader);
    return prog;
}

void InitShaders() {
    ProgramTetra = CompileProgram(VertexShaderTetra, FragShaderSource);
    ProgramCircle = CompileProgram(VertexShaderCircle, FragShaderSource);
    ProgramCube = CompileProgram(VertexShaderCube, FragShaderCube);
    ProgramCube2Tex = CompileProgram(VertexShaderCube, FragShaderCube2Tex);

    locTetraAspect = glGetUniformLocation(ProgramTetra, "uAspect");
    locTetraOffset = glGetUniformLocation(ProgramTetra, "uOffset");
    locCircleAspect = glGetUniformLocation(ProgramCircle, "uAspect");
    locCircleScale = glGetUniformLocation(ProgramCircle, "uScale");
    locCircleOffset = glGetUniformLocation(ProgramCircle, "uOffset");

    locCubeAspect = glGetUniformLocation(ProgramCube, "uAspect");
    locCubeOffset = glGetUniformLocation(ProgramCube, "uOffset");
    locCubeMix = glGetUniformLocation(ProgramCube, "uMix");
    locCubeTex = glGetUniformLocation(ProgramCube, "uTexture");

    locCube2Aspect = glGetUniformLocation(ProgramCube2Tex, "uAspect");
    locCube2Offset = glGetUniformLocation(ProgramCube2Tex, "uOffset");
    locCube2Blend = glGetUniformLocation(ProgramCube2Tex, "uBlend");
    locCube2Tex1 = glGetUniformLocation(ProgramCube2Tex, "uTex1");
    locCube2Tex2 = glGetUniformLocation(ProgramCube2Tex, "uTex2");
}

void HSVtoRGB(float h, float s, float v, float& r, float& g, float& b) {
    float c = v * s;
    float hp = h / 60.0f;
    float x = c * (1.0f - std::fabs(std::fmod(hp, 2.0f) - 1.0f));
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

// ==================== ЗАГРУЗКА ТЕКСТУР ====================

GLuint CreateProceduralChecker(int size, int cells, float r1, float g1, float b1, float r2, float g2, float b2) {
    std::vector<unsigned char> data(size * size * 3);
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            int cx = (x * cells) / size;
            int cy = (y * cells) / size;
            bool odd = ((cx + cy) & 1) != 0;
            int idx = (y * size + x) * 3;
            data[idx + 0] = (unsigned char)((odd ? r1 : r2) * 255);
            data[idx + 1] = (unsigned char)((odd ? g1 : g2) * 255);
            data[idx + 2] = (unsigned char)((odd ? b1 : b2) * 255);
        }
    }
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, size, size, 0, GL_RGB, GL_UNSIGNED_BYTE, data.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return tex;
}

GLuint CreateProceduralGradient(int size) {
    std::vector<unsigned char> data(size * size * 3);
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            float u = (float)x / (size - 1);
            float v = (float)y / (size - 1);
            float r, g, b;
            HSVtoRGB(u * 360.0f, 1.0f, 1.0f, r, g, b);
            float k = v; // вертикальное затемнение
            data[(y * size + x) * 3 + 0] = (unsigned char)(r * k * 255);
            data[(y * size + x) * 3 + 1] = (unsigned char)(g * k * 255);
            data[(y * size + x) * 3 + 2] = (unsigned char)(b * k * 255);
        }
    }
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, size, size, 0, GL_RGB, GL_UNSIGNED_BYTE, data.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return tex;
}

GLuint LoadTexture(const char* path) {
    int w, h, ch;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* img = stbi_load(path, &w, &h, &ch, 0);
    if (!img) {
        std::cout << "Не удалось загрузить текстуру: " << path << "\n";
        return 0;
    }
    GLenum fmt = (ch == 4) ? GL_RGBA : GL_RGB;
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, fmt, GL_UNSIGNED_BYTE, img);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    stbi_image_free(img);
    return tex;
}

void InitTextures() {
    // Попробуем загрузить реальные файлы, иначе — процедурные
    tex1 = LoadTexture("bt1.jpg");
    if (tex1 == 0) {
        std::cout << "Генерирую процедурную текстуру 1 (шахматка)\n";
        tex1 = CreateProceduralChecker(256, 8, 1.0f, 0.2f, 0.2f, 0.1f, 0.1f, 0.1f);
    }
    tex2 = LoadTexture("bt2.jpg");
    if (tex2 == 0) {
        std::cout << "Генерирую процедурную текстуру 2 (градиент HSV)\n";
        tex2 = CreateProceduralGradient(256);
    }
}

// ==================== ГЕОМЕТРИЯ ====================

void InitTetrahedron() {
    float p0[] = { 0.0f,  0.65f,  0.0f,   1.0f, 0.0f, 0.0f };
    float p1[] = { -0.55f, -0.45f,  0.45f,  0.2f, 0.0f, 1.0f };
    float p2[] = { 0.55f, -0.45f,  0.45f,  0.0f, 1.0f, 0.0f };
    float p3[] = { 0.0f, -0.45f, -0.55f,  0.0f, 0.9f, 0.9f };

    std::vector<float> vertices;
    auto addVertex = [&](float* p) {
        for (int i = 0; i < 6; ++i) vertices.push_back(p[i]);
        };

    addVertex(p0); addVertex(p1); addVertex(p2);
    addVertex(p0); addVertex(p2); addVertex(p3);
    addVertex(p0); addVertex(p3); addVertex(p1);
    addVertex(p1); addVertex(p3); addVertex(p2);

    glGenVertexArrays(1, &VAO_Tetra);
    glGenBuffers(1, &VBO_Tetra);

    glBindVertexArray(VAO_Tetra);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_Tetra);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (GLvoid*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (GLvoid*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void InitCircle() {
    const int segments = 64;
    const float radius = 0.6f;
    std::vector<float> vertices;

    for (int i = 0; i < segments; ++i) {
        float a1 = (float)i / segments * 2.0f * PI;
        float a2 = (float)(i + 1) / segments * 2.0f * PI;
        float h1 = (float)i / segments * 360.0f;
        float h2 = (float)(i + 1) / segments * 360.0f;

        float r1, g1, b1, r2, g2, b2;
        HSVtoRGB(h1, 1.0f, 1.0f, r1, g1, b1);
        HSVtoRGB(h2, 1.0f, 1.0f, r2, g2, b2);

        vertices.push_back(0.0f); vertices.push_back(0.0f);
        vertices.push_back(1.0f); vertices.push_back(1.0f); vertices.push_back(1.0f);

        vertices.push_back(radius * std::cos(a1)); vertices.push_back(radius * std::sin(a1));
        vertices.push_back(r1); vertices.push_back(g1); vertices.push_back(b1);

        vertices.push_back(radius * std::cos(a2)); vertices.push_back(radius * std::sin(a2));
        vertices.push_back(r2); vertices.push_back(g2); vertices.push_back(b2);
    }

    glGenVertexArrays(1, &VAO_Circle);
    glGenBuffers(1, &VBO_Circle);

    glBindVertexArray(VAO_Circle);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_Circle);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (GLvoid*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (GLvoid*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void InitCube() {
    // Полукуб: стороны от -0.5 до 0.5
    const float s = 0.5f;
    // 6 граней, у каждой 4 вершины; формат: x,y,z, r,g,b, u,v
    // Разные цвета вершин — дают градиент по кубу
    struct V { float x, y, z; float r, g, b; float u, v; };

    auto face = [&](V a, V b, V c, V d, std::vector<float>& out) {
        V tri1[3] = { a, b, c };
        V tri2[3] = { a, c, d };
        for (int i = 0; i < 3; ++i) {
            out.push_back(tri1[i].x); out.push_back(tri1[i].y); out.push_back(tri1[i].z);
            out.push_back(tri1[i].r); out.push_back(tri1[i].g); out.push_back(tri1[i].b);
            out.push_back(tri1[i].u); out.push_back(tri1[i].v);
        }
        for (int i = 0; i < 3; ++i) {
            out.push_back(tri2[i].x); out.push_back(tri2[i].y); out.push_back(tri2[i].z);
            out.push_back(tri2[i].r); out.push_back(tri2[i].g); out.push_back(tri2[i].b);
            out.push_back(tri2[i].u); out.push_back(tri2[i].v);
        }
        };

    std::vector<float> verts;
    verts.reserve(36 * 8);

    // Передняя грань (+Z)
    face({ -s,-s, s, 1,0,0, 0,0 }, { s,-s, s, 0,1,0, 1,0 },
        { s, s, s, 0,0,1, 1,1 }, { -s, s, s, 1,1,0, 0,1 }, verts);
    // Задняя грань (-Z)
    face({ s,-s,-s, 1,0,1, 0,0 }, { -s,-s,-s, 0,1,1, 1,0 },
        { -s, s,-s, 1,1,1, 1,1 }, { s, s,-s, 0.5f,0.5f,0.5f, 0,1 }, verts);
    // Левая грань (-X)
    face({ -s,-s,-s, 1,0,0, 0,0 }, { -s,-s, s, 0,1,0, 1,0 },
        { -s, s, s, 0,0,1, 1,1 }, { -s, s,-s, 1,1,0, 0,1 }, verts);
    // Правая грань (+X)
    face({ s,-s, s, 1,0,0, 0,0 }, { s,-s,-s, 0,1,0, 1,0 },
        { s, s,-s, 0,0,1, 1,1 }, { s, s, s, 1,1,0, 0,1 }, verts);
    // Верхняя грань (+Y)
    face({ -s, s, s, 1,0,0, 0,0 }, { s, s, s, 0,1,0, 1,0 },
        { s, s,-s, 0,0,1, 1,1 }, { -s, s,-s, 1,1,0, 0,1 }, verts);
    // Нижняя грань (-Y)
    face({ -s,-s,-s, 1,0,0, 0,0 }, { s,-s,-s, 0,1,0, 1,0 },
        { s,-s, s, 0,0,1, 1,1 }, { -s,-s, s, 1,1,0, 0,1 }, verts);

    glGenVertexArrays(1, &VAO_Cube);
    glGenBuffers(1, &VBO_Cube);

    glBindVertexArray(VAO_Cube);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_Cube);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);

    GLsizei stride = 8 * sizeof(float);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (GLvoid*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (GLvoid*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (GLvoid*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

// ==================== ОТРИСОВКА ====================

void Draw(GLFWwindow* window) {
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    float aspect = (height > 0) ? (float)width / (float)height : 1.0f;

    if (currentTask == 1) {
        glUseProgram(ProgramTetra);
        glUniform1f(locTetraAspect, aspect);
        glUniform3f(locTetraOffset, offsetX, offsetY, offsetZ);
        glBindVertexArray(VAO_Tetra);
        glDrawArrays(GL_TRIANGLES, 0, 12);
    }
    else if (currentTask == 2) {
        glUseProgram(ProgramCube);
        glUniform1f(locCubeAspect, aspect);
        glUniform3f(locCubeOffset, cubeOffsetX, cubeOffsetY, cubeOffsetZ);
        glUniform1f(locCubeMix, texMix);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex1);
        glUniform1i(locCubeTex, 0);
        glBindVertexArray(VAO_Cube);
        glDrawArrays(GL_TRIANGLES, 0, 36);
    }
    else if (currentTask == 3) {
        glUseProgram(ProgramCube2Tex);
        glUniform1f(locCube2Aspect, aspect);
        glUniform3f(locCube2Offset, cubeOffsetX, cubeOffsetY, cubeOffsetZ);
        glUniform1f(locCube2Blend, texBlend);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex1);
        glUniform1i(locCube2Tex1, 0);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, tex2);
        glUniform1i(locCube2Tex2, 1);
        glBindVertexArray(VAO_Cube);
        glDrawArrays(GL_TRIANGLES, 0, 36);
    }
    else if (currentTask == 4) {
        glUseProgram(ProgramCircle);
        glUniform1f(locCircleAspect, aspect);
        glUniform2f(locCircleScale, circScaleX, circScaleY);
        glUniform2f(locCircleOffset, circOffsetX, circOffsetY);
        glBindVertexArray(VAO_Circle);
        glDrawArrays(GL_TRIANGLES, 0, 64 * 3);
    }

    glBindVertexArray(0);
    glUseProgram(0);
}

// ==================== ОСВОБОЖДЕНИЕ ====================

void Release() {
    glDeleteProgram(ProgramTetra);
    glDeleteProgram(ProgramCircle);
    glDeleteProgram(ProgramCube);
    glDeleteProgram(ProgramCube2Tex);
    glDeleteVertexArrays(1, &VAO_Tetra);
    glDeleteBuffers(1, &VBO_Tetra);
    glDeleteVertexArrays(1, &VAO_Circle);
    glDeleteBuffers(1, &VBO_Circle);
    glDeleteVertexArrays(1, &VAO_Cube);
    glDeleteBuffers(1, &VBO_Cube);
    glDeleteTextures(1, &tex1);
    glDeleteTextures(1, &tex2);
}

// ==================== ВВОД ====================

void ProcessInput(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) currentTask = 1;
    if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS) currentTask = 2;
    if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS) currentTask = 3;
    if (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS) currentTask = 4;

    float moveSpeed = 0.015f;
    float scaleSpeed = 0.02f;

    if (currentTask == 1) {
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) offsetX -= moveSpeed;
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) offsetX += moveSpeed;
        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) offsetY += moveSpeed;
        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) offsetY -= moveSpeed;
        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) offsetZ -= moveSpeed;
        if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) offsetZ += moveSpeed;
    }
    else if (currentTask == 2) {
        // Перемещение куба
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) cubeOffsetX -= moveSpeed;
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) cubeOffsetX += moveSpeed;
        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) cubeOffsetY += moveSpeed;
        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) cubeOffsetY -= moveSpeed;
        // Регулировка влияния текстуры/цвета
        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) texMix -= 0.01f;
        if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) texMix += 0.01f;
        texMix = std::clamp(texMix, 0.0f, 1.0f);
    }
    else if (currentTask == 3) {
        // Перемещение куба
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) cubeOffsetX -= moveSpeed;
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) cubeOffsetX += moveSpeed;
        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) cubeOffsetY += moveSpeed;
        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) cubeOffsetY -= moveSpeed;
        // Регулировка пропорции смешивания текстур
        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) texBlend -= 0.01f;
        if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) texBlend += 0.01f;
        texBlend = std::clamp(texBlend, 0.0f, 1.0f);
    }
    else if (currentTask == 4) {
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) circOffsetX -= moveSpeed;
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) circOffsetX += moveSpeed;
        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) circOffsetY += moveSpeed;
        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) circOffsetY -= moveSpeed;
        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) circScaleX += scaleSpeed;
        if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) circScaleX -= scaleSpeed;
        if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) circScaleY += scaleSpeed;
        if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS) circScaleY -= scaleSpeed;
        if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS) { circScaleX = 1.0f; circScaleY = 1.0f; }
    }
}

void FramebufferSizeCallback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

// ==================== MAIN ====================

int main() {
    if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(
        750, 750,
        "Lab 12 | 1=Tetra 2=CubeTex 3=Cube2Tex 4=Circle | Q/E=mix",
        NULL, NULL);
    if (!window) {
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, FramebufferSizeCallback);

    glewExperimental = GL_TRUE;
    glewInit();

    glEnable(GL_DEPTH_TEST);

    InitShaders();
    InitTextures();
    InitTetrahedron();
    InitCircle();
    InitCube();

    while (!glfwWindowShouldClose(window)) {
        ProcessInput(window);

        glClearColor(0.05f, 0.05f, 0.07f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        Draw(window);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    Release();
    glfwTerminate();
    return 0;
}