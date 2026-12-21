#include "SceneWidget.h"
#include <QMouseEvent>
#include <QWheelEvent>
#include <QSurfaceFormat>
#include <QDebug>

SceneWidget::SceneWidget(QWidget* parent) : QOpenGLWidget(parent) {
    setMinimumSize(720,520);
    setFocusPolicy(Qt::StrongFocus);
}

void SceneWidget::initializeGL() {
    if (!m_renderer.initialize()) {
        qCritical() << "Renderer initialization failed:"
                    << m_renderer.errorString();
    }
}

void SceneWidget::resizeGL(int, int) {}

void SceneWidget::paintGL() {
    const float aspect = height() > 0
        ? float(width()) / float(height()) : 1.0f;

    m_renderer.render(
        m_camera.viewMatrix(),
        m_camera.projectionMatrix(aspect),
        m_camera.position()
    );
}

void SceneWidget::mousePressEvent(QMouseEvent* event) {
    m_lastMouse = event->position().toPoint();
}

void SceneWidget::mouseMoveEvent(QMouseEvent* event) {
    const QPoint current = event->position().toPoint();
    if (event->buttons() & Qt::LeftButton) {
        const QPoint delta = current - m_lastMouse;
        m_camera.orbit(float(delta.x()),float(delta.y()));
        update();
    }
    m_lastMouse = current;
}

void SceneWidget::wheelEvent(QWheelEvent* event) {
    m_camera.zoom(float(event->angleDelta().y()));
    update();
}