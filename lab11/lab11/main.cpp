#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <cmath>

#pragma comment(lib, "opengl32.lib")

const float PI = 3.14159265359f;

// ВЕРШИННЫЙ ШЕЙДЕР: без изменений (атрибут цвета + out-переменная)
const char* VertexShaderSource = R"(
    #version 330 core
    layout(location = 0) in vec2 coord;
    layout(location = 1) in vec3 color;
    uniform float uAspect;
    out vec3 vColor;
    void main() {
        gl_Position = vec4(coord.x / uAspect, coord.y, 0.0, 1.0);
        vColor = color;
    }
)";

// ФРАГМЕНТНЫЙ ШЕЙДЕР: три режима закрашивания через uMode
// uMode == 0 — градиент (цвет из атрибута, пункт 4)
// uMode == 1 — плоский цвет константой в шейдере (пункт 2)
// uMode == 2 — плоский цвет из uniform-переменной (пункт 3)
const char* FragShaderSource = R"(
    #version 330 core
    out vec4 color;
    in vec3 vColor;
    uniform int uMode;
    uniform vec3 uColor;
    void main() {
        if (uMode == 0) {
            color = vec4(vColor, 1.0);
        } else if (uMode == 1) {
            color = vec4(0.2, 0.8, 0.3, 1.0);
        } else {
            color = vec4(uColor, 1.0);
        }
    }
)";

GLuint Program;
GLuint VAO_Quad, VBO_Quad;
GLuint VAO_Fan, VBO_Fan;
GLuint VAO_Pentagon, VBO_Pentagon;

int fanVertexCount = 0;
int pentagonVertexCount = 0;
int currentShape = 1;
int renderMode = 0; // 0 — градиент, 1 — константа в шейдере, 2 — uniform

void ShaderLog(GLuint shader) {
    GLint infologLen = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infologLen);
    if (infologLen > 1) {
        std::vector<char> infoLog(infologLen);
        GLsizei charsWritten = 0;
        glGetShaderInfoLog(shader, infologLen, &charsWritten, infoLog.data());
        std::cout << "Shader log: " << infoLog.data() << std::endl;
    }
}

void InitShader() {
    GLuint vShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vShader, 1, &VertexShaderSource, NULL);
    glCompileShader(vShader);
    ShaderLog(vShader);

    GLuint fShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fShader, 1, &FragShaderSource, NULL);
    glCompileShader(fShader);
    ShaderLog(fShader);

    Program = glCreateProgram();
    glAttachShader(Program, vShader);
    glAttachShader(Program, fShader);
    glLinkProgram(Program);

    int link_ok;
    glGetProgramiv(Program, GL_LINK_STATUS, &link_ok);
    if (!link_ok) {
        std::cout << "Error link shaders\n";
    }

    glDeleteShader(vShader);
    glDeleteShader(fShader);
}

