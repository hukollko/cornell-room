#include "Scene.h"
#include <QtMath>

Scene::Scene() {
    buildRoom();
    buildObjects();
}

const std::vector<SceneObject>& Scene::objects() const {
    return m_objects;
}

void Scene::setFrontWallVisible(bool visible) {
    for (SceneObject& object : m_objects) {
        if (object.isFrontWall) {
            object.enabled = visible;
            break;
        }
    }
}

Light& Scene::secondLight() { return m_secondLight; }
const Light& Scene::secondLight() const { return m_secondLight; }

void Scene::setObjectReflectivity(const QString& name, float value) {
    for (SceneObject& object : m_objects)
        if (object.name == name) object.material.reflectivity = qBound(0.0f, value, 1.0f);
}

void Scene::setObjectOpacity(const QString& name, float value) {
    for (SceneObject& object : m_objects)
        if (object.name == name) object.material.opacity = qBound(0.08f, value, 1.0f);
}

void Scene::setWallReflectivity(const QString& name, float value) {
    for (SceneObject& object : m_objects)
        if (object.name == name) object.material.reflectivity = qBound(0.0f, value, 1.0f);
}

void Scene::buildRoom() {
    const float s = 4.5f;
    auto wall = [this](const QString& name,
        const QVector3D& a, const QVector3D& b,
        const QVector3D& c, const QVector3D& d,
        const QVector3D& color) {
        SceneObject object;
        object.name = name;
        object.isFrontWall = (name == "Front wall");
        object.enabled = !object.isFrontWall;
        object.material.albedo = color;
        object.material.ambient = 0.20f;
        object.material.diffuse = 0.90f;
        object.material.specular = 0.04f;
        Mesh::appendQuad(object.vertices, a, b, c, d, color);
        m_objects.push_back(object);
    };

    const QVector3D grey(0.72f, 0.72f, 0.72f);
    wall("Floor", {-s,-s,-s},{s,-s,-s},{s,-s,s},{-s,-s,s}, grey);
    wall("Ceiling", {-s,s,s},{s,s,s},{s,s,-s},{-s,s,-s}, grey);
    wall("Back wall", {-s,-s,-s},{-s,s,-s},{s,s,-s},{s,-s,-s}, grey);
    wall("Left wall", {-s,-s,s},{-s,s,s},{-s,s,-s},{-s,-s,-s}, {0.72f,0.12f,0.10f});
    wall("Right wall", {s,-s,-s},{s,s,-s},{s,s,s},{s,-s,s}, {0.12f,0.22f,0.72f});
    wall("Front wall", {s,-s,s},{s,s,s},{-s,s,s},{-s,-s,s}, {0.72f,0.72f,0.72f});
}

void Scene::buildObjects() {
    SceneObject largeCube;
    largeCube.name = "Cube 1";
    largeCube.material.albedo = {0.85f,0.72f,0.48f};
    Mesh::appendCube(largeCube.vertices, {-0.75f,-1.05f,-0.25f}, 0.65f,
                     largeCube.material.albedo);
    m_objects.push_back(largeCube);

    SceneObject smallCube;
    smallCube.name = "Cube 2";
    smallCube.material.albedo = {0.20f,0.72f,0.35f};
    Mesh::appendCube(smallCube.vertices, {0.85f,-1.35f,0.55f}, 0.35f,
                     smallCube.material.albedo);
    m_objects.push_back(smallCube);

    Material purple;
    purple.albedo = {0.75f,0.30f,0.72f};
    purple.specular = 0.45f;
    purple.shininess = 64.0f;
    addSphere({0.65f,-0.92f,-0.75f}, 0.48f, purple, "Sphere 1");

    Material gold;
    gold.albedo = {0.95f,0.62f,0.18f};
    gold.specular = 0.55f;
    gold.shininess = 72.0f;
    addSphere({-1.65f,-1.25f,0.75f}, 0.38f, gold, "Sphere 2");
}

void Scene::addSphere(const QVector3D& center, float radius,
                      const Material& material, const QString& name) {
    SceneObject object;
    object.name = name;
    object.material = material;
    const int rings = 28, sectors = 36;
    const float pi = 3.1415926535f, tau = 2.0f*pi;

    for (int r=0; r<rings; ++r) {
        float p0=float(r)/rings*pi, p1=float(r+1)/rings*pi;
        for (int j=0; j<sectors; ++j) {
            float q0=float(j)/sectors*tau, q1=float(j+1)/sectors*tau;
            auto point = [&](float p,float q) {
                QVector3D n(qSin(p)*qCos(q),qCos(p),qSin(p)*qSin(q));
                return Vertex{center+radius*n,n,material.albedo};
            };
            Vertex a=point(p0,q0), b=point(p1,q0);
            Vertex c=point(p1,q1), d=point(p0,q1);
            object.vertices.insert(object.vertices.end(),{a,b,c,a,c,d});
        }
    }
    m_objects.push_back(object);
}
