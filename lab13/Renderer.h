#pragma once
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "Shader.h"
#include "Scene.h"
#include "Camera.h"

class Renderer {
public:
    Shader shader;
    Scene scene;
    Camera camera;

    void init();
    void render(GLFWwindow* window, float time);
    void cleanup();
};
