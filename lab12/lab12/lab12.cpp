#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <cmath>

#pragma comment(lib, "opengl32.lib")

// Вершинный шейдер: принимает 3D-позицию и цвет из VBO (interleaved, слайд 32 лекции VBO/VAO)
// Смещение uOffset и поворот задаются через uniform (слайд 10 и 26 лекции GLSL)
const char* VertexShaderSource = R"(
    #version 330 core
    layout(location = 0) in vec3 aPos;
    layout(location = 1) in vec3 aColor;

    out vec3 vColor;

    uniform vec3 uOffset;
    uniform float uAspect;

    void main() {
        // Небольшой фиксированный поворот, чтобы были видны грани 3D-тетраэдра (как на примере)
        float angleY = 0.55;
        float angleX = 0.35;

        // Поворот вокруг Y
        mat3 rotY = mat3(
             cos(angleY), 0.0, sin(angleY),
             0.0,         1.0, 0.0,
            -sin(angleY), 0.0, cos(angleY)
        );

        // Поворот вокруг X
        mat3 rotX = mat3(
            1.0, 0.0,          0.0,
            0.0, cos(angleX), -sin(angleX),
            0.0, sin(angleX),  cos(angleX)
        );

        vec3 pos = rotX * rotY * aPos + uOffset;

        // Коррекция пропорций окна и передача глубины Z
        gl_Position = vec4(pos.x / uAspect, pos.y, pos.z * 0.5, 1.0);
        vColor = aColor;
    }
)";

// Фрагментный шейдер: выводит интерполированный цвет вершины (слайд 44 лекции GLSL)
const char* FragShaderSource = R"(
    #version 330 core
    in vec3 vColor;
    out vec4 FragColor;

    void main() {
        FragColor = vec4(vColor, 1.0);
    }
)";

GLuint Program;
GLuint VAO_Tetra, VBO_Tetra;

// Вектор смещения тетраэдра (управляется с клавиатуры)
float offsetX = 0.0f;
float offsetY = 0.0f;
float offsetZ = 0.0f;

int currentTask = 1; // 1 - Тетраэдр (остальные 2-4 добавят одногруппники)

void ShaderLog(GLuint shader) {
    GLint infologLen = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infologLen);
    if (infologLen > 1) {
        std::vector<char> infoLog(infologLen);
        glGetShaderInfoLog(shader, infologLen, NULL, infoLog.data());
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

    glDeleteShader(vShader);
    glDeleteShader(fShader);
}

void InitTetrahedron() {
    // 4 уникальные вершины тетраэдра (координаты XYZ и цвета RGB)
    // Вершина 0: Верхняя (Красная)
    float p0[] = { 0.0f,  0.65f,  0.0f,   1.0f, 0.0f, 0.0f };
    // Вершина 1: Передняя левая (Синяя/Фиолетовая)
    float p1[] = { -0.55f, -0.45f,  0.45f,  0.2f, 0.0f, 1.0f };
    // Вершина 2: Передняя правая (Зелёная)
    float p2[] = { 0.55f, -0.45f,  0.45f,  0.0f, 1.0f, 0.0f };
    // Вершина 3: Задняя (Голубая/Бирюзовая)
    float p3[] = { 0.0f, -0.45f, -0.55f,  0.0f, 0.9f, 0.9f };

    // Собираем 4 треугольные грани = 12 вершин (Interleaved VBO: 6 float на вершину)
    std::vector<float> vertices;
    auto addVertex = [&](float* p) {
        for (int i = 0; i < 6; ++i) vertices.push_back(p[i]);
        };

    // Грань 1 (передняя)
    addVertex(p0); addVertex(p1); addVertex(p2);
    // Грань 2 (правая)
    addVertex(p0); addVertex(p2); addVertex(p3);
    // Грань 3 (левая)
    addVertex(p0); addVertex(p3); addVertex(p1);
    // Грань 4 (основание)
    addVertex(p1); addVertex(p3); addVertex(p2);

    glGenVertexArrays(1, &VAO_Tetra);
    glGenBuffers(1, &VBO_Tetra);

    glBindVertexArray(VAO_Tetra);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_Tetra);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    // Атрибут 0: координаты (3 float, stride = 6 * float, offset = 0)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (GLvoid*)0);
    glEnableVertexAttribArray(0);

    // Атрибут 1: цвет (3 float, stride = 6 * float, offset = 3 * float)
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (GLvoid*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void Draw(GLFWwindow* window) {
    glUseProgram(Program);

    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    float aspect = (height > 0) ? (float)width / (float)height : 1.0f;

    glUniform1f(glGetUniformLocation(Program, "uAspect"), aspect);
    glUniform3f(glGetUniformLocation(Program, "uOffset"), offsetX, offsetY, offsetZ);

    if (currentTask == 1) {
        glBindVertexArray(VAO_Tetra);
        glDrawArrays(GL_TRIANGLES, 0, 12); // 4 грани * 3 вершины = 12
    }

    glBindVertexArray(0);
    glUseProgram(0);
}

void Release() {
    glUseProgram(0);
    glDeleteProgram(Program);
    glDeleteVertexArrays(1, &VAO_Tetra);
    glDeleteBuffers(1, &VBO_Tetra);
}

// Управление перемещением тетраэдра вдоль осей X, Y, Z
void ProcessInput(GLFWwindow* window) {
    float speed = 0.015f;
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        offsetX -= speed;
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        offsetX += speed;
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        offsetY += speed;
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        offsetY -= speed;
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
        offsetZ -= speed; // приблизить
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
        offsetZ += speed; // отдалить
}

void FramebufferSizeCallback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

int main() {
    if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(750, 750, "Lab 12 - Part 1: Gradient Tetrahedron (Move: WASD/Arrows, Z: Q/E)", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, FramebufferSizeCallback);

    glewExperimental = GL_TRUE;
    glewInit();

    // Включаем тест глубины, чтобы ближние грани тетраэдра перекрывали дальние (слайд 14 VBO/VAO)
    glEnable(GL_DEPTH_TEST);

    InitShader();
    InitTetrahedron();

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
