#pragma once
#include <QVector3D>

struct Light {
    QVector3D position{1.5f, -1.8f, -1.0f};
    QVector3D color{0.35f, 0.48f, 1.0f};
    float intensity = 1.0f;
    float constant = 1.0f;
    float linear = 0.10f;
    float quadratic = 0.045f;
};