#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <cmath>

#pragma comment(lib, "opengl32.lib")

const float PI = 3.14159265359f;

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

const char* FragShaderSource = R"(
    #version 330 core
    in vec3 vColor;
    out vec4 FragColor;
    void main() {
        FragColor = vec4(vColor, 1.0);
    }
)";

GLuint ProgramTetra, ProgramCircle;
GLuint VAO_Tetra, VBO_Tetra;
GLuint VAO_Circle, VBO_Circle;

GLint locTetraAspect, locTetraOffset;
GLint locCircleAspect, locCircleScale, locCircleOffset;

float offsetX = 0.0f, offsetY = 0.0f, offsetZ = 0.0f;
float circOffsetX = 0.0f, circOffsetY = 0.0f;
float circScaleX = 1.0f, circScaleY = 1.0f;

int currentTask = 4;

void ShaderLog(GLuint shader) {
    GLint infologLen = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infologLen);
    if (infologLen > 1) {
        std::vector<char> infoLog(infologLen);
        glGetShaderInfoLog(shader, infologLen, NULL, infoLog.data());
        std::cout << "Shader log: " << infoLog.data() << std::endl;
    }
}

GLuint CompileProgram(const char* vertSrc) {
    GLuint vShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vShader, 1, &vertSrc, NULL);
    glCompileShader(vShader);
    ShaderLog(vShader);

    GLuint fShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fShader, 1, &FragShaderSource, NULL);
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
    ProgramTetra = CompileProgram(VertexShaderTetra);
    ProgramCircle = CompileProgram(VertexShaderCircle);

    locTetraAspect = glGetUniformLocation(ProgramTetra, "uAspect");
    locTetraOffset = glGetUniformLocation(ProgramTetra, "uOffset");
    locCircleAspect = glGetUniformLocation(ProgramCircle, "uAspect");
    locCircleScale = glGetUniformLocation(ProgramCircle, "uScale");
    locCircleOffset = glGetUniformLocation(ProgramCircle, "uOffset");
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

        vertices.push_back(0.0f);
        vertices.push_back(0.0f);
        vertices.push_back(1.0f);
        vertices.push_back(1.0f);
        vertices.push_back(1.0f);

        vertices.push_back(radius * std::cos(a1));
        vertices.push_back(radius * std::sin(a1));
        vertices.push_back(r1);
        vertices.push_back(g1);
        vertices.push_back(b1);

        vertices.push_back(radius * std::cos(a2));
        vertices.push_back(radius * std::sin(a2));
        vertices.push_back(r2);
        vertices.push_back(g2);
        vertices.push_back(b2);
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

void Release() {
    glDeleteProgram(ProgramTetra);
    glDeleteProgram(ProgramCircle);
    glDeleteVertexArrays(1, &VAO_Tetra);
    glDeleteBuffers(1, &VBO_Tetra);
    glDeleteVertexArrays(1, &VAO_Circle);
    glDeleteBuffers(1, &VBO_Circle);
}

void ProcessInput(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) currentTask = 1;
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

int main() {
    if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(750, 750, "Lab 12 - Keys: 1=Tetra, 4=Circle | Circle: WASD move, Q/E scaleX, R/F scaleY, Z reset", NULL, NULL);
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
    InitTetrahedron();
    InitCircle();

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