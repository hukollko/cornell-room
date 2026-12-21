#include "Renderer.h"
#include <QFile>
#include <QVector3D>

void Renderer::buildScene() {
    m_vertices.clear();

    const float s = 2.5f;

    // Cornell room: floor, ceiling, back, left and right walls.
    // The front wall is intentionally open for viewing.
    Mesh::appendQuad(m_vertices,
        {-s,-s,-s},{s,-s,-s},{s,-s,s},{-s,-s,s},
        {0.72f,0.72f,0.72f});

    Mesh::appendQuad(m_vertices,
        {-s,s,s},{s,s,s},{s,s,-s},{-s,s,-s},
        {0.72f,0.72f,0.72f});

    Mesh::appendQuad(m_vertices,
        {-s,-s,-s},{-s,s,-s},{s,s,-s},{s,-s,-s},
        {0.72f,0.72f,0.72f});

    Mesh::appendQuad(m_vertices,
        {-s,-s,s},{-s,s,s},{-s,s,-s},{-s,-s,-s},
        {0.72f,0.12f,0.10f});

    Mesh::appendQuad(m_vertices,
        {s,-s,-s},{s,s,-s},{s,s,s},{s,-s,s},
        {0.12f,0.22f,0.72f});

    Mesh::appendCube(m_vertices, {-0.75f,-1.05f,-0.25f},
                     0.65f, {0.85f,0.72f,0.48f});

    Mesh::appendCube(m_vertices, {0.85f,-1.35f,0.55f},
                     0.35f, {0.20f,0.72f,0.35f});

    // Sphere tessellation.
    const int rings = 20;
    const int sectors = 28;
    const QVector3D center(0.65f,-0.45f,-0.75f);
    const float radius = 0.48f;
    const QVector3D sphereColor(0.75f,0.30f,0.72f);

    for (int r = 0; r < rings; ++r) {
        const float t0 = float(r) / rings;
        const float t1 = float(r + 1) / rings;
        const float p0 = t0 * 3.14159265f;
        const float p1 = t1 * 3.14159265f;

        for (int j = 0; j < sectors; ++j) {
            const float q0 = float(j) / sectors * 6.2831853f;
            const float q1 = float(j + 1) / sectors * 6.2831853f;

            auto point = [&](float p, float q) {
                QVector3D n(qSin(p)*qCos(q), qCos(p), qSin(p)*qSin(q));
                return Vertex{center + radius*n, n, sphereColor};
            };

            Vertex a = point(p0,q0), b = point(p1,q0);
            Vertex c = point(p1,q1), d = point(p0,q1);

            m_vertices.insert(m_vertices.end(), {a,b,c,a,c,d});
        }
    }
}

bool Renderer::initialize() {
    if (!initializeOpenGLFunctions()) {
        m_error = "OpenGL 3.3 Core functions initialization failed";
        return false;
    }

    QFile vertexFile(QStringLiteral(SHADER_DIR "/phong.vert"));
    QFile fragmentFile(QStringLiteral(SHADER_DIR "/phong.frag"));

    if (!vertexFile.open(QIODevice::ReadOnly | QIODevice::Text) ||
        !fragmentFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_error = "Cannot open shader files in " SHADER_DIR;
        return false;
    }

    if (!m_program.addShaderFromSourceCode(
            QOpenGLShader::Vertex, vertexFile.readAll())) {
        m_error = m_program.log();
        return false;
    }

    if (!m_program.addShaderFromSourceCode(
            QOpenGLShader::Fragment, fragmentFile.readAll())) {
        m_error = m_program.log();
        return false;
    }

    if (!m_program.link()) {
        m_error = m_program.log();
        return false;
    }

    buildScene();

    if (!m_vao.create() || !m_vbo.create()) {
        m_error = "Cannot create OpenGL VAO/VBO";
        return false;
    }

    m_vao.bind();
    m_vbo.bind();
    m_vbo.allocate(m_vertices.data(),
        int(m_vertices.size() * sizeof(Vertex)));

    const int stride = sizeof(Vertex);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,stride,
        reinterpret_cast<void*>(offsetof(Vertex,position)));

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,stride,
        reinterpret_cast<void*>(offsetof(Vertex,normal)));

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2,3,GL_FLOAT,GL_FALSE,stride,
        reinterpret_cast<void*>(offsetof(Vertex,color)));

    m_vao.release();
    m_vbo.release();

    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    m_ready = true;
    return true;
}

void Renderer::render(const QMatrix4x4& view,
    const QMatrix4x4& projection, const QVector3D& cameraPosition) {

    if (!m_ready) return;

    glClearColor(0.035f,0.04f,0.055f,1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    m_program.bind();
    m_program.setUniformValue("uView",view);
    m_program.setUniformValue("uProjection",projection);
    m_program.setUniformValue("uCameraPosition",cameraPosition);

    m_program.setUniformValue("uLight1Position",QVector3D(-1.0f,1.8f,1.2f));
    m_program.setUniformValue("uLight1Color",QVector3D(1.0f,0.92f,0.80f));
    m_program.setUniformValue("uLight2Position",QVector3D(1.5f,1.0f,-1.0f));
    m_program.setUniformValue("uLight2Color",QVector3D(0.35f,0.48f,1.0f));

    m_vao.bind();
    glDrawArrays(GL_TRIANGLES,0,GLsizei(m_vertices.size()));
    m_vao.release();

    m_program.release();
}

QString Renderer::errorString() const {
    return m_error;
}