#pragma once
#include <QOpenGLWidget>
#include <QPoint>
#include "Camera.h"
#include "Renderer.h"

class SceneWidget : public QOpenGLWidget {
    Q_OBJECT
public:
    explicit SceneWidget(QWidget* parent = nullptr);

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    Camera m_camera;
    Renderer m_renderer;
    QPoint m_lastMouse;
};