#pragma once
#include <QVector3D>

struct Material {
    QVector3D albedo{0.8f, 0.8f, 0.8f};
    float ambient = 0.16f;
    float diffuse = 0.85f;
    float specular = 0.22f;
    float shininess = 48.0f;
    float reflectivity = 0.0f;
    float opacity = 1.0f;
    float refractiveIndex = 1.0f;
};
