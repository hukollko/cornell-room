#pragma once
#include "SceneObject.h"
#include "Light.h"
#include <vector>

class Scene {
public:
    Scene();
    const std::vector<SceneObject>& objects() const;
    void setFrontWallVisible(bool visible);
    Light& secondLight();
    const Light& secondLight() const;
    void setObjectReflectivity(const QString& name, float value);
    void setObjectOpacity(const QString& name, float value);
    void setWallReflectivity(const QString& name, float value);

private:
    void buildRoom();
    void buildObjects();
    void addSphere(const QVector3D& center, float radius,
                   const Material& material, const QString& name);

    std::vector<SceneObject> m_objects;
    Light m_secondLight;
};
