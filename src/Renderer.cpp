#include "Renderer.h"
#include <QPainter>
#include <QtMath>
#include <QtConcurrent>
#include <algorithm>

static float clamp01(float x){ return std::max(0.0f,std::min(1.0f,x)); }
static QVector3D safeNorm(QVector3D v){ if(v.lengthSquared()<1e-12f) return {0,1,0}; v.normalize(); return v; }

RenderWidget::RenderWidget(QWidget* parent):QWidget(parent){
    setMinimumSize(420,320);
    setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
    timer.setSingleShot(true);
    timer.setInterval(120);
    connect(&timer,&QTimer::timeout,this,[this]{renderNow();});
    renderNow();
}

void RenderWidget::schedule(){ timer.start(); }

std::vector<QRgb> RenderWidget::renderRow(const std::pair<int,RenderParams*>& args){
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

void RenderWidget::renderNow(){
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
    auto results=QtConcurrent::blockingMapped(tasks,[](const std::pair<int,RenderParams*>& a){return renderRow(a);});
    for(int y=0;y<H;++y){
        QRgb* line=reinterpret_cast<QRgb*>(image.scanLine(y));
        std::copy(results[y].begin(),results[y].end(),line);
    }
    elapsed=clock.elapsed();
    update();
}

void RenderWidget::paintEvent(QPaintEvent*){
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
