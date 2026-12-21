#include "Camera.h"

Camera::Camera() :
    posX(0.0f), posY(3.0f), posZ(12.0f),
    yaw(-90.0f), pitch(-15.0f),
    fov(45.0f), speed(5.0f), sensitivity(0.15f) {}

void Camera::getFront(float& fx, float& fy, float& fz) const {
    float yr = yaw * PI_CAM / 180.0f;
    float pr = pitch * PI_CAM / 180.0f;
    fx = cos(yr) * cos(pr);
    fy = sin(pr);
    fz = sin(yr) * cos(pr);
}

void Camera::getRight(float& rx, float& ry, float& rz) const {
    float fx, fy, fz;
    getFront(fx, fy, fz);
    rx = fy * 0.0f - fz * 1.0f;
    ry = fz * 0.0f - fx * 0.0f;
    rz = fx * 1.0f - fy * 0.0f;
    float len = sqrtf(rx * rx + ry * ry + rz * rz);
    if (len > 0.0001f) { rx /= len; ry /= len; rz /= len; }
}

Mat4 Camera::getView() const {
    float fx, fy, fz;
    getFront(fx, fy, fz);
    return Mat4::lookAt(posX, posY, posZ,
        posX + fx, posY + fy, posZ + fz,
        0.0f, 1.0f, 0.0f);
}

void Camera::moveForward(float amount) {
    float fx, fy, fz;
    getFront(fx, fy, fz);
    posX += fx * amount;
    posY += fy * amount;
    posZ += fz * amount;
}

void Camera::moveRight(float amount) {
    float rx, ry, rz;
    getRight(rx, ry, rz);
    posX += rx * amount;
    posY += ry * amount;
    posZ += rz * amount;
}

void Camera::moveUp(float amount) { posY += amount; }

void Camera::rotate(float dx, float dy) {
    yaw += dx * sensitivity;
    pitch += dy * sensitivity;
    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;
}

void Camera::zoom(float amount) {
    fov -= amount;
    if (fov < 1.0f) fov = 1.0f;
    if (fov > 90.0f) fov = 90.0f;
}
