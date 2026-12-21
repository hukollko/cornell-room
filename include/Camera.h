#pragma once
#include <QMatrix4x4>
#include <QVector3D>

class Camera {
public:
    Camera();
    QMatrix4x4 viewMatrix() const;
    QMatrix4x4 projectionMatrix(float aspect) const;
    void orbit(float dx, float dy);
    void zoom(float delta);
    QVector3D position() const;

private:
    float m_yaw = 35.0f;
    float m_pitch = 18.0f;
    float m_distance = 8.5f;
};