#pragma once
#include "Vec3.h"

constexpr int MAX_LIGHTS = 16;

enum class LightType : int {
    Point = 0,
    Directional = 1,
    Spot = 2
};

// Parameters of one light source.
// - Point:       position, color, intensity, attenuation (constant/linear/quadratic)
// - Directional: direction (where parallel rays travel), color, intensity; position is ignored
// - Spot:        position, direction (cone axis), color, intensity, coneAngle (full angle in degrees),
//                attenuation (constant/linear/quadratic)
struct Light {
    LightType type;
    Vec3 position;
    Vec3 direction;       // normalized
    Vec3 color;
    float intensity;
    float coneAngle;      // full cone apex angle in degrees, used only by Spot
    float constant;
    float linear;
    float quadratic;

    static Light point(const Vec3& position, const Vec3& color, float intensity,
        float constant = 1.0f, float linear = 0.09f, float quadratic = 0.032f);

    static Light directional(const Vec3& direction, const Vec3& color, float intensity);

    static Light spot(const Vec3& position, const Vec3& direction, const Vec3& color,
        float intensity, float coneAngle,
        float constant = 1.0f, float linear = 0.09f, float quadratic = 0.032f);

    // Rotate direction around world Y (yaw) and around the local horizontal axis (pitch).
    // Used for directional and spot lights.
    void rotateDirection(float yawDeg, float pitchDeg);

    const char* typeName() const;
};
