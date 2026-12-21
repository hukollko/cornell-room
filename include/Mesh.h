#pragma once
#include <QVector3D>
#include <vector>

struct Vertex {
    QVector3D position;
    QVector3D normal;
    QVector3D color;
};

class Mesh {
public:
    static void appendQuad(std::vector<Vertex>& out,
        const QVector3D& a, const QVector3D& b,
        const QVector3D& c, const QVector3D& d,
        const QVector3D& color);

    static void appendCube(std::vector<Vertex>& out,
        const QVector3D& center, float halfSize,
        const QVector3D& color);
};