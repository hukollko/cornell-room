#include "Scene.h"
#include <QtMath>
#include <algorithm>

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

RayScene::RayScene(){ reset(); }

void RayScene::reset(){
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

bool RayScene::intersectRect(const Ray&r,const Rect&q,Hit&h) const {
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

bool RayScene::intersectBox(const Ray&r,const Box&b,Hit&h) const {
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

bool RayScene::intersectSphere(const Ray&r,const Sphere&s,Hit&h) const {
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

Hit RayScene::closest(const Ray&r,bool primary) const {
    Hit h;
    for(const auto&w:walls) if(!(primary&&!w.cameraVisible)) intersectRect(r,w,h);
    for(const auto&b:boxes) intersectBox(r,b,h);
    for(const auto&s:spheres) intersectSphere(r,s,h);
    return h;
}

bool RayScene::shadowed(const QVector3D&p,const QVector3D&normal,const QVector3D&light) const {
    QVector3D delta=light-p; float dist=delta.length();
    if(dist<1e-5f) return false;
    QVector3D d=delta/dist;
    float side=QVector3D::dotProduct(normal,d)>=0.0f?1.0f:-1.0f;
    QVector3D origin=p+normal*(side*0.012f)+d*0.002f;
    Hit h=closest(Ray{origin,d});
    return h.found&&h.t<dist-0.015f;
}

QVector3D RayScene::indirectLight(const Hit&surface,const QVector3D&normal) const {
    QVector3D n=normal;
    QVector3D helper=std::abs(n.y())<0.9f?QVector3D(0,1,0):QVector3D(1,0,0);
    QVector3D tangent=safeNorm(QVector3D::crossProduct(helper,n));
    QVector3D bitangent=safeNorm(QVector3D::crossProduct(n,tangent));
    QVector3D bounced(0,0,0);
    for(int i=0;i<16;++i){
        float ang=6.2831853f*i/16.0f;
        float tilt=(i%2)?0.52f:0.30f;
        QVector3D dir=safeNorm(n*0.90f+tangent*(tilt*qCos(ang))+bitangent*(tilt*qSin(ang)));
        Ray bounceRay{surface.p+n*0.014f+dir*0.002f,dir};
        Hit other=closest(bounceRay);
        if(!other.found) continue;
        QVector3D on=other.n;
        if(QVector3D::dotProduct(on,-dir)<0.0f) on=-on;
        float receiver=std::max(0.0f,QVector3D::dotProduct(n,dir));
        float emitter=std::max(0.0f,QVector3D::dotProduct(on,-dir));
        bounced+=mul(surface.m.color,other.m.color)*(0.10f*receiver*emitter);
    }
    return bounced/16.0f;
}

QVector3D RayScene::shade(const Ray&ray,int depth,bool primary) const {
    Hit h=closest(ray,primary);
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
            if(!shadowed(h.p,n,sl)) vis+=1.0f/9.0f;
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
        float refl=h.m.reflectivity;
        if(h.m.opacity<1.0f) refl=std::max(refl,0.08f);
        if(refl>0.001f){
            Ray rr{h.p+n*0.004f,safeNorm(reflectVec(ray.d,n))};
            result=result*(1.0f-refl)+shade(rr,depth+1)*refl;
        }
        if(h.m.opacity<1.0f){
            float eta=1.0f/h.m.ior;
            QVector3D td=refractVec(ray.d,n,eta);
            Ray tr{h.p-n*0.004f,safeNorm(td)};
            QVector3D transmitted=shade(tr,depth+1);
            result=result*0.18f+mul(transmitted,base)*0.82f;
        }
    }
    return result;
}

void RayScene::applyOptions(){
    for(auto&s:spheres){ s.m.reflectivity=s.mirror?0.78f:0.0f; s.m.opacity=s.transparent?0.30f:1.0f; }
    for(auto&b:boxes){ b.m.reflectivity=b.mirror?0.72f:0.0f; b.m.opacity=b.transparent?0.38f:1.0f; }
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
