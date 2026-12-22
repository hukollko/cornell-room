#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QImage>
#include <QPainter>
#include <QPushButton>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QSlider>
#include <QLabel>
#include <QGroupBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGridLayout>
#include <QScrollArea>
#include <QElapsedTimer>
#include <QTimer>
#include <QVector3D>
#include <QtMath>
#include <QtConcurrent>
#include <algorithm>
#include <vector>
#include <cmath>

// Модель Уиттеда (Лекция 13): I = ka*La*C + kd*Ld*C + ks*Ls + kr*Lr + kt*Lt
// Обратная трассировка лучей, рекурсия до глубины 3, тени, indirect light.

struct Ray { QVector3D o, d; };
struct Material {
    QVector3D color;
    float reflectivity = 0.0f;   // kr
    float opacity = 1.0f;        // kt (прозрачность)
    float ior = 1.45f;
    float shininess = 48.0f;     // ks
};
struct Hit {
    float t = 1e30f;
    QVector3D p, n;
    Material m;
    bool found = false;
};
struct Sphere { QVector3D c; float r; Material m; bool enabled=true; bool mirror=false; bool transparent=false; };
struct Box { QVector3D lo,hi; Material m; bool enabled=true; bool mirror=false; bool transparent=false; };
struct Rect { int axis; float k,a0,a1,b0,b1; QVector3D normal; Material m; bool enabled=true; bool cameraVisible=true; int wallId=-1; };

static float clamp01(float x){ return std::max(0.0f,std::min(1.0f,x)); }
static QVector3D mul(const QVector3D&a,const QVector3D&b){ return {a.x()*b.x(),a.y()*b.y(),a.z()*b.z()}; }
static QVector3D reflectVec(const QVector3D&d,const QVector3D&n){ return d-2.0f*QVector3D::dotProduct(d,n)*n; }
static QVector3D refractVec(const QVector3D&d,const QVector3D&n,float eta){
    float cosi=clamp01(-QVector3D::dotProduct(d,n));
    float k=1.0f-eta*eta*(1.0f-cosi*cosi);
    if(k<0.0f) return reflectVec(d,n);
    return eta*d+(eta*cosi-std::sqrt(k))*n;
}
static QVector3D safeNorm(QVector3D v){ if(v.lengthSquared()<1e-12f) return {0,1,0}; v.normalize(); return v; }

class RayScene {
public:
    std::vector<Sphere> spheres;
    std::vector<Box> boxes;
    std::vector<Rect> walls;
    QVector3D light1{0.0f,2.65f,-1.5f};
    QVector3D light2{1.5f,0.0f,0.0f};
    float light2Power=0.75f;
    bool light2Enabled=true;
    bool frontVisible=false;
    bool backVisible=true;
    bool leftVisible=true;
    bool rightVisible=true;
    bool ceilingVisible=true;
    bool floorVisible=true;
    int mirrorWall=0;

    RayScene(){ reset(); }
    void reset(){
        spheres.clear(); boxes.clear(); walls.clear();
        Material white{{0.76f,0.76f,0.72f},0,1,1.45f,35};
        Material red{{0.72f,0.075f,0.055f},0,1,1.45f,35};
        Material green{{0.08f,0.52f,0.16f},0,1,1.45f,35};
        Material floor{{0.68f,0.68f,0.64f},0,1,1.45f,35};
        walls.push_back({1,-3.0f,-3,3,-4,2,{0,1,0},floor,true,true,6});
        walls.push_back({1, 3.0f,-3,3,-4,2,{0,-1,0},white,true,true,5});
        walls.push_back({2,-4.0f,-3,3,-3,3,{0,0,1},white,true,true,1});
        walls.push_back({0,-3.0f,-3,3,-4,2,{1,0,0},red,true,true,2});
        walls.push_back({0, 3.0f,-3,3,-4,2,{-1,0,0},green,true,true,3});
        walls.push_back({2, 2.0f,-3,3,-3,3,{0,0,-1},white,false,true,4});
        Material boxA{{0.78f,0.66f,0.42f},0,1,1.45f,42};
        Material boxB{{0.62f,0.68f,0.78f},0,1,1.45f,42};
        boxes.push_back({{-1.85f,-3.0f,-2.35f},{-0.45f,-1.15f,-0.95f},boxA,true});
        boxes.push_back({{0.35f,-3.0f,-1.25f},{1.55f,-0.75f,0.05f},boxB,true});
        Material glass{{0.76f,0.88f,0.98f},0.0f,1.0f,1.48f,90};
        Material purple{{0.72f,0.22f,0.66f},0.0f,1.0f,1.45f,64};
        spheres.push_back({{-1.45f,-2.55f,0.55f},0.43f,purple,true});
        spheres.push_back({{1.45f,-2.48f,-2.0f},0.50f,glass,true});
    }

