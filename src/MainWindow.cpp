#include "MainWindow.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QSlider>
#include <QLabel>
#include <QGroupBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGridLayout>
#include <QScrollArea>
#include <QPushButton>

MainWindow::MainWindow(QWidget* parent):QMainWindow(parent){
    setWindowTitle("Cornell Room - Qt Ray Tracing");
    resize(1360,850);
    auto* central=new QWidget;
    auto* root=new QHBoxLayout(central);
    view=new RenderWidget;
    root->addWidget(view,1);
    auto* scroll=new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setMinimumWidth(270);
    scroll->setMaximumWidth(330);
    auto* panel=new QWidget;
    auto* layout=new QVBoxLayout(panel);
    auto* heading=new QLabel("<h2>Cornell Room</h2><p>Учебная трассировка лучей на CPU<br>Qt Widgets · QImage · QPainter · QtConcurrent</p>");
    heading->setWordWrap(true);
    layout->addWidget(heading);
    auto* sceneGroup=new QGroupBox("Сцена и материалы");
    auto* sg=new QVBoxLayout(sceneGroup);
    auto* showBack=new QCheckBox("Показать заднюю стену"); showBack->setChecked(true);
    auto* showLeft=new QCheckBox("Показать левую (красную)"); showLeft->setChecked(true);
    auto* showRight=new QCheckBox("Показать правую (зелёную)"); showRight->setChecked(true);
    auto* showCeil=new QCheckBox("Показать потолок"); showCeil->setChecked(true);
    auto* showFloor=new QCheckBox("Показать пол"); showFloor->setChecked(true);
    auto* front=new QCheckBox("Показать переднюю стену");
    sg->addWidget(showBack); sg->addWidget(showLeft); sg->addWidget(showRight);
    sg->addWidget(showCeil); sg->addWidget(showFloor); sg->addWidget(front);
    auto* wall=new QComboBox;
    wall->addItem("Нет зеркальной стены",0);
    wall->addItem("Задняя стена",1);
    wall->addItem("Левая стена",2);
    wall->addItem("Правая стена",3);
    wall->addItem("Передняя стена",4);
    sg->addWidget(new QLabel("Зеркальная стена:"));
    sg->addWidget(wall);
    auto* cube1Mirror=new QCheckBox("Куб 1 - зеркальный");
    auto* cube1Glass=new QCheckBox("Куб 1 - прозрачный");
    auto* cube2Mirror=new QCheckBox("Куб 2 - зеркальный");
    auto* cube2Glass=new QCheckBox("Куб 2 - прозрачный");
    auto* sphere1Mirror=new QCheckBox("Сфера 1 - зеркальная");
    auto* sphere1Glass=new QCheckBox("Сфера 1 - прозрачная");
    auto* sphere2Mirror=new QCheckBox("Сфера 2 - зеркальная");
    auto* sphere2Glass=new QCheckBox("Сфера 2 - прозрачная");
    sg->addWidget(cube1Mirror); sg->addWidget(cube1Glass);
    sg->addWidget(cube2Mirror); sg->addWidget(cube2Glass);
    sg->addWidget(sphere1Mirror); sg->addWidget(sphere1Glass);
    sg->addWidget(sphere2Mirror); sg->addWidget(sphere2Glass);
    layout->addWidget(sceneGroup);
    auto* lightGroup=new QGroupBox("Второй источник света");
    auto* form=new QFormLayout(lightGroup);
    auto* lightOn=new QCheckBox("Второй источник: включить / выключить");
    lightOn->setChecked(true);
    auto makeSpin=[](double v){ auto* s=new QDoubleSpinBox; s->setRange(-3.0,3.0); s->setDecimals(2); s->setSingleStep(0.1); s->setValue(v); return s; };
    auto* lx=makeSpin(1.5); auto* ly=makeSpin(0.0); auto* lz=makeSpin(0.0);
    auto* power=new QDoubleSpinBox; power->setRange(0.0,3.0); power->setSingleStep(0.1); power->setValue(0.75);
    form->addRow(lightOn); form->addRow("X",lx); form->addRow("Y",ly); form->addRow("Z",lz); form->addRow("Интенсивность",power);
    layout->addWidget(lightGroup);
    auto* cameraGroup=new QGroupBox("Камера");
    auto* cf=new QFormLayout(cameraGroup);
    auto* yawS=new QSlider(Qt::Horizontal); yawS->setRange(-180,180); yawS->setValue(0);
    auto* pitchS=new QSlider(Qt::Horizontal); pitchS->setRange(-30,60); pitchS->setValue(0);
    auto* zoomS=new QDoubleSpinBox; zoomS->setRange(0.65,1.8); zoomS->setSingleStep(0.05); zoomS->setValue(1.0);
    cf->addRow("Поворот",yawS); cf->addRow("Наклон",pitchS); cf->addRow("Масштаб",zoomS);
    auto* pFront=new QPushButton("Спереди");
    auto* pRight=new QPushButton("Справа");
    auto* pLeft=new QPushButton("Слева");
    auto* pTop=new QPushButton("Сверху");
    auto* presetGrid=new QGridLayout();
    presetGrid->addWidget(pFront,0,0);
    presetGrid->addWidget(pRight,0,1);
    presetGrid->addWidget(pLeft,1,0);
    presetGrid->addWidget(pTop,1,1);
    cf->addRow("Виды",presetGrid);
    layout->addWidget(cameraGroup);
    auto* qualityGroup=new QGroupBox("Качество");
    auto* ql=new QFormLayout(qualityGroup);
    auto* q=new QComboBox;
    q->addItems({"Быстрое - 360x270","Среднее - 520x390","Высокое - 720x540"});
    q->setCurrentIndex(1);
    ql->addRow("Разрешение",q);
    layout->addWidget(qualityGroup);
    auto* renderButton=new QPushButton("Пересчитать изображение");
    auto* status=new QLabel("Готово");
    status->setWordWrap(true);
    layout->addWidget(renderButton);
    layout->addWidget(status);
    layout->addStretch(1);
    scroll->setWidget(panel);
    root->addWidget(scroll);
    setCentralWidget(central);
    auto schedule=[this,status]{ view->scene.applyOptions(); view->schedule(); status->setText("Изменения применены. Пересчёт сцены..."); };
    connect(front,&QCheckBox::toggled,this,[this,schedule](bool v){ view->scene.frontVisible=v; schedule(); });
    connect(showBack,&QCheckBox::toggled,this,[this,schedule](bool v){ view->scene.backVisible=v; schedule(); });
    connect(showLeft,&QCheckBox::toggled,this,[this,schedule](bool v){ view->scene.leftVisible=v; schedule(); });
    connect(showRight,&QCheckBox::toggled,this,[this,schedule](bool v){ view->scene.rightVisible=v; schedule(); });
    connect(showCeil,&QCheckBox::toggled,this,[this,schedule](bool v){ view->scene.ceilingVisible=v; schedule(); });
    connect(showFloor,&QCheckBox::toggled,this,[this,schedule](bool v){ view->scene.floorVisible=v; schedule(); });
    auto bindMaterial=[this,schedule](QCheckBox* m,QCheckBox* g,bool sphere,int index){
        connect(m,&QCheckBox::toggled,this,[this,schedule,sphere,index](bool v){ if(sphere) view->scene.spheres[index].mirror=v; else view->scene.boxes[index].mirror=v; schedule(); });
        connect(g,&QCheckBox::toggled,this,[this,schedule,sphere,index](bool v){ if(sphere) view->scene.spheres[index].transparent=v; else view->scene.boxes[index].transparent=v; schedule(); });
    };
    bindMaterial(cube1Mirror,cube1Glass,false,0);
    bindMaterial(cube2Mirror,cube2Glass,false,1);
    bindMaterial(sphere1Mirror,sphere1Glass,true,0);
    bindMaterial(sphere2Mirror,sphere2Glass,true,1);
    connect(wall,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this,schedule,wall](int){ view->scene.mirrorWall=wall->currentData().toInt(); schedule(); });
    connect(lightOn,&QCheckBox::toggled,this,[this,schedule](bool v){ view->scene.light2Enabled=v; schedule(); });
    connect(lx,QOverload<double>::of(&QDoubleSpinBox::valueChanged),this,[this,schedule](double v){ view->scene.light2.setX(float(v)); schedule(); });
    connect(ly,QOverload<double>::of(&QDoubleSpinBox::valueChanged),this,[this,schedule](double v){ view->scene.light2.setY(float(v)); schedule(); });
    connect(lz,QOverload<double>::of(&QDoubleSpinBox::valueChanged),this,[this,schedule](double v){ view->scene.light2.setZ(float(v)); schedule(); });
    connect(power,QOverload<double>::of(&QDoubleSpinBox::valueChanged),this,[this,schedule](double v){ view->scene.light2Power=float(v); schedule(); });
    connect(yawS,&QSlider::valueChanged,this,[this,schedule](int v){ view->yaw=float(v); schedule(); });
    connect(pitchS,&QSlider::valueChanged,this,[this,schedule](int v){ view->pitch=float(v); schedule(); });
    connect(zoomS,QOverload<double>::of(&QDoubleSpinBox::valueChanged),this,[this,schedule](double v){ view->zoom=float(v); schedule(); });
    connect(q,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this,schedule](int v){ view->quality=v; schedule(); });
    auto setView=[this,yawS,pitchS,showLeft,showRight,showCeil,schedule](int y,int p,bool hr,bool hl,bool hc){
        yawS->setValue(y); pitchS->setValue(p);
        if(hr) showRight->setChecked(false);
        if(hl) showLeft->setChecked(false);
        if(hc) showCeil->setChecked(false);
        view->yaw=float(y); view->pitch=float(p);
        schedule();
    };
    connect(pFront,&QPushButton::clicked,this,[setView]{ setView(0,0,false,false,false); });
    connect(pRight,&QPushButton::clicked,this,[setView]{ setView(90,0,true,false,false); });
    connect(pLeft,&QPushButton::clicked,this,[setView]{ setView(-90,0,false,true,false); });
    connect(pTop,&QPushButton::clicked,this,[setView]{ setView(0,55,false,false,true); });
    connect(renderButton,&QPushButton::clicked,this,[this,status]{ view->renderNow(); status->setText(QString("Рендер завершён за %1 мс").arg(view->elapsed)); });
    connect(&view->timer,&QTimer::timeout,this,[this,status]{ status->setText("Рендер завершён за "+QString::number(view->elapsed)+" мс"); });
    view->renderNow();
}
