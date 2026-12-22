#pragma once
#include <QWidget>
#include <QImage>
#include <QTimer>
#include <vector>
#include "Scene.h"

class RenderWidget : public QWidget {
    Q_OBJECT
public:
    explicit RenderWidget(QWidget* parent = nullptr);

    RayScene scene;
    float yaw = 0.0f, pitch = 0.0f, zoom = 1.0f;
    int quality = 1;
    QImage image;
    QTimer timer;
    int elapsed = 0;

    void schedule();
    void renderNow();

protected:
    void paintEvent(QPaintEvent*) override;

private:
    struct RenderParams {
        const RayScene* scene;
        QVector3D camera, forward, right, up;
        float scale, aspect;
        int W, H;
    };
    static std::vector<QRgb> renderRow(const std::pair<int, RenderParams*>& args);
};