    bool intersectRect(const Ray&r,const Rect&q,Hit&h) const {
        if(!q.enabled) return false;
        float denom=q.axis==0?r.d.x():(q.axis==1?r.d.y():r.d.z());
        if(std::abs(denom)<1e-7f) return false;
        float origin=q.axis==0?r.o.x():(q.axis==1?r.o.y():r.o.z());
        float t=(q.k-origin)/denom;
        if(t<0.001f||t>=h.t) return false;
        QVector3D p=r.o+t*r.d;
        float a=q.axis==0?p.y():p.x();
        float b=q.axis==2?p.y():p.z();
        if(q.axis==1){a=p.x();b=p.z();}
        if(a<q.a0||a>q.a1||b<q.b0||b>q.b1) return false;
        h={t,p,q.normal,q.m,true}; return true;
    }
    bool intersectBox(const Ray&r,const Box&b,Hit&h) const {
        if(!b.enabled) return false;
        float tmin=-1e30f,tmax=1e30f; QVector3D nmin,nmax;
        for(int axis=0;axis<3;++axis){
            float o=axis==0?r.o.x():(axis==1?r.o.y():r.o.z());
            float d=axis==0?r.d.x():(axis==1?r.d.y():r.d.z());
            float lo=axis==0?b.lo.x():(axis==1?b.lo.y():b.lo.z());
            float hi=axis==0?b.hi.x():(axis==1?b.hi.y():b.hi.z());
            if(std::abs(d)<1e-8f){ if(o<lo||o>hi) return false; continue; }
            float t1=(lo-o)/d,t2=(hi-o)/d; QVector3D n1,n2;
            if(axis==0){n1={-1,0,0};n2={1,0,0};}
            if(axis==1){n1={0,-1,0};n2={0,1,0};}
            if(axis==2){n1={0,0,-1};n2={0,0,1};}
            if(t1>t2){std::swap(t1,t2);std::swap(n1,n2);}
            if(t1>tmin){tmin=t1;nmin=n1;}
            if(t2<tmax){tmax=t2;nmax=n2;}
            if(tmin>tmax) return false;
        }
        float t=tmin>0.001f?tmin:tmax;
        if(t<0.001f||t>=h.t) return false;
        h={t,r.o+t*r.d,t==tmin?nmin:nmax,b.m,true}; return true;
    }
    bool intersectSphere(const Ray&r,const Sphere&s,Hit&h) const {
        if(!s.enabled) return false;
        QVector3D oc=r.o-s.c;
        float a=QVector3D::dotProduct(r.d,r.d);
        float b=2*QVector3D::dotProduct(oc,r.d);
        float c=QVector3D::dotProduct(oc,oc)-s.r*s.r;
        float disc=b*b-4*a*c;
        if(disc<0) return false;
        float t=(-b-std::sqrt(disc))/(2*a);
        if(t<0.001f) t=(-b+std::sqrt(disc))/(2*a);
        if(t<0.001f||t>=h.t) return false;
        QVector3D p=r.o+t*r.d;
        h={t,p,safeNorm(p-s.c),s.m,true}; return true;
    }
    // skipHidden=true - лучи камеры/отражения/преломления: скрытые стены невидимы.
    // Теневые и bounce-лучи (skipHidden=false) видят ВСЕ стены:
    // тени и color bleeding от скрытых стен сохраняются (Лекция 13, слайды 26-33, 15-16).
    Hit closest(const Ray&r,bool skipHidden=false) const {
        Hit h;
        for(const auto&w:walls) if(!(skipHidden&&!w.cameraVisible)) intersectRect(r,w,h);
        for(const auto&b:boxes) intersectBox(r,b,h);
        for(const auto&s:spheres) intersectSphere(r,s,h);
        return h;
    }
    // Returns light transmission 1.0 (clear) .. opacity (blocked by transparent) .. 0 (blocked)
    float shadowed(const QVector3D&p,const QVector3D&normal,const QVector3D&light) const {
        QVector3D delta=light-p; float dist=delta.length();
        if(dist<1e-5f) return 1.0f;
        QVector3D d=delta/dist;
        float side=QVector3D::dotProduct(normal,d)>=0.0f?1.0f:-1.0f;
        QVector3D origin=p+normal*(side*0.012f)+d*0.002f;
        Hit h=closest(Ray{origin,d});
        if(!h.found||h.t>=dist-0.015f) return 1.0f;
        return clamp01(h.m.opacity);
    }
    QVector3D indirectLight(const Hit&surface,const QVector3D&normal) const {
        QVector3D n=normal;
        QVector3D helper=std::abs(n.y())<0.9f?QVector3D(0,1,0):QVector3D(1,0,0);
        QVector3D tangent=safeNorm(QVector3D::crossProduct(helper,n));
        QVector3D bitangent=safeNorm(QVector3D::crossProduct(n,tangent));
        QVector3D bounced(0,0,0);
        for(int i=0;i<8;++i){
            float ang=6.2831853f*i/8.0f;
            QVector3D dir=safeNorm(n*0.86f+tangent*(0.42f*qCos(ang))+bitangent*(0.42f*qSin(ang)));
            Ray bounceRay{surface.p+n*0.014f+dir*0.002f,dir};
            Hit other=closest(bounceRay);
            if(!other.found) continue;
            QVector3D on=other.n;
            if(QVector3D::dotProduct(on,-dir)<0.0f) on=-on;
            float receiver=std::max(0.0f,QVector3D::dotProduct(n,dir));
            float emitter=std::max(0.0f,QVector3D::dotProduct(on,-dir));
            bounced+=mul(surface.m.color,other.m.color)*(0.20f*receiver*emitter);
        }
        return bounced/8.0f;
    }
    QVector3D shade(const Ray&ray,int depth,bool skipHidden=false) const {
        Hit h=closest(ray,skipHidden);
        if(!h.found) return {0.018f,0.022f,0.035f};
        QVector3D n=h.n;
        QVector3D view=-ray.d;
        if(QVector3D::dotProduct(n,view)<0.0f) n=-n;
        QVector3D base=h.m.color;
        QVector3D result=base*0.035f;
        result+=indirectLight(h,n);
        auto illuminate=[&](QVector3D lp,QVector3D lc,float power,float radius){
            QVector3D delta=lp-h.p; float dist=delta.length();
            if(dist<1e-5f) return;
            QVector3D l=delta/dist;
            float ndl=std::max(0.0f,QVector3D::dotProduct(n,l));
            if(ndl<=0.0f) return;
            QVector3D helper=std::abs(l.y())<0.9f?QVector3D(0,1,0):QVector3D(1,0,0);
            QVector3D axisA=safeNorm(QVector3D::crossProduct(l,helper));
            QVector3D axisB=safeNorm(QVector3D::crossProduct(l,axisA));
            float vis=0.0f;
            for(int i=0;i<3;++i)for(int j=0;j<3;++j){
                float ox=(i-1)*0.6f, oy=(j-1)*0.6f;
                QVector3D sl=lp+axisA*(ox*radius)+axisB*(oy*radius);
                vis+=(1.0f/9.0f)*shadowed(h.p,n,sl);
            }
            if(vis<=0.0f) return;
            float att=power/(1.0f+0.12f*dist+0.035f*dist*dist);
            QVector3D diffuse=base*(ndl*att*vis);
            QVector3D halfv=safeNorm(l+view);
            float spec=std::pow(std::max(0.0f,QVector3D::dotProduct(n,halfv)),h.m.shininess)*0.16f*vis;
            result+=mul(diffuse+QVector3D(spec,spec,spec),lc);
        };
        illuminate(light1,{1.0f,0.94f,0.82f},7.5f,0.16f);
        if(light2Enabled) illuminate(light2,{0.52f,0.68f,1.0f},light2Power,0.12f);
        if(depth<3){
            // Whitted (Lecture 13, slide 37): I = local*(1-kr-kt) + kr*Lr + kt*Lt
            // Normal must face the incoming ray side, NOT the camera.
            bool entering = QVector3D::dotProduct(ray.d,h.n) <= 0.0f;
            QVector3D nR = entering ? h.n : -h.n;
            float kr=h.m.reflectivity;
            float kt=(h.m.opacity<1.0f)? (1.0f-h.m.opacity) : 0.0f;
            if(kt>0.001f) kr=std::max(kr,0.08f); // Fresnel-ish glint on glass
            float s=kr+kt; if(s>1.0f){kr/=s;kt/=s;}
            if(s>0.001f){
                QVector3D local=result;
                result=local*(1.0f-kr-kt);
                if(kr>0.001f){
                    Ray rr{h.p+nR*0.004f,safeNorm(reflectVec(ray.d,nR))};
                    result+=shade(rr,depth+1,true)*kr;
                }
                if(kt>0.001f){
                    float eta = entering ? (1.0f/h.m.ior) : h.m.ior;
                    QVector3D td=refractVec(ray.d,nR,eta);
                    Ray tr{h.p-nR*0.004f,safeNorm(td)};
                    result+=mul(shade(tr,depth+1,true),base)*kt;
                }
            }
        }
        return result;
    }
    void applyOptions(){
        for(auto&s:spheres){ s.m.reflectivity=s.mirror?0.88f:0.0f; s.m.opacity=s.transparent?0.45f:1.0f; }
        for(auto&b:boxes){ b.m.reflectivity=b.mirror?0.85f:0.0f; b.m.opacity=b.transparent?0.55f:1.0f; }
        for(auto&w:walls){
            bool vis=true;
            if(w.wallId==1) vis=backVisible;
            else if(w.wallId==2) vis=leftVisible;
            else if(w.wallId==3) vis=rightVisible;
            else if(w.wallId==4) vis=frontVisible;
            else if(w.wallId==5) vis=ceilingVisible;
            else if(w.wallId==6) vis=floorVisible;
            w.enabled=true;
            w.cameraVisible=vis;
            w.m.reflectivity=(w.wallId==mirrorWall&&mirrorWall!=0)?0.82f:0.0f;
        }
    }
};

