#pragma once
#include <QMainWindow>
#include "Renderer.h"

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    RenderWidget* view = nullptr;
};
