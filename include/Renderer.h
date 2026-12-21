#pragma once
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <QOpenGLBuffer>
#include <QOpenGLVertexArrayObject>
#include <QMatrix4x4>
#include <vector>
#include "Mesh.h"

class Renderer : protected QOpenGLFunctions_3_3_Core {
public:
    bool initialize();
    void render(const QMatrix4x4& view,
                const QMatrix4x4& projection,
                const QVector3D& cameraPosition);
    QString errorString() const;

private:
    void buildScene();

    QOpenGLShaderProgram m_program;
    QOpenGLBuffer m_vbo{QOpenGLBuffer::VertexBuffer};
    QOpenGLVertexArrayObject m_vao;
    std::vector<Vertex> m_vertices;
    bool m_ready = false;
    QString m_error;
};