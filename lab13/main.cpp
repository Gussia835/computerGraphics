#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>

#include "Renderer.h"
#include "InputHandler.h"

static void framebufferSizeCallback(GLFWwindow* window, int w, int h) {
    glViewport(0, 0, w, h);
}

static void scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    Camera* camera = static_cast<Camera*>(glfwGetWindowUserPointer(window));
    if (camera) camera->zoom((float)yoffset * 2.0f);
}

static void glfwErrorCallback(int code, const char* description) {
    std::cerr << "GLFW error " << code << ": " << description << std::endl;
}

int main() {
    glfwSetErrorCallback(glfwErrorCallback);

    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(900, 600, "Lab 13 - Solar System", NULL, NULL);
    if (!window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    glewExperimental = GL_TRUE;
    GLenum err = glewInit();
    if (err != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW: " << glewGetErrorString(err) << std::endl;
        glfwTerminate();
        return -1;
    }
    // GLEW may leave a stray GL_INVALID_ENUM in core profile while probing extensions
    while (glGetError() != GL_NO_ERROR) {}

    glEnable(GL_DEPTH_TEST);

    Renderer renderer;
    renderer.init();

    glfwSetWindowUserPointer(window, &renderer.camera);
    glfwSetScrollCallback(window, scrollCallback);

    float lastX = 400.0f, lastY = 300.0f;
    bool firstMouse = true;
    float lastFrame = (float)glfwGetTime();

    while (!glfwWindowShouldClose(window)) {
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);

        float time = (float)glfwGetTime();
        float dt = time - lastFrame;
        lastFrame = time;
        if (dt > 0.1f) dt = 0.1f; // avoid huge jumps after window drag / lag

        InputHandler::processKeyboard(window, renderer.camera, dt);
        InputHandler::processMouse(window, renderer.camera, lastX, lastY, firstMouse);

        glClearColor(0.02f, 0.02f, 0.05f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        renderer.render(window, time);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    renderer.cleanup();
    glfwTerminate();
    return 0;
}