class RenderWidget : public QWidget {
    Q_OBJECT
public:
    explicit RenderWidget(QWidget* p=nullptr):QWidget(p){
        setMinimumSize(420,320);
        setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
        timer.setSingleShot(true);
        timer.setInterval(120);
        connect(&timer,&QTimer::timeout,this,[this]{renderNow();});
        renderNow();
    }
    RayScene scene;
    float yaw=0.0f,pitch=0.0f,zoom=1.0f;
    int quality=1;
    QImage image;
    QTimer timer;
    int elapsed=0;
    void schedule(){ timer.start(); }

    struct RenderParams {
        const RayScene* scene;
        QVector3D camera,forward,right,up;
        float scale,aspect;
        int W,H;
    };
    static std::vector<QRgb> renderRow(const std::pair<int,RenderParams*>& args){
        int y=args.first; const RenderParams* p=args.second;
        std::vector<QRgb> line(p->W);
        for(int x=0;x<p->W;++x){
            float u=(2.0f*(x+0.5f)/p->W-1.0f)*p->aspect*p->scale;
            float v=(1.0f-2.0f*(y+0.5f)/p->H)*p->scale;
            Ray r{p->camera,safeNorm(p->forward+p->right*u+p->up*v)};
            QVector3D c=p->scene->shade(r,0,true);
            c.setX(std::pow(clamp01(c.x()/(1.0f+c.x())),1.0f/2.2f));
            c.setY(std::pow(clamp01(c.y()/(1.0f+c.y())),1.0f/2.2f));
            c.setZ(std::pow(clamp01(c.z()/(1.0f+c.z())),1.0f/2.2f));
            line[x]=qRgb(int(c.x()*255),int(c.y()*255),int(c.z()*255));
        }
        return line;
    }
    void renderNow(){
        QElapsedTimer clock; clock.start();
        const float scaleQ=quality==0?0.65f:(quality==1?1.0f:1.35f);
        const float fitScale=std::min(float(width())/4.0f,float(height())/3.0f);
        const int W=std::max(360,int(4.0f*fitScale*scaleQ));
        const int H=std::max(270,int(3.0f*fitScale*scaleQ));
        image=QImage(W,H,QImage::Format_RGB32);
        QVector3D target(0.0f,-1.0f,-1.0f);
        float dist=9.5f/zoom;
        float cy=qCos(qDegreesToRadians(yaw)), sy=qSin(qDegreesToRadians(yaw));
        float cp=qCos(qDegreesToRadians(pitch)), sp=qSin(qDegreesToRadians(pitch));
        QVector3D camera=target+QVector3D(sy*cp,sp,cy*cp)*dist;
        QVector3D forward=safeNorm(target-camera);
        QVector3D right=safeNorm(QVector3D::crossProduct(forward,{0,1,0}));
        QVector3D up=safeNorm(QVector3D::crossProduct(right,forward));
        float fov=qDegreesToRadians(43.0f);
        float scale=std::tan(fov*0.5f);
        float aspect=float(W)/H;
        scene.applyOptions();
        RenderParams params{&scene,camera,forward,right,up,scale,aspect,W,H};
        std::vector<std::pair<int,RenderParams*>> tasks;
        tasks.reserve(H);
        for(int y=0;y<H;++y) tasks.push_back({y,&params});
        auto results=QtConcurrent::blockingMapped(tasks,[&](const std::pair<int,RenderParams*>& a){return renderRow(a);});
        for(int y=0;y<H;++y){
            QRgb* line=reinterpret_cast<QRgb*>(image.scanLine(y));
            std::copy(results[y].begin(),results[y].end(),line);
        }
        elapsed=clock.elapsed();
        update();
    }
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::SmoothPixmapTransform,true);
        p.fillRect(rect(),QColor(18,20,27));
        if(!image.isNull()){
            QSize target=image.size();
            target.scale(size(),Qt::KeepAspectRatio);
            QRect dst(QPoint((width()-target.width())/2,(height()-target.height())/2),target);
            p.drawImage(dst,image);
        }
    }
};

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(){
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
private:
    RenderWidget* view=nullptr;
};

int main(int argc,char** argv){
    QApplication app(argc,argv);
    MainWindow window;
    window.show();
    return app.exec();
}
#include "main.moc"
