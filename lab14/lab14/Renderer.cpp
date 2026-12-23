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
    uniform vec3 uViewPos;
    uniform int uLightingModel;   // 0 = Phong, 1 = Toon, 2 = Oren-Nayar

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

    // ---------- Phong ----------
    vec3 shadePhong(vec3 N, vec3 L, vec3 V, vec3 lightColor, vec3 albedo) {
        float diff = max(dot(N, L), 0.0);
        vec3 R = reflect(-L, N);
        float spec = pow(max(dot(R, V), 0.0), 32.0);
        return albedo * lightColor * diff + lightColor * spec * 0.5;
    }

    // ---------- Toon ----------
    vec3 shadeToon(vec3 N, vec3 L, vec3 V, vec3 lightColor, vec3 albedo) {
        float diff = dot(N, L);
        float levels = 4.0;
        float q = floor(diff * levels) / levels;
        q = clamp(q, 0.0, 1.0);
        vec3 R = reflect(-L, N);
        float spec = step(0.9, dot(R, V));
        return albedo * lightColor * q + lightColor * spec * 0.3;
    }

    // ---------- Oren-Nayar (slides 31-36) ----------
    vec3 shadeOrenNayar(vec3 N, vec3 L, vec3 V, vec3 lightColor, vec3 albedo) {
        float NdotL = max(dot(N, L), 0.0);
        float NdotV = max(dot(N, V), 0.0);

        float sigma = 0.5;
        float sigma2 = sigma * sigma;
        float A = 1.0 - 0.5 * sigma2 / (sigma2 + 0.33);
        float B = 0.45 * sigma2 / (sigma2 + 0.09);

        float gamma = dot(V - N * NdotV, L - N * NdotL);
        float sinAlpha = sqrt(1.0 - min(NdotL, NdotV) * min(NdotL, NdotV));
        float tanBeta = sqrt(1.0 - max(NdotL, NdotV) * max(NdotL, NdotV))
                      / max(max(NdotL, NdotV), 0.001);

        float on = NdotL * (A + B * max(0.0, gamma) * sinAlpha * tanBeta);
        return albedo * lightColor * on;
    }

    void main() {
        vec4 tex = texture(uTexture, vTexCoord);
        vec3 albedo = mix(vColor, tex.rgb, uMix);
        vec3 N = normalize(vNormal);
        vec3 V = normalize(uViewPos - vWorldPos);

        vec3 incoming = vec3(0.0);

        for (int i = 0; i < uLightCount; ++i) {
            vec3 L = vec3(0.0, 1.0, 0.0);
            float attenuation = 1.0;
            float spotFactor = 1.0;

            if (uLightType[i] == 1) {
                // Directional light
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
                    // Spot light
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

            vec3 contrib;
            if (uLightingModel == 0)      contrib = shadePhong(N, L, V, uLightColor[i], albedo);
            else if (uLightingModel == 1) contrib = shadeToon(N, L, V, uLightColor[i], albedo);
            else                          contrib = shadeOrenNayar(N, L, V, uLightColor[i], albedo);

            incoming += contrib * uLightIntensity[i] * attenuation * spotFactor;
        }

        vec3 color = albedo * uAmbient + incoming;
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
    shader.setVec3("uViewPos", Vec3(camera.posX, camera.posY, camera.posZ));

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
        shader.setInt("uLightingModel", (int)p.lightingModel);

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