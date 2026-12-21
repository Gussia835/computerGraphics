#pragma once
#include "Mat4.h"
#include <cmath>

static const float PI_CAM = 3.14159265359f;

struct Camera {
    float posX, posY, posZ;
    float yaw, pitch;
    float fov;
    float speed;
    float sensitivity;

    Camera();

    void getFront(float& fx, float& fy, float& fz) const;
    void getRight(float& rx, float& ry, float& rz) const;
    Mat4 getView() const;

    void moveForward(float amount);
    void moveRight(float amount);
    void moveUp(float amount);
    void rotate(float dx, float dy);
    void zoom(float amount);
};
