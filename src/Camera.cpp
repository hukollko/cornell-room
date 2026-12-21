#include "Camera.h"
#include <QtMath>

Camera::Camera() {}

QVector3D Camera::position() const {
    const float yaw = qDegreesToRadians(m_yaw);
    const float pitch = qDegreesToRadians(m_pitch);
    return QVector3D(
        m_distance * qCos(pitch) * qSin(yaw),
        m_distance * qSin(pitch),
        m_distance * qCos(pitch) * qCos(yaw)
    );
}

QMatrix4x4 Camera::viewMatrix() const {
    QMatrix4x4 view;
    view.lookAt(position(), QVector3D(0, 0, 0), QVector3D(0, 1, 0));
    return view;
}

QMatrix4x4 Camera::projectionMatrix(float aspect) const {
    QMatrix4x4 projection;
    projection.perspective(45.0f, aspect, 0.1f, 100.0f);
    return projection;
}

void Camera::orbit(float dx, float dy) {
    m_yaw += dx * 0.45f;
    m_pitch += dy * 0.45f;
    m_pitch = qBound(-80.0f, m_pitch, 80.0f);
}

void Camera::zoom(float delta) {
    m_distance -= delta * 0.01f;
    m_distance = qBound(3.0f, m_distance, 20.0f);
}