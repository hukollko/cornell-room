#pragma once
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <QOpenGLBuffer>
#include <QOpenGLVertexArrayObject>
#include <QMatrix4x4>
#include <vector>
#include "Scene.h"

class Renderer : protected QOpenGLFunctions_3_3_Core {
public:
    bool initialize();
    void render(const QMatrix4x4& view, const QMatrix4x4& projection,
                const QVector3D& cameraPosition, const Scene& scene);
    QString errorString() const;

private:
    struct DrawRange {
        int first = 0;
        int count = 0;
        const SceneObject* object = nullptr;
        float distanceSquared = 0.0f;
    };
    QOpenGLShaderProgram m_program;
    QOpenGLBuffer m_vbo{QOpenGLBuffer::VertexBuffer};
    QOpenGLVertexArrayObject m_vao;
    std::vector<Vertex> m_vertices;
    std::vector<DrawRange> m_ranges;
    bool m_ready = false;
    QString m_error;
};
