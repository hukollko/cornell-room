import os
base = r"$P"
code = r"""#include <QApplication>
#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include <QSurfaceFormat>
#include <QMatrix4x4>
#include <QVector3D>
#include <QtMath>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QFormLayout>
#include <QScrollArea>
#include <QWidget>
#include <QMainWindow>
#include <QLabel>
#include <vector>
#include <cmath>

// ===================== ШЕЙДЕРЫ =====================
// Лекция 17: VBO/VAO/EBO. Лекция 20: Фонг (точечный) + модель Уиттеда
// I = ka*La*C + kd*Ld*C + ks*Ls + kr*Lr + kt*Lt
// kr*Lr и kt*Lt реализованы трассировкой луча в фрагментном шейдере (1 уровень,
// GLSL не рекурсивен - лекция 16).
static const char* VS = R"GLSL(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
uniform mat4 uModel, uView, uProj;
out vec3 vWorldPos;
out vec3 vNormal;
void main(){
    vec4 wp = uModel * vec4(aPos,1.0);
    vWorldPos = wp.xyz;
    vNormal   = mat3(transpose(inverse(uModel))) * aNormal;
    gl_Position = uProj * uView * wp;
}
)GLSL";

static const char* FS = R"GLSL(
#version 330 core
in vec3 vWorldPos;
in vec3 vNormal;
out vec4 FragColor;

uniform vec3 uViewPos;
uniform vec3 uLight1Pos, uLight1Col;
uniform vec3 uLight2Pos, uLight2Col;
uniform bool uLight2Enabled;

uniform vec3 uObjColor;
uniform float uKa,uKd,uKs,uKr,uKt,uIor,uShin;
uniform bool uObjMirror, uObjTransparent;
uniform bool uIsWall;
uniform int  uCurrentFace;
uniform bool uWallMirrorEnabled;
uniform int  uMirrorWallFace;

// объекты сцены для трассировки
uniform vec3 uCube1C, uCube2C, uSphereC;
uniform float uCube1H, uCube2H, uSphereR;

vec3 phong(vec3 p, vec3 n, vec3 base){
    vec3 N = normalize(n);
    vec3 V = normalize(uViewPos - p);
    if(dot(N,V) < 0.0) N = -N;           // two-sided
    vec3 res = base * uKa * 0.15;        // ambient
    vec3 L1 = uLight1Pos - p; float d1 = length(L1); L1 /= d1;
    float att1 = 1.0/(1.0 + 0.1*d1 + 0.05*d1*d1);
    float diff1 = max(dot(N,L1),0.0);
    vec3 R1 = reflect(-L1,N);
    float spec1 = pow(max(dot(V,R1),0.0), uShin);
    res += uLight1Col * (base*uKd*diff1 + uKs*spec1) * att1;
    if(uLight2Enabled){
        vec3 L2 = uLight2Pos - p; float d2 = length(L2); L2 /= d2;
        float att2 = 1.0/(1.0 + 0.1*d2 + 0.05*d2*d2);
        float diff2 = max(dot(N,L2),0.0);
        vec3 R2 = reflect(-L2,N);
        float spec2 = pow(max(dot(V,R2),0.0), uShin);
        res += uLight2Col * (base*uKd*diff2 + uKs*spec2) * att2;
    }
    return res;
}

bool iSphere(vec3 ro, vec3 rd, vec3 c, float r, out float t){
    vec3 oc = ro - c; float b = dot(oc,rd); float cc = dot(oc,oc)-r*r;
    float disc = b*b-cc; if(disc<0.0) return false;
    float sq = sqrt(disc); float t0=-b-sq, t1=-b+sq;
    t = (t0>0.001)?t0:((t1>0.001)?t1:-1.0); return t>0.0;
}
bool iCube(vec3 ro, vec3 rd, vec3 c, float h, out float t, out vec3 n){
    vec3 o = ro-c; vec3 inv = 1.0/rd;
    vec3 t1 = (-h-o)*inv; vec3 t2 = (h-o)*inv;
    vec3 tmin = min(t1,t2); vec3 tmax = max(t1,t2);
    float tN = max(max(tmin.x,tmin.y),tmin.z);
    float tF = min(min(tmax.x,tmax.y),tmax.z);
    if(tN>tF || tF<0.001) return false;
    t = tN;
    if(tmin.x>tmin.y && tmin.x>tmin.z) n = vec3(sign(rd.x)*-1.0,0,0);
    else if(tmin.y>tmin.z) n = vec3(0,sign(rd.y)*-1.0,0);
    else n = vec3(0,0,sign(rd.z)*-1.0);
    return true;
}
// комната = AABB [-1,1]; луч изнутри -> точка выхода (tmax)
bool iRoom(vec3 ro, vec3 rd, out float t, out vec3 n, out int face){
    vec3 inv = 1.0/rd;
    vec3 t1 = (-1.0-ro)*inv; vec3 t2 = (1.0-ro)*inv;
    vec3 tmin = min(t1,t2); vec3 tmax = max(t1,t2);
    float tN = max(max(tmin.x,tmin.y),tmin.z);
    float tF = min(min(tmax.x,tmax.y),tmax.z);
    if(tN>tF || tF<0.001) return false;
    t = tF;
    if(tmax.x<tmax.y && tmax.x<tmax.z){ n=vec3(sign(rd.x),0,0); face=(rd.x>0.0)?4:5; }
    else if(tmax.y<tmax.z){ n=vec3(0,sign(rd.y),0); face=(rd.y>0.0)?2:3; }
    else { n=vec3(0,0,sign(rd.z)); face=(rd.z>0.0)?0:1; }
    return true;
}
struct Hit{ float t; vec3 n; vec3 col; float kr,kt,ior; bool mirror; int type; };
Hit intersect(vec3 ro, vec3 rd){
    Hit h; h.t=1e30; h.type=0; h.mirror=false;
    float t; vec3 n;
    if(iCube(ro,rd,uCube1C,uCube1H,t,n) && t<h.t){ h.t=t;h.n=n;h.col=uObjColor;h.kr=uKr;h.kt=uKt;h.ior=uIor;h.mirror=uObjMirror;h.type=1; }
    if(iCube(ro,rd,uCube2C,uCube2H,t,n) && t<h.t){ h.t=t;h.n=n;h.col=uObjColor;h.kr=uKr;h.kt=uKt;h.ior=uIor;h.mirror=uObjMirror;h.type=2; }
    if(iSphere(ro,rd,uSphereC,uSphereR,t) && t<h.t){ vec3 sp=ro+rd*t; n=normalize(sp-uSphereC); h.t=t;h.n=n;h.col=uObjColor;h.kr=uKr;h.kt=uKt;h.ior=uIor;h.mirror=uObjMirror;h.type=3; }
    int face;
    if(iRoom(ro,rd,t,n,face) && t<h.t){
        vec3 wc = (face==5)?vec3(0.75,0,0):((face==4)?vec3(0,0.75,0):vec3(0.85,0.85,0.85));
        bool wm = uWallMirrorEnabled && (face==uMirrorWallFace);
        h.t=t;h.n=n;h.col=wc;h.kr=wm?0.9:0.0;h.kt=0;h.ior=1.5;h.mirror=wm;h.type=4+face;
    }
    return h;
}

void main(){
    vec3 N = normalize(vNormal);
    vec3 V = normalize(uViewPos - vWorldPos);
    if(dot(N,V) < 0.0) N = -N;
    vec3 base = uObjColor;

    bool mirror = uObjMirror || (uIsWall && uWallMirrorEnabled && (uCurrentFace==uMirrorWallFace));
    bool transp = uObjTransparent && !uIsWall;

    if(mirror){
        vec3 I = normalize(vWorldPos - uViewPos);
        vec3 R = reflect(I,N);
        vec3 ro = vWorldPos + N*0.002;
        Hit h = intersect(ro,R);
        vec3 Lr = (h.type==0)?vec3(0.02):phong(vWorldPos+R*h.t, h.n, h.col);
        FragColor = vec4(Lr,1.0); return;
    }
    if(transp){
        vec3 I = normalize(vWorldPos - uViewPos);
        float cosI = dot(-I,N);
        float eta = (cosI>0.0)?(1.0/uIor):uIor;
        vec3 nU = (cosI>0.0)?N:-N;
        float k = 1.0 - eta*eta*(1.0-cosI*cosI);
        vec3 T = (k>=0.0)?(eta*I + (eta*cosI - sqrt(k))*nU):reflect(I,N);
        vec3 ro = vWorldPos + nU*0.002;
        Hit h = intersect(ro, normalize(T));
        vec3 Lt = (h.type==0)?vec3(0.02):phong(vWorldPos+normalize(T)*h.t, h.n, h.col);
        vec3 direct = phong(vWorldPos,N,base);
        FragColor = vec4(mix(direct,Lt,0.5), 0.85); return;
    }
    FragColor = vec4(phong(vWorldPos,N,base), 1.0);
}
)GLSL";

// ===================== ГЕОМЕТРИЯ =====================
struct Vertex{ float x,y,z,nx,ny,nz; };
static std::vector<Vertex> makeCube(float h){
    std::vector<Vertex> v;
    // порядок граней: 0 front(+Z),1 back(-Z),2 top(+Y),3 bottom(-Y),4 right(+X),5 left(-X)
    auto quad=[&](const std::vector<Vertex>& a){ v.insert(v.end(), a.begin(), a.end()); };
    quad({{-h,-h,h,0,0,1},{ h,-h,h,0,0,1},{ h,h,h,0,0,1},{-h,-h,h,0,0,1},{ h,h,h,0,0,1},{-h,h,h,0,0,1}});
    quad({{ h,-h,-h,0,0,-1},{-h,-h,-h,0,0,-1},{-h,h,-h,0,0,-1},{ h,-h,-h,0,0,-1},{-h,h,-h,0,0,-1},{ h,h,-h,0,0,-1}});
    quad({{-h,h,h,0,1,0},{-h,h,-h,0,1,0},{ h,h,-h,0,1,0},{-h,h,h,0,1,0},{ h,h,-h,0,1,0},{ h,h,h,0,1,0}});
    quad({{-h,-h,-h,0,-1,0},{-h,-h,h,0,-1,0},{ h,-h,h,0,-1,0},{-h,-h,-h,0,-1,0},{ h,-h,h,0,-1,0},{ h,-h,-h,0,-1,0}});
    quad({{ h,-h,h,1,0,0},{ h,-h,-h,1,0,0},{ h,h,-h,1,0,0},{ h,-h,h,1,0,0},{ h,h,-h,1,0,0},{ h,h,h,1,0,0}});
    quad({{-h,-h,-h,-1,0,0},{-h,-h,h,-1,0,0},{-h,h,h,-1,0,0},{-h,-h,-h,-1,0,0},{-h,h,h,-1,0,0},{-h,h,-h,-1,0,0}});
    return v;
}
static std::vector<Vertex> makeSphere(float r,int st=24,int sl=24){
    std::vector<Vertex> v;
    for(int i=0;i<st;i++){ float p0=M_PI*i/st,p1=M_PI*(i+1)/st;
        for(int j=0;j<sl;j++){ float t0=2*M_PI*j/sl,t1=2*M_PI*(j+1)/sl;
            auto pt=[&](float p,float t){ QVector3D d(r*sin(p)*cos(t), r*cos(p), r*sin(p)*sin(t)); QVector3D n=d.normalized(); return Vertex{d.x(),d.y(),d.z(),n.x(),n.y(),n.z()}; };
            Vertex a=pt(p0,t0),b=pt(p1,t0),c=pt(p0,t1),d=pt(p1,t1);
            v.push_back(a);v.push_back(b);v.push_back(c);
            v.push_back(b);v.push_back(d);v.push_back(c);
        }
    }
    return v;
}

// ===================== WIDGET =====================
class CornellWidget : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core {
    Q_OBJECT
public:
    explicit CornellWidget(QWidget* parent=nullptr):QOpenGLWidget(parent){
        QSurfaceFormat f; f.setVersion(3,3); f.setProfile(QSurfaceFormat::CoreProfile); f.setDepthBufferSize(24);
        setFormat(f);
        setMinimumSize(640,480);
    }
    void setSphereMirror(bool b){m_sphMirror=b;update();}
    void setCubeMirror(bool b){m_cubMirror=b;update();}
    void setSphereTransparent(bool b){m_sphTransp=b;update();}
    void setCubeTransparent(bool b){m_cubTransp=b;update();}
    void setWallMirrorEnabled(bool b){m_wallMirror=b;update();}
    void setMirrorWall(int i){m_wallFace=wallUiToFace(i);update();}
    void setLight2Enabled(bool b){m_light2On=b;update();}
    void setLight2Position(float x,float y,float z){m_light2Pos=QVector3D(x,y,z);update();}
    void setCamera(float z,float fov){m_camZ=z;m_fov=fov;update();}
protected:
    void initializeGL() override {
        initializeOpenGLFunctions();
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        GLuint v=glCreateShader(GL_VERTEX_SHADER); glShaderSource(v,1,&VS,nullptr); glCompileShader(v);
        GLuint f=glCreateShader(GL_FRAGMENT_SHADER); glShaderSource(f,1,&FS,nullptr); glCompileShader(f);
        m_prog=glCreateProgram(); glAttachShader(m_prog,v); glAttachShader(m_prog,f); glLinkProgram(m_prog);
        glDeleteShader(v); glDeleteShader(f);
        // VAO обязателен в core-профиле (лекция 17)
        auto room=makeCube(1.0f); auto cube=makeCube(1.0f); auto sph=makeSphere(1.0f);
        buildVAO(m_roomVAO,m_roomVBO,room);
        buildVAO(m_cubeVAO,m_cubeVBO,cube);
        buildVAO(m_sphVAO,m_sphVBO,sph);
        m_cubeCount=cube.size(); m_sphCount=sph.size(); m_roomCount=room.size();
    }
    void resizeGL(int w,int h) override { glViewport(0,0,w,h); }
    void paintGL() override {
        glClearColor(0.05f,0.05f,0.07f,1.0f);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        if(!m_prog) return;
        glUseProgram(m_prog);
        QMatrix4x4 proj,view,model;
        proj.perspective(m_fov,(float)width()/(float)height(),0.1f,100.0f);
        view.lookAt(QVector3D(0,0,m_camZ),QVector3D(0,0,0),QVector3D(0,1,0)); // камера ВНУТРИ
        glUniformMatrix4fv(glGetUniformLocation(m_prog,"uProj"),1,GL_FALSE,proj.constData());
        glUniformMatrix4fv(glGetUniformLocation(m_prog,"uView"),1,GL_FALSE,view.constData());
        glUniform3f(glGetUniformLocation(m_prog,"uViewPos"),0,0,m_camZ);
        // свет 1 (точечный, у потолка)
        glUniform3f(glGetUniformLocation(m_prog,"uLight1Pos"),0.0f,0.9f,0.0f);
        glUniform3f(glGetUniformLocation(m_prog,"uLight1Col"),1.0f,1.0f,0.9f);
        // свет 2
        glUniform3f(glGetUniformLocation(m_prog,"uLight2Pos"),m_light2Pos.x(),m_light2Pos.y(),m_light2Pos.z());
        glUniform3f(glGetUniformLocation(m_prog,"uLight2Col"),0.8f,0.9f,1.0f);
        glUniform1i(glGetUniformLocation(m_prog,"uLight2Enabled"),m_light2On?1:0);
        // объекты для трассировки
        glUniform3f(glGetUniformLocation(m_prog,"uCube1C"),-0.4f,-0.6f,0.0f); glUniform1f(glGetUniformLocation(m_prog,"uCube1H"),0.4f);
        glUniform3f(glGetUniformLocation(m_prog,"uCube2C"), 0.4f,-0.6f,0.0f); glUniform1f(glGetUniformLocation(m_prog,"uCube2H"),0.3f);
        glUniform3f(glGetUniformLocation(m_prog,"uSphereC"), 0.0f,-0.5f,0.2f); glUniform1f(glGetUniformLocation(m_prog,"uSphereR"),0.3f);
        glUniform1f(glGetUniformLocation(m_prog,"uKa"),0.1f);
        glUniform1f(glGetUniformLocation(m_prog,"uKd"),0.8f);
        glUniform1f(glGetUniformLocation(m_prog,"uKs"),0.4f);
        glUniform1f(glGetUniformLocation(m_prog,"uIor"),1.5f);
        glUniform1f(glGetUniformLocation(m_prog,"uShin"),64.0f);
        glUniform1i(glGetUniformLocation(m_prog,"uWallMirrorEnabled"),m_wallMirror?1:0);
        glUniform1i(glGetUniformLocation(m_prog,"uMirrorWallFace"),m_wallFace);

        // --- стены (6 граней, цвет по грани) ---
        QVector3D col[6]={ {0.85,0.85,0.85},{0.85,0.85,0.85},{0.85,0.85,0.85},{0.85,0.85,0.85},{0.0,0.75,0.0},{0.75,0.0,0.0} };
        glBindVertexArray(m_roomVAO);
        model.setToIdentity(); glUniformMatrix4fv(glGetUniformLocation(m_prog,"uModel"),1,GL_FALSE,model.constData());
        glUniform1i(glGetUniformLocation(m_prog,"uIsWall"),1);
        glUniform1i(glGetUniformLocation(m_prog,"uObjMirror"),0);
        glUniform1i(glGetUniformLocation(m_prog,"uObjTransparent"),0);
        glUniform1f(glGetUniformLocation(m_prog,"uKr"),0.0f);
        glUniform1f(glGetUniformLocation(m_prog,"uKt"),0.0f);
        for(int i=0;i<6;i++){
            glUniform3f(glGetUniformLocation(m_prog,"uObjColor"),col[i].x(),col[i].y(),col[i].z());
            glUniform1i(glGetUniformLocation(m_prog,"uCurrentFace"),i);
            glDrawArrays(GL_TRIANGLES,i*6,6);
        }
        glBindVertexArray(0);

        // --- куб 1 ---
        glUniform1i(glGetUniformLocation(m_prog,"uIsWall"),0);
        glUniform1i(glGetUniformLocation(m_prog,"uObjMirror"),m_cubMirror?1:0);
        glUniform1i(glGetUniformLocation(m_prog,"uObjTransparent"),m_cubTransp?1:0);
        glUniform1f(glGetUniformLocation(m_prog,"uKr"),m_cubMirror?0.9f:0.0f);
        glUniform1f(glGetUniformLocation(m_prog,"uKt"),m_cubTransp?0.8f:0.0f);
        glUniform3f(glGetUniformLocation(m_prog,"uObjColor"),0.8f,0.8f,0.8f);
        glBindVertexArray(m_cubeVAO);
        model.setToIdentity(); model.translate(-0.4f,-0.6f,0.0f); model.scale(0.4f);
        glUniformMatrix4fv(glGetUniformLocation(m_prog,"uModel"),1,GL_FALSE,model.constData());
        glDrawArrays(GL_TRIANGLES,0,m_cubeCount);

        // --- куб 2 ---
        glUniform3f(glGetUniformLocation(m_prog,"uObjColor"),0.9f,0.7f,0.5f);
        model.setToIdentity(); model.translate(0.4f,-0.65f,0.0f); model.scale(0.3f);
        glUniformMatrix4fv(glGetUniformLocation(m_prog,"uModel"),1,GL_FALSE,model.constData());
        glDrawArrays(GL_TRIANGLES,0,m_cubeCount);
        glBindVertexArray(0);

        // --- сфера ---
        glUniform1i(glGetUniformLocation(m_prog,"uObjMirror"),m_sphMirror?1:0);
        glUniform1i(glGetUniformLocation(m_prog,"uObjTransparent"),m_sphTransp?1:0);
        glUniform1f(glGetUniformLocation(m_prog,"uKr"),m_sphMirror?0.9f:0.0f);
        glUniform1f(glGetUniformLocation(m_prog,"uKt"),m_sphTransp?0.8f:0.0f);
        glUniform3f(glGetUniformLocation(m_prog,"uObjColor"),0.6f,0.7f,0.9f);
        glBindVertexArray(m_sphVAO);
        model.setToIdentity(); model.translate(0.0f,-0.5f,0.2f); model.scale(0.3f);
        glUniformMatrix4fv(glGetUniformLocation(m_prog,"uModel"),1,GL_FALSE,model.constData());
        glDrawArrays(GL_TRIANGLES,0,m_sphCount);
        glBindVertexArray(0);
        glUseProgram(0);
    }
private:
    int wallUiToFace(int ui){ // UI: 0 left,1 right,2 top,3 bottom,4 back,5 front -> face
        const int map[6]={5,4,2,3,1,0}; return map[ui];
    }
    void buildVAO(GLuint& vao, GLuint& vbo, const std::vector<Vertex>& verts){
        glGenVertexArrays(1,&vao); glBindVertexArray(vao);
        glGenBuffers(1,&vbo); glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,verts.size()*sizeof(Vertex),verts.data(),GL_STATIC_DRAW);
        glEnableVertexAttribArray(0); glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)0);
        glEnableVertexAttribArray(1); glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)(3*sizeof(float)));
        glBindVertexArray(0);
    }
    GLuint m_prog=0;
    GLuint m_roomVAO=0,m_roomVBO=0,m_cubeVAO=0,m_cubeVBO=0,m_sphVAO=0,m_sphVBO=0;
    int m_cubeCount=0,m_sphCount=0,m_roomCount=0;
    bool m_sphMirror=false,m_cubMirror=false,m_sphTransp=false,m_cubTransp=false;
    bool m_wallMirror=false,m_light2On=true;
    int m_wallFace=4;
    QVector3D m_light2Pos{0.5f,0.8f,0.5f};
    float m_camZ=0.9f,m_fov=60.0f;
};

// ===================== MAIN WINDOW =====================
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent=nullptr):QMainWindow(parent){
        setWindowTitle("Cornell Room - OpenGL");
        resize(1100,720);
        auto* central=new QWidget; auto* root=new QHBoxLayout(central);
        m_view=new CornellWidget;
        auto* scroll=new QScrollArea; scroll->setWidgetResizable(true); scroll->setMinimumWidth(280);
        auto* controls=new QWidget; auto* cl=new QVBoxLayout(controls);

        auto* mg=new QGroupBox("Материалы"); auto* ml=new QVBoxLayout(mg);
        auto* sM=new QCheckBox("Зеркальная сфера"); auto* cM=new QCheckBox("Зеркальные кубы");
        auto* sT=new QCheckBox("Прозрачная сфера"); auto* cT=new QCheckBox("Прозрачные кубы");
        ml->addWidget(sM);ml->addWidget(cM);ml->addWidget(sT);ml->addWidget(cT); cl->addWidget(mg);

        auto* wg=new QGroupBox("Зеркальная стена"); auto* wl=new QVBoxLayout(wg);
        auto* wM=new QCheckBox("Включить"); auto* wB=new QComboBox;
        wB->addItems({"Левая (красная)","Правая (зелёная)","Потолок","Пол","Задняя","Передняя"});
        wl->addWidget(wM);wl->addWidget(wB); cl->addWidget(wg);

        auto* lg=new QGroupBox("Доп. источник света"); auto* ll=new QFormLayout(lg);
        auto* l2=new QCheckBox("Включить"); l2->setChecked(true);
        auto* lx=new QDoubleSpinBox; lx->setRange(-0.9,0.9); lx->setValue(0.5);
        auto* ly=new QDoubleSpinBox; ly->setRange(-0.9,0.9); ly->setValue(0.8);
        auto* lz=new QDoubleSpinBox; lz->setRange(-0.9,0.9); lz->setValue(0.5);
        ll->addRow(l2);ll->addRow("X:",lx);ll->addRow("Y:",ly);ll->addRow("Z:",lz); cl->addWidget(lg);

        auto* cg=new QGroupBox("Камера"); auto* cgl=new QFormLayout(cg);
        auto* cz=new QDoubleSpinBox; cz->setRange(0.3,0.95); cz->setValue(0.9);
        auto* fv=new QDoubleSpinBox; fv->setRange(30,100); fv->setValue(60);
        cgl->addRow("Позиция Z:",cz);cgl->addRow("FOV:",fv); cl->addWidget(cg);
        cl->addStretch(); scroll->setWidget(controls);
        root->addWidget(scroll); root->addWidget(m_view,1); setCentralWidget(central);

        connect(sM,&QCheckBox::toggled,m_view,&CornellWidget::setSphereMirror);
        connect(cM,&QCheckBox::toggled,m_view,&CornellWidget::setCubeMirror);
        connect(sT,&QCheckBox::toggled,m_view,&CornellWidget::setSphereTransparent);
        connect(cT,&QCheckBox::toggled,m_view,&CornellWidget::setCubeTransparent);
        connect(wM,&QCheckBox::toggled,m_view,&CornellWidget::setWallMirrorEnabled);
        connect(l2,&QCheckBox::toggled,m_view,&CornellWidget::setLight2Enabled);
        connect(wB,QOverload<int>::of(&QComboBox::currentIndexChanged),m_view,&CornellWidget::setMirrorWall);
        auto upL=[=]{ m_view->setLight2Position(lx->value(),ly->value(),lz->value()); };
        connect(lx,QOverload<double>::of(&QDoubleSpinBox::valueChanged),this,upL);
        connect(ly,QOverload<double>::of(&QDoubleSpinBox::valueChanged),this,upL);
        connect(lz,QOverload<double>::of(&QDoubleSpinBox::valueChanged),this,upL);
        auto upC=[=]{ m_view->setCamera(cz->value(),fv->value()); };
        connect(cz,QOverload<double>::of(&QDoubleSpinBox::valueChanged),this,upC);
        connect(fv,QOverload<double>::of(&QDoubleSpinBox::valueChanged),this,upC);
    }
private:
    CornellWidget* m_view;
};

int main(int argc,char* argv[]){
    QApplication app(argc,argv);
    QSurfaceFormat f; f.setVersion(3,3); f.setProfile(QSurfaceFormat::CoreProfile); f.setDepthBufferSize(24);
    QSurfaceFormat::setDefaultFormat(f);
    MainWindow w; w.show();
    return app.exec();
}
#include "main.moc"
"""
with open(os.path.join(base,"main.cpp"),"w",encoding="utf-8") as fo:
    fo.write(code)
print("[OK] main.cpp rewritten (VAO + camera inside + raytracing)")
