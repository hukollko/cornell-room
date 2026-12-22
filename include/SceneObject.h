#pragma once
#include "Material.h"
#include "Mesh.h"
#include <QString>
#include <vector>

struct SceneObject {
    QString name;
    std::vector<Vertex> vertices;
    Material material;
    bool enabled = true;
    bool isFrontWall = false;
};
