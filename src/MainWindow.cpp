#include "MainWindow.h"
#include "SceneWidget.h"
#include <QWidget>
#include <QVBoxLayout>
#include <QLabel>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Cornell Room - OpenGL");
    resize(1100,760);

    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);

    auto* title = new QLabel(
        "Cornell Room | ЛКМ — вращение камеры | Колесо — масштаб",
        central
    );

    auto* scene = new SceneWidget(central);

    layout->addWidget(title);
    layout->addWidget(scene,1);

    setCentralWidget(central);
}