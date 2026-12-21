#include "InputHandler.h"

void InputHandler::processKeyboard(GLFWwindow* window, Camera& camera, float dt) {
    float step = camera.speed * dt;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camera.moveForward(step);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camera.moveForward(-step);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camera.moveRight(step);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) camera.moveRight(-step);
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) camera.moveUp(step);
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) camera.moveUp(-step);
}

void InputHandler::processMouse(GLFWwindow* window, Camera& camera, float& lastX, float& lastY, bool& firstMouse) {
    double xpos, ypos;
    glfwGetCursorPos(window, &xpos, &ypos);

    if (firstMouse) {
        lastX = (float)xpos;
        lastY = (float)ypos;
        firstMouse = false;
    }

    float dx = (float)xpos - lastX;
    float dy = lastY - (float)ypos;
    lastX = (float)xpos;
    lastY = (float)ypos;

    camera.rotate(dx, dy);
}
