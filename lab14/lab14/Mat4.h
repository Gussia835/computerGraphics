#pragma once

struct Mat4 {
    float m[16];

    Mat4();

    static Mat4 identity();
    static Mat4 multiply(const Mat4& a, const Mat4& b);
    static Mat4 translate(float x, float y, float z);
    static Mat4 scale(float sx, float sy, float sz);
    static Mat4 rotateX(float angle);
    static Mat4 rotateY(float angle);
    static Mat4 rotateZ(float angle);
    static Mat4 perspective(float fovDeg, float aspect, float znear, float zfar);
    static Mat4 lookAt(float ex, float ey, float ez,
        float cx, float cy, float cz,
        float ux, float uy, float uz);
};
