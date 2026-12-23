#include "Planet.h"
#include <cmath>

Planet::Planet() :
    orbitRadius(0.0f), orbitSpeed(0.0f), spinSpeed(0.0f),
    size(1.0f), mix(0.7f), isSun(false),
    lightingModel(LightingModel::Phong) {
}

void Planet::setup(Mesh&& mesh, Texture&& texture,
    float orbitRadius, float orbitSpeed, float spinSpeed,
    float size, float mix, bool isSun,
    LightingModel lightingModel) {
    this->mesh = std::move(mesh);
    this->texture = std::move(texture);
    this->orbitRadius = orbitRadius;
    this->orbitSpeed = orbitSpeed;
    this->spinSpeed = spinSpeed;
    this->size = size;
    this->mix = mix;
    this->isSun = isSun;
    this->lightingModel = lightingModel;
}

Mat4 Planet::getModelMatrix(float time) const {
    float angle = time * orbitSpeed;
    float px = cosf(angle) * orbitRadius;
    float pz = sinf(angle) * orbitRadius;
    float spin = time * spinSpeed;

    Mat4 model = Mat4::identity();
    model = Mat4::multiply(model, Mat4::translate(px, 0.0f, pz));
    model = Mat4::multiply(model, Mat4::rotateY(spin));
    model = Mat4::multiply(model, Mat4::scale(size, size, size));
    return model;
}