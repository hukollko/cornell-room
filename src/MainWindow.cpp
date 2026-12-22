#include "MainWindow.h"
#include "SceneWidget.h"
#include <QWidget>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QGroupBox>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QComboBox>

MainWindow::MainWindow(QWidget* parent):QMainWindow(parent) {
    setWindowTitle("Cornell Room - OpenGL");
    resize(1280,820);
    auto* central=new QWidget(this);
    auto* root=new QHBoxLayout(central);
    auto* scene=new SceneWidget(central);
    auto* panel=new QWidget(central);
    panel->setMaximumWidth(290);
    auto* controls=new QVBoxLayout(panel);

    auto* title=new QLabel(
        "Cornell Room\nЛКМ — вращение камеры\nКолесо — масштаб",panel);
    title->setWordWrap(true);
    controls->addWidget(title);

    auto* wallToggle=new QCheckBox("Показать переднюю стену",panel);
    wallToggle->setChecked(false);
    controls->addWidget(wallToggle);

    auto* lightGroup=new QGroupBox("Источник света №2",panel);
    auto* lightLayout=new QVBoxLayout(lightGroup);
    auto addCoordinate=[lightLayout,lightGroup](const QString& label,double initial){
        auto* row=new QWidget(lightGroup);
        auto* layout=new QHBoxLayout(row);
        layout->setContentsMargins(0,0,0,0);
        layout->addWidget(new QLabel(label,row));
        auto* spin=new QDoubleSpinBox(row);
        spin->setRange(-4.0,4.0);
        spin->setSingleStep(0.1);
        spin->setDecimals(2);
        spin->setValue(initial);
        layout->addWidget(spin);
        lightLayout->addWidget(row);
        return spin;
    };
    auto* x=addCoordinate("X",1.5);
    auto* y=addCoordinate("Y",-1.8);
    auto* z=addCoordinate("Z",-1.0);
    controls->addWidget(lightGroup);

    auto* objectGroup=new QGroupBox("Материал объекта",panel);
    auto* objectLayout=new QVBoxLayout(objectGroup);
    auto* objectChoice=new QComboBox(objectGroup);
    objectChoice->addItems({"Cube 1","Cube 2","Sphere 1","Sphere 2"});
    auto* objectMirror=new QCheckBox("Зеркальное отражение",objectGroup);
    auto* objectTransparent=new QCheckBox("Прозрачность",objectGroup);
    objectLayout->addWidget(new QLabel("Объект:",objectGroup));
    objectLayout->addWidget(objectChoice);
    objectLayout->addWidget(objectMirror);
    objectLayout->addWidget(objectTransparent);
    controls->addWidget(objectGroup);

    auto* wallGroup=new QGroupBox("Зеркальная стена",panel);
    auto* wallLayout=new QVBoxLayout(wallGroup);
    auto* wallChoice=new QComboBox(wallGroup);
    wallChoice->addItems({"Back wall","Left wall","Right wall","Floor","Ceiling"});
    auto* wallMirror=new QCheckBox("Сделать стену отражающей",wallGroup);
    wallLayout->addWidget(wallChoice);
    wallLayout->addWidget(wallMirror);
    controls->addWidget(wallGroup);

    controls->addStretch(1);
    root->addWidget(scene,1);
    root->addWidget(panel);

    connect(wallToggle,&QCheckBox::toggled,scene,&SceneWidget::setFrontWallVisible);
    connect(x,qOverload<double>(&QDoubleSpinBox::valueChanged),scene,&SceneWidget::setSecondLightX);
    connect(y,qOverload<double>(&QDoubleSpinBox::valueChanged),scene,&SceneWidget::setSecondLightY);
    connect(z,qOverload<double>(&QDoubleSpinBox::valueChanged),scene,&SceneWidget::setSecondLightZ);
    connect(objectChoice,&QComboBox::currentTextChanged,scene,&SceneWidget::setSelectedObject);
    connect(objectMirror,&QCheckBox::toggled,scene,&SceneWidget::setSelectedObjectMirror);
    connect(objectTransparent,&QCheckBox::toggled,scene,&SceneWidget::setSelectedObjectTransparency);
    connect(wallChoice,&QComboBox::currentTextChanged,scene,&SceneWidget::setSelectedWall);
    connect(wallMirror,&QCheckBox::toggled,scene,&SceneWidget::setSelectedWallMirror);

    setCentralWidget(central);
}
