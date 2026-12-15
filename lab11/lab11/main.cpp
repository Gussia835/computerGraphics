#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <cmath>

#pragma comment(lib, "opengl32.lib")

const float PI = 3.14159265359f;

const char* VertexShaderSource = R"(
    #version 330 core
    layout(location = 0) in vec2 coord;
    uniform float uAspect;
    void main() {
        gl_Position = vec4(coord.x / uAspect, coord.y, 0.0, 1.0);
    }
)";

const char* FragShaderSource = R"(
    #version 330 core
    out vec4 color;
    void main() {
        // Базовый цвет (во 2-4 частях коллеги заменят его на константу, uniform и градиент)
        color = vec4(0.2f, 0.75f, 0.45f, 1.0f);
    }
)";

GLuint Program;
GLuint VAO_Quad, VBO_Quad;
GLuint VAO_Fan, VBO_Fan;
GLuint VAO_Pentagon, VBO_Pentagon;

int fanVertexCount = 0;
int pentagonVertexCount = 0;
int currentShape = 1; // 1 - Четырёхугольник, 2 - Веер, 3 - Правильный пятиугольник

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

void SetupVAO(GLuint& VAO, GLuint& VBO, const std::vector<float>& vertices) {
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (GLvoid*)0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void InitVBO() {
    // 1. ЧЕТЫРЁХУГОЛЬНИК (2 треугольника = 6 вершин)
    std::vector<float> quadVertices = {
        -0.5f,  0.5f,
        -0.5f, -0.5f,
         0.5f, -0.5f,

        -0.5f,  0.5f,
         0.5f, -0.5f,
         0.5f,  0.5f
    };
    SetupVAO(VAO_Quad, VBO_Quad, quadVertices);

    // 2. ВЕЕР (5 секторов-треугольников от нижней точки = 15 вершин)
    std::vector<float> fanVertices;
    float cx = 0.0f, cy = -0.6f;
    float radius = 1.1f;
    int sectors = 5;
    float startAngle = PI / 6.0f;
    float endAngle = 5.0f * PI / 6.0f;
    float step = (endAngle - startAngle) / sectors;

    for (int i = 0; i < sectors; ++i) {
        float a1 = startAngle + i * step;
        float a2 = startAngle + (i + 1) * step;

        fanVertices.push_back(cx);
        fanVertices.push_back(cy);

        fanVertices.push_back(cx + radius * std::cos(a1));
        fanVertices.push_back(cy + radius * std::sin(a1));

        fanVertices.push_back(cx + radius * std::cos(a2));
        fanVertices.push_back(cy + radius * std::sin(a2));
    }
    fanVertexCount = static_cast<int>(fanVertices.size() / 2);
    SetupVAO(VAO_Fan, VBO_Fan, fanVertices);

    // 3. ПРАВИЛЬНЫЙ ПЯТИУГОЛЬНИК (5 треугольников из центра = 15 вершин)
    std::vector<float> pentagonVertices;
    float pentRadius = 0.65f;
    for (int i = 0; i < 5; ++i) {
        float a1 = PI / 2.0f + i * (2.0f * PI / 5.0f);
        float a2 = PI / 2.0f + (i + 1) * (2.0f * PI / 5.0f);

        pentagonVertices.push_back(0.0f);
        pentagonVertices.push_back(0.0f);

        pentagonVertices.push_back(pentRadius * std::cos(a1));
        pentagonVertices.push_back(pentRadius * std::sin(a1));

        pentagonVertices.push_back(pentRadius * std::cos(a2));
        pentagonVertices.push_back(pentRadius * std::sin(a2));
    }
    pentagonVertexCount = static_cast<int>(pentagonVertices.size() / 2);
    SetupVAO(VAO_Pentagon, VBO_Pentagon, pentagonVertices);
}

void Draw(GLFWwindow* window) {
    glUseProgram(Program);

    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    float aspect = (height > 0) ? (float)width / (float)height : 1.0f;

    GLint aspectLoc = glGetUniformLocation(Program, "uAspect");
    glUniform1f(aspectLoc, aspect);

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
        if (key == GLFW_KEY_1) currentShape = 1;
        if (key == GLFW_KEY_2) currentShape = 2;
        if (key == GLFW_KEY_3) currentShape = 3;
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

    GLFWwindow* window = glfwCreateWindow(700, 700, "Lab 11 - Part 1 (Keys: 1-Quad, 2-Fan, 3-Pentagon)", NULL, NULL);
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
