#include "Renderer.h"
#include <algorithm>
#include <vector>

static const char* VertexShaderSource = R"(
    #version 330 core
    layout(location = 0) in vec3 aPos;
    layout(location = 1) in vec3 aNormal;
    layout(location = 2) in vec3 aColor;
    layout(location = 3) in vec2 aTexCoord;

    uniform mat4 uModel;
    uniform mat4 uView;
    uniform mat4 uProjection;

    out vec3 vWorldPos;
    out vec3 vNormal;
    out vec3 vColor;
    out vec2 vTexCoord;

    void main() {
        vec4 worldPos = uModel * vec4(aPos, 1.0);
        vWorldPos = worldPos.xyz;

        // Proper normal transform for rotation and non-uniform scaling.
        mat3 normalMatrix = transpose(inverse(mat3(uModel)));
        vNormal = normalize(normalMatrix * aNormal);

        vColor = aColor;
        vTexCoord = aTexCoord;
        gl_Position = uProjection * uView * worldPos;
    }
)";

static const char* FragShaderSource = R"(
    #version 330 core
    const int MAX_LIGHTS = 16;

    in vec3 vWorldPos;
    in vec3 vNormal;
    in vec3 vColor;
    in vec2 vTexCoord;

    out vec4 FragColor;

    uniform sampler2D uTexture;
    uniform float uMix;
    uniform vec3 uAmbient;

    uniform int uLightCount;
    uniform int uLightType[MAX_LIGHTS];
    uniform vec3 uLightPosition[MAX_LIGHTS];
    uniform vec3 uLightDirection[MAX_LIGHTS];
    uniform vec3 uLightColor[MAX_LIGHTS];
    uniform float uLightIntensity[MAX_LIGHTS];
    uniform float uLightConeAngle[MAX_LIGHTS];
    uniform float uLightConstant[MAX_LIGHTS];
    uniform float uLightLinear[MAX_LIGHTS];
    uniform float uLightQuadratic[MAX_LIGHTS];

    const float PI = 3.14159265359;

    void main() {
        vec4 tex = texture(uTexture, vTexCoord);
        vec3 albedo = mix(vColor, tex.rgb, uMix);
        vec3 N = normalize(vNormal);

        // ==================== LIGHT SOURCES ====================
        // Evaluate every configured light using polygon normals.
        // Types: 0 = Point, 1 = Directional, 2 = Spot.
        // This accumulates incoming light. The surface lighting model
        // (Phong / Toon / another model) can replace the final combination below.
        vec3 incoming = vec3(0.0);

        for (int i = 0; i < uLightCount; ++i) {
            vec3 L = vec3(0.0, 1.0, 0.0); // direction from surface to light
            float attenuation = 1.0;
            float spotFactor = 1.0;

            if (uLightType[i] == 1) {
                // Directional light: rays are parallel and travel along uLightDirection.
                // Position does not affect it.
                L = normalize(-uLightDirection[i]);
            } else {
                vec3 toLight = uLightPosition[i] - vWorldPos;
                float distanceToLight = length(toLight);
                if (distanceToLight > 0.0001) {
                    L = toLight / distanceToLight;
                }

                float denom = uLightConstant[i]
                            + uLightLinear[i] * distanceToLight
                            + uLightQuadratic[i] * distanceToLight * distanceToLight;
                attenuation = 1.0 / max(denom, 0.0001);

                if (uLightType[i] == 2) {
                    // Spot light: cone around uLightDirection.
                    // uLightConeAngle is the full apex angle in degrees.
                    float halfAngle = clamp(uLightConeAngle[i], 1.0, 179.0) * 0.5 * PI / 180.0;
                    float cosOuter = cos(halfAngle);
                    float cosInner = cos(halfAngle * 0.85);

                    vec3 lightToFragment = normalize(vWorldPos - uLightPosition[i]);
                    float cosTheta = dot(lightToFragment, normalize(uLightDirection[i]));

                    if (cosTheta <= cosOuter) {
                        spotFactor = 0.0;
                    } else {
                        spotFactor = smoothstep(cosOuter, cosInner, cosTheta);
                    }
                }
            }

            float NdotL = max(dot(N, L), 0.0);
            incoming += uLightColor[i] * uLightIntensity[i] * attenuation * spotFactor * NdotL;
        }

        vec3 color = albedo * (uAmbient + incoming);
        FragColor = vec4(color, 1.0);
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
    shader.setVec3("uAmbient", Vec3(0.08f, 0.08f, 0.09f));

    // Pack the configured lights into uniform arrays.
    int lightCount = std::min((int)scene.lights.size(), MAX_LIGHTS);
    int types[MAX_LIGHTS] = {};
    float positions[MAX_LIGHTS * 3] = {};
    float directions[MAX_LIGHTS * 3] = {};
    float colors[MAX_LIGHTS * 3] = {};
    float intensities[MAX_LIGHTS] = {};
    float coneAngles[MAX_LIGHTS] = {};
    float constants[MAX_LIGHTS] = {};
    float linears[MAX_LIGHTS] = {};
    float quadratics[MAX_LIGHTS] = {};

    for (int i = 0; i < lightCount; ++i) {
        const Light& l = scene.lights[i];
        types[i] = (int)l.type;

        positions[i * 3 + 0] = l.position.x;
        positions[i * 3 + 1] = l.position.y;
        positions[i * 3 + 2] = l.position.z;

        directions[i * 3 + 0] = l.direction.x;
        directions[i * 3 + 1] = l.direction.y;
        directions[i * 3 + 2] = l.direction.z;

        colors[i * 3 + 0] = l.color.x;
        colors[i * 3 + 1] = l.color.y;
        colors[i * 3 + 2] = l.color.z;

        intensities[i] = l.intensity;
        coneAngles[i] = l.coneAngle;
        constants[i] = l.constant;
        linears[i] = l.linear;
        quadratics[i] = l.quadratic;
    }

    shader.setInt("uLightCount", lightCount);
    if (lightCount > 0) {
        shader.setIntArray("uLightType", types, lightCount);
        shader.setVec3Array("uLightPosition", positions, lightCount);
        shader.setVec3Array("uLightDirection", directions, lightCount);
        shader.setVec3Array("uLightColor", colors, lightCount);
        shader.setFloatArray("uLightIntensity", intensities, lightCount);
        shader.setFloatArray("uLightConeAngle", coneAngles, lightCount);
        shader.setFloatArray("uLightConstant", constants, lightCount);
        shader.setFloatArray("uLightLinear", linears, lightCount);
        shader.setFloatArray("uLightQuadratic", quadratics, lightCount);
    }

    for (auto& p : scene.planets) {
        Mat4 model = p.getModelMatrix(time);
        shader.setMat4("uModel", model.m);

        p.texture.bind(0);
        shader.setInt("uTexture", 0);
        shader.setFloat("uMix", p.mix);

        p.mesh.draw();
    }
}

void Renderer::cleanup() {
    scene.planets.clear();
    scene.lights.clear();
}
