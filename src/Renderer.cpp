#include "Renderer.h"
#include <QFile>
#include <algorithm>

bool Renderer::initialize() {
    if (!initializeOpenGLFunctions()) {
        m_error="OpenGL 3.3 Core initialization failed";
        return false;
    }
    QFile vf(QStringLiteral(SHADER_DIR "/phong.vert"));
    QFile ff(QStringLiteral(SHADER_DIR "/phong.frag"));
    if (!vf.open(QIODevice::ReadOnly|QIODevice::Text) ||
        !ff.open(QIODevice::ReadOnly|QIODevice::Text)) {
        m_error="Cannot open GLSL shader files";
        return false;
    }
    if (!m_program.addShaderFromSourceCode(QOpenGLShader::Vertex,vf.readAll()) ||
        !m_program.addShaderFromSourceCode(QOpenGLShader::Fragment,ff.readAll()) ||
        !m_program.link()) {
        m_error=m_program.log();
        return false;
    }
    if (!m_vao.create() || !m_vbo.create()) {
        m_error="Cannot create VAO/VBO";
        return false;
    }
    m_vao.bind(); m_vbo.bind();
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),
        reinterpret_cast<void*>(offsetof(Vertex,position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),
        reinterpret_cast<void*>(offsetof(Vertex,normal)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),
        reinterpret_cast<void*>(offsetof(Vertex,color)));
    m_vao.release(); m_vbo.release();
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    m_ready=true;
    return true;
}

void Renderer::render(const QMatrix4x4& view,const QMatrix4x4& projection,
    const QVector3D& cameraPosition,const Scene& scene) {
    if (!m_ready) return;
    m_vertices.clear(); m_ranges.clear();

    for (const SceneObject& object:scene.objects()) {
        if (!object.enabled) continue;
        DrawRange range;
        range.first=int(m_vertices.size());
        range.count=int(object.vertices.size());
        range.object=&object;
        QVector3D center;
        for (const Vertex& v:object.vertices) center+=v.position;
        if (!object.vertices.empty()) center/=float(object.vertices.size());
        range.distanceSquared=(center-cameraPosition).lengthSquared();
        m_vertices.insert(m_vertices.end(),object.vertices.begin(),object.vertices.end());
        m_ranges.push_back(range);
    }

    glClearColor(0.035f,0.04f,0.055f,1.0f);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    if (m_vertices.empty()) return;

    m_vao.bind(); m_vbo.bind();
    m_vbo.allocate(m_vertices.data(),int(m_vertices.size()*sizeof(Vertex)));
    m_program.bind();
    m_program.setUniformValue("uView",view);
    m_program.setUniformValue("uProjection",projection);
    m_program.setUniformValue("uCameraPosition",cameraPosition);

    const QVector3D light1Position(-1.8f,-3.4f,1.4f);
    const QVector3D light1Color(1.0f,0.92f,0.80f);
    const Light& light2=scene.secondLight();
    m_program.setUniformValue("uLight1Position",light1Position);
    m_program.setUniformValue("uLight1Color",light1Color);
    m_program.setUniformValue("uLight2Position",light2.position);
    m_program.setUniformValue("uLight2Color",light2.color*light2.intensity);
    m_program.setUniformValue("uLight1Attenuation",QVector3D(1.0f,0.10f,0.045f));
    m_program.setUniformValue("uLight2Attenuation",
        QVector3D(light2.constant,light2.linear,light2.quadratic));

    auto drawObject=[&](const DrawRange& range) {
        const Material& m=range.object->material;
        m_program.setUniformValue("uMaterialAmbient",m.ambient);
        m_program.setUniformValue("uMaterialDiffuse",m.diffuse);
        m_program.setUniformValue("uMaterialSpecular",m.specular);
        m_program.setUniformValue("uShininess",m.shininess);
        m_program.setUniformValue("uReflectivity",m.reflectivity);
        m_program.setUniformValue("uOpacity",m.opacity);
        glDrawArrays(GL_TRIANGLES,range.first,range.count);
    };

    // Непрозрачные поверхности первыми.
    for (const DrawRange& r:m_ranges)
        if (r.object->material.opacity>=0.999f) drawObject(r);

    // Прозрачные поверхности от дальних к ближним.
    std::vector<DrawRange> transparent;
    for (const DrawRange& r:m_ranges)
        if (r.object->material.opacity<0.999f) transparent.push_back(r);
    std::sort(transparent.begin(),transparent.end(),
        [](const DrawRange& a,const DrawRange& b) {
            return a.distanceSquared>b.distanceSquared;
        });
    glDepthMask(GL_FALSE);
    for (const DrawRange& r:transparent) drawObject(r);
    glDepthMask(GL_TRUE);

    m_program.release(); m_vbo.release(); m_vao.release();
}

QString Renderer::errorString() const { return m_error; }
