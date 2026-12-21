#pragma once
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "Camera.h"

class InputHandler {
public:
    static void processKeyboard(GLFWwindow* window, Camera& camera, float dt);
    static void processMouse(GLFWwindow* window, Camera& camera, float& lastX, float& lastY, bool& firstMouse);
};
