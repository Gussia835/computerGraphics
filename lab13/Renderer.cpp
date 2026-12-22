#include "Renderer.h"

static const char* VertexShaderSource = R"(
    #version 330 core
    layout(location = 0) in vec3 aPos;
    layout(location = 1) in vec3 aColor;
    layout(location = 2) in vec2 aTexCoord;
    out vec3 vColor;
    out vec2 vTexCoord;
    uniform mat4 uModel;
    uniform mat4 uView;
    uniform mat4 uProjection;
    void main() {
        gl_Position = uProjection * uView * uModel * vec4(aPos, 1.0);
        vColor = aColor;
        vTexCoord = aTexCoord;
    }
)";

static const char* FragShaderSource = R"(
    #version 330 core
    in vec3 vColor;
    in vec2 vTexCoord;
    out vec4 FragColor;
    uniform sampler2D uTexture;
    uniform float uMix;
    void main() {
        vec4 tex = texture(uTexture, vTexCoord);
        FragColor = vec4(mix(vColor, tex.rgb, uMix), 1.0);
    }
)";

void Renderer::init() {
    shader.compile(VertexShaderSource, FragShaderSource);
    scene.init();
}

void Renderer::render(GLFWwindow* window, float time) {
    int w, h;
    glfwGetFramebufferSize(window, &w, &h);
    float aspect = (h > 0) ? (float)w / (float)h : 1.0f;

    Mat4 view = camera.getView();
    Mat4 projection = Mat4::perspective(camera.fov, aspect, 0.1f, 200.0f);

    shader.use();
    shader.setMat4("uView", view.m);
    shader.setMat4("uProjection", projection.m);

    for (auto& p : scene.planets) {
        if (!p.mesh || p.mesh->VAO == 0) continue;

        Mat4 model = p.getModelMatrix(time);
        shader.setMat4("uModel", model.m);

        p.texture.bind(0);
        shader.setInt("uTexture", 0);
        shader.setFloat("uMix", p.mix);

        p.mesh->draw();
    }
}

void Renderer::cleanup() {
    scene.planets.clear();
}