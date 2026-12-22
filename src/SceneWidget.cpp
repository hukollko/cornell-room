#include "SceneWidget.h"
#include <QMouseEvent>
#include <QWheelEvent>
#include <QDebug>

SceneWidget::SceneWidget(QWidget* parent):QOpenGLWidget(parent) {
    setMinimumSize(640,480);
    setFocusPolicy(Qt::StrongFocus);
}
void SceneWidget::initializeGL() {
    if (!m_renderer.initialize())
        qCritical()<<"Renderer initialization failed:"<<m_renderer.errorString();
}
void SceneWidget::paintGL() {
    const float aspect=height()>0?float(width())/float(height()):1.0f;
    m_renderer.render(m_camera.viewMatrix(),m_camera.projectionMatrix(aspect),
                      m_camera.position(),m_scene);
}
void SceneWidget::setSecondLightX(double v){m_scene.secondLight().position.setX(float(v));update();}
void SceneWidget::setSecondLightY(double v){m_scene.secondLight().position.setY(float(v));update();}
void SceneWidget::setSecondLightZ(double v){m_scene.secondLight().position.setZ(float(v));update();}
void SceneWidget::setFrontWallVisible(bool v){m_scene.setFrontWallVisible(v);update();}
void SceneWidget::setSelectedObject(const QString& n){m_selectedObject=n;}
void SceneWidget::setSelectedWall(const QString& n){m_selectedWall=n;}
void SceneWidget::setSelectedObjectMirror(bool v){
    m_scene.setObjectReflectivity(m_selectedObject,v?0.92f:0.0f);update();
}
void SceneWidget::setSelectedObjectTransparency(bool v){
    m_scene.setObjectOpacity(m_selectedObject,v?0.38f:1.0f);update();
}
void SceneWidget::setSelectedWallMirror(bool v){
    m_scene.setWallReflectivity(m_selectedWall,v?0.95f:0.0f);update();
}
void SceneWidget::mousePressEvent(QMouseEvent* e){m_lastMouse=e->position().toPoint();}
void SceneWidget::mouseMoveEvent(QMouseEvent* e){
    const QPoint p=e->position().toPoint();
    if(e->buttons()&Qt::LeftButton){
        const QPoint d=p-m_lastMouse;
        m_camera.orbit(float(d.x()),float(d.y()));
        update();
    }
    m_lastMouse=p;
}
void SceneWidget::wheelEvent(QWheelEvent* e){m_camera.zoom(float(e->angleDelta().y()));update();}
