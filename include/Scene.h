#pragma once
#include <QVector3D>
#include <vector>

// Модель Уиттеда (Лекция 13): I = ka*La*C + kd*Ld*C + ks*Ls + kr*Lr + kt*Lt
// Обратная трассировка лучей, рекурсия до глубины 3, тени, indirect light.

struct Ray { QVector3D o, d; };

struct Material {
    QVector3D color;
    float reflectivity = 0.0f;   // kr
    float opacity = 1.0f;        // kt (прозрачность)
    float ior = 1.45f;
    float shininess = 48.0f;     // ks
};

struct Hit {
    float t = 1e30f;
    QVector3D p, n;
    Material m;
    bool found = false;
};

struct Sphere {
    QVector3D c; float r; Material m;
    bool enabled = true;
    bool mirror = false;
    bool transparent = false;
};

struct Box {
    QVector3D lo, hi; Material m;
    bool enabled = true;
    bool mirror = false;
    bool transparent = false;
};

struct Rect {
    int axis; float k, a0, a1, b0, b1;
    QVector3D normal; Material m;
    bool enabled = true;
    bool cameraVisible = true;
    int wallId = -1;
};

class RayScene {
public:
    std::vector<Sphere> spheres;
    std::vector<Box> boxes;
    std::vector<Rect> walls;
    QVector3D light1{0.0f, 2.65f, -1.5f};
    QVector3D light2{1.5f, 0.0f, 0.0f};
    float light2Power = 0.75f;
    bool light2Enabled = true;
    bool frontVisible = false;
    bool backVisible = true;
    bool leftVisible = true;
    bool rightVisible = true;
    bool ceilingVisible = true;
    bool floorVisible = true;
    int mirrorWall = 0;

    RayScene();
    void reset();
    Hit closest(const Ray& r, bool primary = false) const;
    QVector3D shade(const Ray& ray, int depth, bool primary = false) const;
    void applyOptions();

private:
    bool intersectRect(const Ray& r, const Rect& q, Hit& h) const;
    bool intersectBox(const Ray& r, const Box& b, Hit& h) const;
    bool intersectSphere(const Ray& r, const Sphere& s, Hit& h) const;
    bool shadowed(const QVector3D& p, const QVector3D& normal, const QVector3D& light) const;
    QVector3D indirectLight(const Hit& surface, const QVector3D& normal) const;
};