// SetupVAO: 5 float на вершину (X, Y, R, G, B)
void SetupVAO(GLuint& VAO, GLuint& VBO, const std::vector<float>& vertices) {
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    // Атрибут 0: координаты (2 float), stride = 5 float, offset = 0
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (GLvoid*)0);
    glEnableVertexAttribArray(0);

    // Атрибут 1: цвет (3 float), stride = 5 float, offset = 2 float
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (GLvoid*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void InitVBO() {
    // 1. ЧЕТЫРЁХУГОЛЬНИК: 4 угла = 4 разных цвета
    std::vector<float> quadVertices = {
        // Треугольник 1
        -0.5f,  0.5f,  1.0f, 0.0f, 0.0f,  // Верхний левый — красный
        -0.5f, -0.5f,  0.0f, 1.0f, 0.0f,  // Нижний левый — зелёный
         0.5f, -0.5f,  0.0f, 0.0f, 1.0f,  // Нижний правый — синий

         // Треугольник 2
         -0.5f,  0.5f,  1.0f, 0.0f, 0.0f,  // Верхний левый — красный
          0.5f, -0.5f,  0.0f, 0.0f, 1.0f,  // Нижний правый — синий
          0.5f,  0.5f,  1.0f, 1.0f, 0.0f   // Верхний правый — жёлтый
    };
    SetupVAO(VAO_Quad, VBO_Quad, quadVertices);

    // 2. ВЕЕР: цвет зависит от угла сектора (радуга)
    std::vector<float> fanVertices;
    float cx = 0.0f, cy = -0.6f;
    float radius = 1.1f;
    int sectors = 5;
    float startAngle = PI / 6.0f;
    float endAngle = 5.0f * PI / 6.0f;
    float step = (endAngle - startAngle) / sectors;

    float centerColor[3] = { 1.0f, 1.0f, 1.0f };

    for (int i = 0; i < sectors; ++i) {
        float a1 = startAngle + i * step;
        float a2 = startAngle + (i + 1) * step;

        float r1 = 0.5f + 0.5f * std::cos(a1);
        float g1 = 0.5f + 0.5f * std::sin(a1);
        float b1 = 0.5f + 0.5f * std::cos(a1 + 2.0f * PI / 3.0f);

        float r2 = 0.5f + 0.5f * std::cos(a2);
        float g2 = 0.5f + 0.5f * std::sin(a2);
        float b2 = 0.5f + 0.5f * std::cos(a2 + 2.0f * PI / 3.0f);

        // Центральная вершина
        fanVertices.push_back(cx);
        fanVertices.push_back(cy);
        fanVertices.push_back(centerColor[0]);
        fanVertices.push_back(centerColor[1]);
        fanVertices.push_back(centerColor[2]);

        // Первая точка дуги
        fanVertices.push_back(cx + radius * std::cos(a1));
        fanVertices.push_back(cy + radius * std::sin(a1));
        fanVertices.push_back(r1);
        fanVertices.push_back(g1);
        fanVertices.push_back(b1);

        // Вторая точка дуги
        fanVertices.push_back(cx + radius * std::cos(a2));
        fanVertices.push_back(cy + radius * std::sin(a2));
        fanVertices.push_back(r2);
        fanVertices.push_back(g2);
        fanVertices.push_back(b2);
    }
    fanVertexCount = static_cast<int>(fanVertices.size() / 5);
    SetupVAO(VAO_Fan, VBO_Fan, fanVertices);

    // 3. ПРАВИЛЬНЫЙ ПЯТИУГОЛЬНИК: 5 цветов по вершинам + белый центр
    std::vector<float> pentagonVertices;
    float pentRadius = 0.65f;

    float palette[5][3] = {
        {1.0f, 0.2f, 0.2f},  // красный
        {1.0f, 0.8f, 0.0f},  // оранжевый
        {0.2f, 1.0f, 0.4f},  // зелёный
        {0.2f, 0.6f, 1.0f},  // голубой
        {0.8f, 0.2f, 1.0f}   // фиолетовый
    };

    for (int i = 0; i < 5; ++i) {
        float a1 = PI / 2.0f + i * (2.0f * PI / 5.0f);
        float a2 = PI / 2.0f + (i + 1) * (2.0f * PI / 5.0f);

        // Центр — белый
        pentagonVertices.push_back(0.0f);
        pentagonVertices.push_back(0.0f);
        pentagonVertices.push_back(1.0f);
        pentagonVertices.push_back(1.0f);
        pentagonVertices.push_back(1.0f);

        // Первая вершина контура
        pentagonVertices.push_back(pentRadius * std::cos(a1));
        pentagonVertices.push_back(pentRadius * std::sin(a1));
        pentagonVertices.push_back(palette[i][0]);
        pentagonVertices.push_back(palette[i][1]);
        pentagonVertices.push_back(palette[i][2]);

        // Вторая вершина контура
        pentagonVertices.push_back(pentRadius * std::cos(a2));
        pentagonVertices.push_back(pentRadius * std::sin(a2));
        int nextIdx = (i + 1) % 5;
        pentagonVertices.push_back(palette[nextIdx][0]);
        pentagonVertices.push_back(palette[nextIdx][1]);
        pentagonVertices.push_back(palette[nextIdx][2]);
    }
    pentagonVertexCount = static_cast<int>(pentagonVertices.size() / 5);
    SetupVAO(VAO_Pentagon, VBO_Pentagon, pentagonVertices);
}

void Draw(GLFWwindow* window) {
    glUseProgram(Program);

    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    float aspect = (height > 0) ? (float)width / (float)height : 1.0f;

    GLint aspectLoc = glGetUniformLocation(Program, "uAspect");
    glUniform1f(aspectLoc, aspect);

    // Передаём режим закрашивания и цвет для режима 2
    GLint modeLoc = glGetUniformLocation(Program, "uMode");
    GLint colorLoc = glGetUniformLocation(Program, "uColor");
    glUniform1i(modeLoc, renderMode);

    // Цвет для uniform-режима можно задать свой для каждой фигуры
    if (currentShape == 1)      glUniform3f(colorLoc, 0.9f, 0.3f, 0.3f); // красноватый
    else if (currentShape == 2) glUniform3f(colorLoc, 0.3f, 0.7f, 0.9f); // голубой
    else                        glUniform3f(colorLoc, 0.9f, 0.8f, 0.2f); // жёлтый

    if (currentShape == 1) {
        glBindVertexArray(VAO_Quad);
        glDrawArrays(GL_TRIANGLES, 0, 6);
    }
    else if (currentShape == 2) {
        glBindVertexArray(VAO_Fan);
        glDrawArrays(GL_TRIANGLES, 0, fanVertexCount);
    }
    else if (currentShape == 3) {
        glBindVertexArray(VAO_Pentagon);
        glDrawArrays(GL_TRIANGLES, 0, pentagonVertexCount);
    }

    glBindVertexArray(0);
    glUseProgram(0);
}

void Release() {
    glUseProgram(0);
    glDeleteProgram(Program);
    glDeleteVertexArrays(1, &VAO_Quad);
    glDeleteBuffers(1, &VBO_Quad);
    glDeleteVertexArrays(1, &VAO_Fan);
    glDeleteBuffers(1, &VBO_Fan);
    glDeleteVertexArrays(1, &VAO_Pentagon);
    glDeleteBuffers(1, &VBO_Pentagon);
}

void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (action == GLFW_PRESS) {
        // Выбор фигуры
        if (key == GLFW_KEY_1) currentShape = 1;
        if (key == GLFW_KEY_2) currentShape = 2;
        if (key == GLFW_KEY_3) currentShape = 3;

        // Выбор режима закрашивания
        if (key == GLFW_KEY_G) renderMode = 0; // градиент (пункт 4)
        if (key == GLFW_KEY_C) renderMode = 1; // константа в шейдере (пункт 2)
        if (key == GLFW_KEY_U) renderMode = 2; // uniform из программы (пункт 3)
    }
}

void FramebufferSizeCallback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

int main() {
    if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(700, 700,
        "Lab 11 - Gradient (1-Quad, 2-Fan, 3-Pentagon | G-Gradient, C-Const, U-Uniform)",
        NULL, NULL);
    if (!window) {
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetKeyCallback(window, KeyCallback);
    glfwSetFramebufferSizeCallback(window, FramebufferSizeCallback);

    glewExperimental = GL_TRUE;
    glewInit();

    InitShader();
    InitVBO();

    while (!glfwWindowShouldClose(window)) {
        glClearColor(0.12f, 0.12f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        Draw(window);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    Release();
    glfwTerminate();
    return 0;
}