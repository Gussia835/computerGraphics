#include "Light.h"
#include <algorithm>
#include <cmath>

static const float PI_LIGHT = 3.14159265359f;

static Vec3 normalizeOrDefault(const Vec3& value, const Vec3& fallback) {
    Vec3 n = value.normalized();
    if (n.length() < 0.5f) return fallback;
    return n;
}

Light Light::point(const Vec3& position, const Vec3& color, float intensity,
    float constant, float linear, float quadratic) {
    Light l;
    l.type = LightType::Point;
    l.position = position;
    l.direction = Vec3(0.0f, 0.0f, 0.0f);
    l.color = color;
    l.intensity = intensity;
    l.coneAngle = 0.0f;
    l.constant = constant;
    l.linear = linear;
    l.quadratic = quadratic;
    return l;
}

Light Light::directional(const Vec3& direction, const Vec3& color, float intensity) {
    Light l;
    l.type = LightType::Directional;
    l.position = Vec3(0.0f, 0.0f, 0.0f); // not used
    l.direction = normalizeOrDefault(direction, Vec3(0.0f, -1.0f, 0.0f));
    l.color = color;
    l.intensity = intensity;
    l.coneAngle = 0.0f;
    l.constant = 1.0f;
    l.linear = 0.0f;
    l.quadratic = 0.0f;
    return l;
}

Light Light::spot(const Vec3& position, const Vec3& direction, const Vec3& color,
    float intensity, float coneAngle, float constant, float linear, float quadratic) {
    Light l;
    l.type = LightType::Spot;
    l.position = position;
    l.direction = normalizeOrDefault(direction, Vec3(0.0f, -1.0f, 0.0f));
    l.color = color;
    l.intensity = intensity;
    l.coneAngle = std::clamp(coneAngle, 1.0f, 179.0f);
    l.constant = constant;
    l.linear = linear;
    l.quadratic = quadratic;
    return l;
}

void Light::rotateDirection(float yawDeg, float pitchDeg) {
    if (type == LightType::Point) return;

    Vec3 d = normalizeOrDefault(direction, Vec3(0.0f, -1.0f, 0.0f));
    float yaw = atan2f(d.z, d.x);
    float pitch = asinf(std::clamp(d.y, -1.0f, 1.0f));

    yaw += yawDeg * PI_LIGHT / 180.0f;
    pitch += pitchDeg * PI_LIGHT / 180.0f;
    pitch = std::clamp(pitch, -1.48f, 1.48f); // avoid straight up/down degeneracy

    float cp = cosf(pitch);
    direction = Vec3(cp * cosf(yaw), sinf(pitch), cp * sinf(yaw)).normalized();
}

const char* Light::typeName() const {
    switch (type) {
    case LightType::Point: return "Point";
    case LightType::Directional: return "Directional";
    case LightType::Spot: return "Spot";
    default: return "Unknown";
    }
}
