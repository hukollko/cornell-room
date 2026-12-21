import os
base = r"C:\Users\Hukollko\cornell-room-opengl"
code = r'''#include <QApplication>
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

// ============ ШЕЙДЕРЫ ============
// Лекция 19: инстансинг стен (glDrawArraysInstanced + glVertexAttribDivisor).
// Лекция 17: VBO/VAO для объектов. Лекция 20: Фонг (точечный) + Уиттед (kr*Lr, kt*Lt).
// Лекция 16: GLSL не рекурсивен -> трассировка 1 уровня.

static const char* VS_WALL = R"GLSL(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec4 aM0;
layout(location=3) in vec4 aM1;
layout(location=4) in vec4 aM2;
layout(location=5) in vec4 aM3;
layout(location=6) in vec3 aColor;
layout(location=7) in float aFace;
uniform mat4 uView, uProj;
out vec3 vWorldPos; out vec3 vNormal; out vec3 vColor; out float vFace;
void main(){
    mat4 m = mat4(aM0,aM1,aM2,aM3);
    vec4 wp = m * vec4(aPos,1.0);
    vWorldPos = wp.xyz;
    vNormal = mat3(m) * aNormal;
    vColor = aColor;
    vFace = aFace;
    gl_Position = uProj * uView * wp;
}
)GLSL";

static const char* VS_OBJ = R"GLSL(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
uniform mat4 uModel, uView, uProj;
out vec3 vWorldPos; out vec3 vNormal; out vec3 vColor; out float vFace;
void main(){
    vec4 wp = uModel * vec4(aPos,1.0);
    vWorldPos = wp.xyz;
    vNormal = mat3(transpose(inverse(uModel))) * aNormal;
    vColor = vec3(1.0);
    vFace = -1.0;
    gl_Position = uProj * uView * wp;
}
)GLSL";

static const char* FS = R"GLSL(
#version 330 core
in vec3 vWorldPos; in vec3 vNormal; in vec3 vColor; in float vFace;
out vec4 FragColor;

uniform vec3 uViewPos;
uniform vec3 uLight1Pos, uLight1Col;
uniform vec3 uLight2Pos, uLight2Col;
uniform bool uLight2Enabled;

uniform vec3 uObjColor;
uniform float uKa,uKd,uKs,uKr,uKt,uIor,uShin;
uniform bool uObjMirror, uObjTransparent;
uniform bool uIsWall;
uniform bool uWallMirrorEnabled;
uniform int  uMirrorWallFace;

uniform vec3 uCube1C, uCube2C, uSphereC;
uniform float uCube1H, uCube2H, uSphereR;

vec3 phong(vec3 p, vec3 n, vec3 base){
    vec3 N = normalize(n);
    vec3 V = normalize(uViewPos - p);
    if(dot(N,V) < 0.0) N = -N;
    vec3 res = base * 0.18;                       // ambient (поднят, чтобы не было чёрных стен)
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
    vec3 base = uIsWall ? vColor : uObjColor;

    bool mirror = uObjMirror || (uIsWall && uWallMirrorEnabled && (int(vFace)==uMirrorWallFace));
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

// ============ ГЕОМЕТРИЯ ============
struct Vertex{ float x,y,z,nx,ny,nz; };
static std::vector<Vertex> makeCube(float h){
    std::vector<Vertex> v;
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
// квад XY [-1,1], нормаль +Z (база для инстансинга стен)
static std::vector<Vertex> makeQuad(){
    return {
        {-1,-1,0,0,0,1},{ 1,-1,0,0,0,1},{ 1,1,0,0,0,1},
        {-1,-1,0,0,0,1},{ 1,1,0,0,0,1},{-1,1,0,0,0,1}
    };
}

// ============ WIDGET ============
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

        auto link=[&](const char* vs)->GLuint{
            GLuint v=glCreateShader(GL_VERTEX_SHADER); glShaderSource(v,1,&vs,nullptr); glCompileShader(v);
            int ok; glGetShaderiv(v,GL_COMPILE_STATUS,&ok); if(!ok){char log[1024];glGetShaderInfoLog(v,1024,0,log);qWarning()<<"VS"<<log;}
            GLuint f=glCreateShader(GL_FRAGMENT_SHADER); glShaderSource(f,1,&FS,nullptr); glCompileShader(f);
            glGetShaderiv(f,GL_COMPILE_STATUS,&ok); if(!ok){char log[1024];glGetShaderInfoLog(f,1024,0,log);qWarning()<<"FS"<<log;}
            GLuint p=glCreateProgram(); glAttachShader(p,v); glAttachShader(p,f); glLinkProgram(p);
            glGetProgramiv(p,GL_LINK_STATUS,&ok); if(!ok){char log[1024];glGetProgramInfoLog(p,1024,0,log);qWarning()<<"LINK"<<log;}
            glDeleteShader(v); glDeleteShader(f); return p;
        };
        m_progWall = link(VS_WALL);
        m_progObj  = link(VS_OBJ);

        // --- стены: инстансинг (лекция 19) ---
        auto quad = makeQuad();
        glGenVertexArrays(1,&m_wallVAO); glBindVertexArray(m_wallVAO);
        glGenBuffers(1,&m_wallVBO); glBindBuffer(GL_ARRAY_BUFFER,m_wallVBO);
        glBufferData(GL_ARRAY_BUFFER,quad.size()*sizeof(Vertex),quad.data(),GL_STATIC_DRAW);
        glEnableVertexAttribArray(0); glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)0);
        glEnableVertexAttribArray(1); glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)(3*sizeof(float)));
        // instance-буфер: mat4(16) + vec3 color(3) + float face(1) = 20 float на инстанс
        float inst[6*20];
        auto setWall=[&](int i, QMatrix4x4 m, float cr,float cg,float cb,float face){
            float* p=&inst[i*20]; float* md=m.constData();
            for(int k=0;k<16;++k) p[k]=md[k];
            p[16]=cr;p[17]=cg;p[18]=cb;p[19]=face;
        };
        QMatrix4x4 M;
        // face 0 front(+Z) z=1 нормаль наружу +Z -> но камера внутри, two-sided в шейдере
        M.setToIdentity(); M.translate(0,0,1); setWall(0,M,0.85f,0.85f,0.85f,0);
        M.setToIdentity(); M.rotate(180.0f,0,1,0); M.translate(0,0,-1); setWall(1,M,0.85f,0.85f,0.85f,1);
        M.setToIdentity(); M.rotate(-90.0f,1,0,0); M.translate(0,1,0);  setWall(2,M,0.85f,0.85f,0.85f,2);
        M.setToIdentity(); M.rotate(90.0f,1,0,0);  M.translate(0,-1,0); setWall(3,M,0.85f,0.85f,0.85f,3);
        M.setToIdentity(); M.rotate(90.0f,0,1,0);  M.translate(1,0,0);  setWall(4,M,0.0f,0.75f,0.0f,4);
        M.setToIdentity(); M.rotate(-90.0f,0,1,0); M.translate(-1,0,0); setWall(5,M,0.75f,0.0f,0.0f,5);
        glGenBuffers(1,&m_wallInst); glBindBuffer(GL_ARRAY_BUFFER,m_wallInst);
        glBufferData(GL_ARRAY_BUFFER,sizeof(inst),inst,GL_STATIC_DRAW);
        int stride=20*sizeof(float);
        for(int c=0;c<4;++c){ glEnableVertexAttribArray(2+c); glVertexAttribPointer(2+c,4,GL_FLOAT,GL_FALSE,stride,(void*)(c*4*sizeof(float))); glVertexAttribDivisor(2+c,1); }
        glEnableVertexAttribArray(6); glVertexAttribPointer(6,3,GL_FLOAT,GL_FALSE,stride,(void*)(16*sizeof(float))); glVertexAttribDivisor(6,1);
        glEnableVertexAttribArray(7); glVertexAttribPointer(7,1,GL_FLOAT,GL_FALSE,stride,(void*)(19*sizeof(float))); glVertexAttribDivisor(7,1);
        glBindVertexArray(0);

        // --- объекты ---
        auto cube=makeCube(1.0f); auto sph=makeSphere(1.0f);
        buildObjVAO(m_cubeVAO,m_cubeVBO,cube); m_cubeCount=cube.size();
        buildObjVAO(m_sphVAO,m_sphVBO,sph);   m_sphCount=sph.size();
    }
    void resizeGL(int w,int h) override { glViewport(0,0,w,h); }
    void paintGL() override {
        glClearColor(0.05f,0.05f,0.07f,1.0f);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        if(!m_progWall||!m_progObj) return;
        QMatrix4x4 proj,view,model;
        proj.perspective(m_fov,(float)width()/(float)height(),0.1f,100.0f);
        view.lookAt(QVector3D(0,0,m_camZ),QVector3D(0,0,0),QVector3D(0,1,0));

        // общие uniform-ы задаём для обеих программ
        auto setCommon=[&](GLuint p){
            glUniformMatrix4fv(glGetUniformLocation(p,"uView"),1,GL_FALSE,view.constData());
            glUniformMatrix4fv(glGetUniformLocation(p,"uProj"),1,GL_FALSE,proj.constData());
            glUniform3f(glGetUniformLocation(p,"uViewPos"),0,0,m_camZ);
            glUniform3f(glGetUniformLocation(p,"uLight1Pos"),0.0f,0.95f,0.0f);
            glUniform3f(glGetUniformLocation(p,"uLight1Col"),1.0f,1.0f,0.95f);
            glUniform3f(glGetUniformLocation(p,"uLight2Pos"),m_light2Pos.x(),m_light2Pos.y(),m_light2Pos.z());
            glUniform3f(glGetUniformLocation(p,"uLight2Col"),0.8f,0.9f,1.0f);
            glUniform1i(glGetUniformLocation(p,"uLight2Enabled"),m_light2On?1:0);
            glUniform1f(glGetUniformLocation(p,"uKa"),0.1f);
            glUniform1f(glGetUniformLocation(p,"uKd"),0.8f);
            glUniform1f(glGetUniformLocation(p,"uKs"),0.4f);
            glUniform1f(glGetUniformLocation(p,"uIor"),1.5f);
            glUniform1f(glGetUniformLocation(p,"uShin"),64.0f);
            glUniform1i(glGetUniformLocation(p,"uWallMirrorEnabled"),m_wallMirror?1:0);
            glUniform1i(glGetUniformLocation(p,"uMirrorWallFace"),m_wallFace);
            glUniform3f(glGetUniformLocation(p,"uCube1C"),-0.45f,-0.55f,0.0f); glUniform1f(glGetUniformLocation(p,"uCube1H"),0.45f);
            glUniform3f(glGetUniformLocation(p,"uCube2C"), 0.42f,-0.73f,0.0f); glUniform1f(glGetUniformLocation(p,"uCube2H"),0.27f);
            glUniform3f(glGetUniformLocation(p,"uSphereC"), 0.0f,-0.70f,-0.1f); glUniform1f(glGetUniformLocation(p,"uSphereR"),0.3f);
        };

        // --- стены (инстансинг) ---
        glUseProgram(m_progWall); setCommon(m_progWall);
        glUniform1i(glGetUniformLocation(m_progWall,"uIsWall"),1);
        glBindVertexArray(m_wallVAO);
        glDrawArraysInstanced(GL_TRIANGLES,0,6,6);
        glBindVertexArray(0);

        // --- объекты ---
        glUseProgram(m_progObj); setCommon(m_progObj);
        glUniform1i(glGetUniformLocation(m_progObj,"uIsWall"),0);
        // куб1
        glUniform1i(glGetUniformLocation(m_progObj,"uObjMirror"),m_cubMirror?1:0);
        glUniform1i(glGetUniformLocation(m_progObj,"uObjTransparent"),m_cubTransp?1:0);
        glUniform1f(glGetUniformLocation(m_progObj,"uKr"),m_cubMirror?0.9f:0.0f);
        glUniform1f(glGetUniformLocation(m_progObj,"uKt"),m_cubTransp?0.8f:0.0f);
        glUniform3f(glGetUniformLocation(m_progObj,"uObjColor"),0.8f,0.8f,0.8f);
        model.setToIdentity(); model.translate(-0.45f,-0.55f,0.0f); model.scale(0.45f);
        glUniformMatrix4fv(glGetUniformLocation(m_progObj,"uModel"),1,GL_FALSE,model.constData());
        glBindVertexArray(m_cubeVAO); glDrawArrays(GL_TRIANGLES,0,m_cubeCount);
        // куб2
        glUniform3f(glGetUniformLocation(m_progObj,"uObjColor"),0.9f,0.85f,0.7f);
        model.setToIdentity(); model.translate(0.42f,-0.73f,0.0f); model.scale(0.27f);
        glUniformMatrix4fv(glGetUniformLocation(m_progObj,"uModel"),1,GL_FALSE,model.constData());
        glDrawArrays(GL_TRIANGLES,0,m_cubeCount);
        glBindVertexArray(0);
        // сфера
        glUniform1i(glGetUniformLocation(m_progObj,"uObjMirror"),m_sphMirror?1:0);
        glUniform1i(glGetUniformLocation(m_progObj,"uObjTransparent"),m_sphTransp?1:0);
        glUniform1f(glGetUniformLocation(m_progObj,"uKr"),m_sphMirror?0.9f:0.0f);
        glUniform1f(glGetUniformLocation(m_progObj,"uKt"),m_sphTransp?0.8f:0.0f);
        glUniform3f(glGetUniformLocation(m_progObj,"uObjColor"),0.6f,0.7f,0.9f);
        model.setToIdentity(); model.translate(0.0f,-0.7f,-0.1f); model.scale(0.3f);
        glUniformMatrix4fv(glGetUniformLocation(m_progObj,"uModel"),1,GL_FALSE,model.constData());
        glBindVertexArray(m_sphVAO); glDrawArrays(GL_TRIANGLES,0,m_sphCount);
        glBindVertexArray(0);
        glUseProgram(0);
    }
private:
    int wallUiToFace(int ui){ const int map[6]={5,4,2,3,1,0}; return map[ui]; }
    void buildObjVAO(GLuint& vao, GLuint& vbo, const std::vector<Vertex>& verts){
        glGenVertexArrays(1,&vao); glBindVertexArray(vao);
        glGenBuffers(1,&vbo); glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,verts.size()*sizeof(Vertex),verts.data(),GL_STATIC_DRAW);
        glEnableVertexAttribArray(0); glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)0);
        glEnableVertexAttribArray(1); glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)(3*sizeof(float)));
        glBindVertexArray(0);
    }
    GLuint m_progWall=0,m_progObj=0;
    GLuint m_wallVAO=0,m_wallVBO=0,m_wallInst=0;
    GLuint m_cubeVAO=0,m_cubeVBO=0,m_sphVAO=0,m_sphVBO=0;
    int m_cubeCount=0,m_sphCount=0;
    bool m_sphMirror=false,m_cubMirror=false,m_sphTransp=false,m_cubTransp=false;
    bool m_wallMirror=false,m_light2On=true;
    int m_wallFace=4;
    QVector3D m_light2Pos{0.5f,0.8f,0.5f};
    float m_camZ=0.95f,m_fov=80.0f;
};

// ============ MAIN WINDOW ============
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
        auto* cz=new QDoubleSpinBox; cz->setRange(0.3,0.95); cz->setValue(0.95);
        auto* fv=new QDoubleSpinBox; fv->setRange(40,100); fv->setValue(80);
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
'''
with open(os.path.join(base,"main.cpp"),"w",encoding="utf-8") as fo:
    fo.write(code)
print("[OK] main.cpp rewritten with instancing + fixed lighting/camera")
