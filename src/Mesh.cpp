#include "Mesh.h"

void Mesh::appendQuad(std::vector<Vertex>& out,
    const QVector3D& a, const QVector3D& b,
    const QVector3D& c, const QVector3D& d,
    const QVector3D& color) {

    QVector3D n = QVector3D::crossProduct(b - a, c - a).normalized();

    out.push_back({a,n,color});
    out.push_back({b,n,color});
    out.push_back({c,n,color});
    out.push_back({a,n,color});
    out.push_back({c,n,color});
    out.push_back({d,n,color});
}

void Mesh::appendCube(std::vector<Vertex>& out,
    const QVector3D& p, float h, const QVector3D& color) {

    const QVector3D v[8] = {
        p + QVector3D(-h,-h,-h), p + QVector3D(h,-h,-h),
        p + QVector3D(h,h,-h),   p + QVector3D(-h,h,-h),
        p + QVector3D(-h,-h,h),  p + QVector3D(h,-h,h),
        p + QVector3D(h,h,h),    p + QVector3D(-h,h,h)
    };

    appendQuad(out,v[0],v[1],v[2],v[3],color);
    appendQuad(out,v[5],v[4],v[7],v[6],color);
    appendQuad(out,v[4],v[0],v[3],v[7],color);
    appendQuad(out,v[1],v[5],v[6],v[2],color);
    appendQuad(out,v[3],v[2],v[6],v[7],color);
    appendQuad(out,v[4],v[5],v[1],v[0],color);
}