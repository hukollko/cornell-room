#pragma once
#include <QOpenGLWidget>
#include <QPoint>
#include "Camera.h"
#include "Renderer.h"

class QMouseEvent;
class QWheelEvent;

class SceneWidget : public QOpenGLWidget {
    Q_OBJECT
public:
    explicit SceneWidget(QWidget* parent=nullptr);

public slots:
    void setSecondLightX(double value);
    void setSecondLightY(double value);
    void setSecondLightZ(double value);
    void setFrontWallVisible(bool visible);
    void setSelectedObject(const QString& name);
    void setSelectedWall(const QString& name);
    void setSelectedObjectMirror(bool enabled);
    void setSelectedObjectTransparency(bool enabled);
    void setSelectedWallMirror(bool enabled);

protected:
    void initializeGL() override;
    void paintGL() override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    Camera m_camera;
    Renderer m_renderer;
    Scene m_scene;
    QPoint m_lastMouse;
    QString m_selectedObject="Sphere 1";
    QString m_selectedWall="Back wall";
};
