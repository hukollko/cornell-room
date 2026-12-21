#include <QApplication>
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

// ========== ШЕЙДЕРЫ ==========
const char* vertexShaderSource = R"GLSL(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

out vec3 FragPos;
out vec3 Normal;

void main() {
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
)GLSL";

const char* fragmentShaderSource = R"GLSL(
#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;

uniform vec3 objectColor;
uniform vec3 lightPos;
uniform vec3 lightColor;
uniform vec3 viewPos;
uniform float ambientStrength;
uniform float specularStrength;
uniform float shininess;

uniform bool useMirror;
uniform bool useTransparency;
uniform bool isMirrorWall;
uniform int mirrorWallIndex;
uniform int currentWallIndex;

uniform vec3 light2Pos;
uniform vec3 light2Color;
uniform bool light2Enabled;

void main() {
    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);
    
    // Ambient
    vec3 ambient = ambientStrength * lightColor;
    
    // Diffuse
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * lightColor;
    
    // Specular (Phong)
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), shininess);
    vec3 specular = specularStrength * spec * lightColor;
    
    vec3 result = (ambient + diffuse + specular) * objectColor;
    
    // Light 2
    if (light2Enabled) {
        vec3 lightDir2 = normalize(light2Pos - FragPos);
        float diff2 = max(dot(norm, lightDir2), 0.0);
        vec3 diffuse2 = diff2 * light2Color;
        vec3 reflectDir2 = reflect(-lightDir2, norm);
        float spec2 = pow(max(dot(viewDir, reflectDir2), 0.0), shininess);
        vec3 specular2 = specularStrength * spec2 * light2Color;
        result += (diffuse2 + specular2) * objectColor;
    }
    
    // Зеркальная стена
    float specStr = specularStrength;
    float shin = shininess;
    if (isMirrorWall && currentWallIndex == mirrorWallIndex) {
        specStr = 1.0;
        shin = 128.0;
    }
    
    // Зеркальность объекта
    if (useMirror) {
        specStr = 1.0;
        shin = 128.0;
    }
    
    // Пересчитываем specular с новыми параметрами
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), shin);
    vec3 specular = specStr * spec * lightColor;
    
    vec3 finalResult = (ambient + diffuse + specular) * objectColor;
    
    // Light 2
    if (light2Enabled) {
        vec3 lightDir2 = normalize(light2Pos - FragPos);
        float diff2 = max(dot(norm, lightDir2), 0.0);
        vec3 diffuse2 = diff2 * light2Color;
        vec3 reflectDir2 = reflect(-lightDir2, norm);
        float spec2 = pow(max(dot(viewDir, reflectDir2), 0.0), shin);
        vec3 specular2 = specStr * spec2 * light2Color;
        finalResult += (diffuse2 + specular2) * objectColor;
    }
    
    if (useTransparency) {
        FragColor = vec4(finalResult, 0.5);
    } else {
        FragColor = vec4(finalResult, 1.0);
    }
}
)GLSL";

// ========== ГЕОМЕТРИЯ ==========
struct Vertex {
    float x, y, z;
    float nx, ny, nz;
};

// Куб (36 вершин, 6 граней по 2 треугольника)
std::vector<Vertex> createCube(float size) {
    std::vector<Vertex> vertices;
    float s = size / 2.0f;
    
    // Front face
    vertices.push_back({-s, -s,  s,  0, 0, 1});
    vertices.push_back({ s, -s,  s,  0, 0, 1});
    vertices.push_back({ s,  s,  s,  0, 0, 1});
    vertices.push_back({-s, -s,  s,  0, 0, 1});
    vertices.push_back({ s,  s,  s,  0, 0, 1});
    vertices.push_back({-s,  s,  s,  0, 0, 1});
    
    // Back face
    vertices.push_back({ s, -s, -s,  0, 0,-1});
    vertices.push_back({-s, -s, -s,  0, 0,-1});
    vertices.push_back({-s,  s, -s,  0, 0,-1});
    vertices.push_back({ s, -s, -s,  0, 0,-1});
    vertices.push_back({-s,  s, -s,  0, 0,-1});
    vertices.push_back({ s,  s, -s,  0, 0,-1});
    
    // Top face
    vertices.push_back({-s,  s,  s,  0, 1, 0});
    vertices.push_back({-s,  s, -s,  0, 1, 0});
    vertices.push_back({ s,  s, -s,  0, 1, 0});
    vertices.push_back({-s,  s,  s,  0, 1, 0});
    vertices.push_back({ s,  s, -s,  0, 1, 0});
    vertices.push_back({ s,  s,  s,  0, 1, 0});
    
    // Bottom face
    vertices.push_back({-s, -s, -s,  0,-1, 0});
    vertices.push_back({-s, -s,  s,  0,-1, 0});
    vertices.push_back({ s, -s,  s,  0,-1, 0});
    vertices.push_back({-s, -s, -s,  0,-1, 0});
    vertices.push_back({ s, -s,  s,  0,-1, 0});
    vertices.push_back({ s, -s, -s,  0,-1, 0});
    
    // Right face
    vertices.push_back({ s, -s,  s,  1, 0, 0});
    vertices.push_back({ s, -s, -s,  1, 0, 0});
    vertices.push_back({ s,  s, -s,  1, 0, 0});
    vertices.push_back({ s, -s,  s,  1, 0, 0});
    vertices.push_back({ s,  s, -s,  1, 0, 0});
    vertices.push_back({ s,  s,  s,  1, 0, 0});
    
    // Left face
    vertices.push_back({-s, -s, -s, -1, 0, 0});
    vertices.push_back({-s, -s,  s, -1, 0, 0});
    vertices.push_back({-s,  s,  s, -1, 0, 0});
    vertices.push_back({-s, -s, -s, -1, 0, 0});
    vertices.push_back({-s,  s,  s, -1, 0, 0});
    vertices.push_back({-s,  s, -s, -1, 0, 0});
    
    return vertices;
}

// Сфера (упрощённая, через UV-развёртку)
std::vector<Vertex> createSphere(float radius, int stacks = 16, int slices = 16) {
    std::vector<Vertex> vertices;
    
    for (int i = 0; i < stacks; ++i) {
        float phi1 = M_PI * (float)i / stacks;
        float phi2 = M_PI * (float)(i + 1) / stacks;
        
        for (int j = 0; j < slices; ++j) {
            float theta1 = 2.0f * M_PI * (float)j / slices;
            float theta2 = 2.0f * M_PI * (float)(j + 1) / slices;
            
            auto getPoint = [&](float phi, float theta) {
                return QVector3D(
                    radius * sin(phi) * cos(theta),
                    radius * cos(phi),
                    radius * sin(phi) * sin(theta)
                );
            };
            
            QVector3D p1 = getPoint(phi1, theta1);
            QVector3D p2 = getPoint(phi1, theta2);
            QVector3D p3 = getPoint(phi2, theta1);
            QVector3D p4 = getPoint(phi2, theta2);
            
            QVector3D n1 = p1.normalized();
            QVector3D n2 = p2.normalized();
            QVector3D n3 = p3.normalized();
            QVector3D n4 = p4.normalized();
            
            vertices.push_back({p1.x(), p1.y(), p1.z(), n1.x(), n1.y(), n1.z()});
            vertices.push_back({p3.x(), p3.y(), p3.z(), n3.x(), n3.y(), n3.z()});
            vertices.push_back({p2.x(), p2.y(), p2.z(), n2.x(), n2.y(), n2.z()});
            
            vertices.push_back({p3.x(), p3.y(), p3.z(), n3.x(), n3.y(), n3.z()});
            vertices.push_back({p4.x(), p4.y(), p4.z(), n4.x(), n4.y(), n4.z()});
            vertices.push_back({p2.x(), p2.y(), p2.z(), n2.x(), n2.y(), n2.z()});
        }
    }
    
    return vertices;
}

// ========== OpenGL WIDGET ==========
class CornellWidget : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core {
    Q_OBJECT
    
public:
    explicit CornellWidget(QWidget* parent = nullptr) : QOpenGLWidget(parent) {
        setMinimumSize(640, 480);
    }
    
    void setSphereMirror(bool on) { m_sphereMirror = on; update(); }
    void setCubeMirror(bool on) { m_cubeMirror = on; update(); }
    void setSphereTransparent(bool on) { m_sphereTransparent = on; update(); }
    void setCubeTransparent(bool on) { m_cubeTransparent = on; update(); }
    void setWallMirrorEnabled(bool on) { m_wallMirrorEnabled = on; update(); }
    void setMirrorWall(int index) { m_mirrorWallIndex = index; update(); }
    void setLight2Enabled(bool on) { m_light2Enabled = on; update(); }
    void setLight2Position(float x, float y, float z) { m_light2Pos = QVector3D(x, y, z); update(); }
    void setCamera(float camZ, float fov) { m_camZ = camZ; m_fov = fov; update(); }
    
protected:
    void initializeGL() override {
        initializeOpenGLFunctions();
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        
        // Компиляция шейдеров
        GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
        glCompileShader(vertexShader);
        
        GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
        glCompileShader(fragmentShader);
        
        m_program = glCreateProgram();
        glAttachShader(m_program, vertexShader);
        glAttachShader(m_program, fragmentShader);
        glLinkProgram(m_program);
        
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        
        // Создание геометрии
        auto cubeVerts = createCube(0.4f);
        glGenBuffers(1, &m_cubeVBO);
        glBindBuffer(GL_ARRAY_BUFFER, m_cubeVBO);
        glBufferData(GL_ARRAY_BUFFER, cubeVerts.size() * sizeof(Vertex), cubeVerts.data(), GL_STATIC_DRAW);
        m_cubeVertexCount = cubeVerts.size();
        
        auto sphereVerts = createSphere(0.3f);
        glGenBuffers(1, &m_sphereVBO);
        glBindBuffer(GL_ARRAY_BUFFER, m_sphereVBO);
        glBufferData(GL_ARRAY_BUFFER, sphereVerts.size() * sizeof(Vertex), sphereVerts.data(), GL_STATIC_DRAW);
        m_sphereVertexCount = sphereVerts.size();
        
        // Комната (большой куб 2x2x2)
        auto roomVerts = createCube(2.0f);
        glGenBuffers(1, &m_roomVBO);
        glBindBuffer(GL_ARRAY_BUFFER, m_roomVBO);
        glBufferData(GL_ARRAY_BUFFER, roomVerts.size() * sizeof(Vertex), roomVerts.data(), GL_STATIC_DRAW);
        m_roomVertexCount = roomVerts.size();
    }
    
    void resizeGL(int w, int h) override {
        glViewport(0, 0, w, h);
    }
    
    void paintGL() override {
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        glUseProgram(m_program);
        
        // Матрицы
        QMatrix4x4 projection, view, model;
        float aspect = (float)width() / (float)height();
        projection.perspective(m_fov, aspect, 0.1f, 100.0f);
        view.lookAt(QVector3D(0, 0, m_camZ), QVector3D(0, 0, 0), QVector3D(0, 1, 0));
        
        glUniformMatrix4fv(glGetUniformLocation(m_program, "projection"), 1, GL_FALSE, projection.constData());
        glUniformMatrix4fv(glGetUniformLocation(m_program, "view"), 1, GL_FALSE, view.constData());
        
        // Освещение
        glUniform3f(glGetUniformLocation(m_program, "lightPos"), 0.0f, 0.9f, 0.0f);
        glUniform3f(glGetUniformLocation(m_program, "lightColor"), 1.0f, 1.0f, 0.9f);
        glUniform3f(glGetUniformLocation(m_program, "viewPos"), 0.0f, 0.0f, m_camZ);
        glUniform1f(glGetUniformLocation(m_program, "ambientStrength"), 0.2f);
        glUniform1f(glGetUniformLocation(m_program, "specularStrength"), 0.5f);
        glUniform1f(glGetUniformLocation(m_program, "shininess"), 32.0f);
        
        // Light 2
        glUniform3f(glGetUniformLocation(m_program, "light2Pos"), m_light2Pos.x(), m_light2Pos.y(), m_light2Pos.z());
        glUniform3f(glGetUniformLocation(m_program, "light2Color"), 0.8f, 0.9f, 1.0f);
        glUniform1i(glGetUniformLocation(m_program, "light2Enabled"), m_light2Enabled ? 1 : 0);
        
        // Переключатели
        glUniform1i(glGetUniformLocation(m_program, "useMirror"), 0);
        glUniform1i(glGetUniformLocation(m_program, "useTransparency"), 0);
        glUniform1i(glGetUniformLocation(m_program, "isMirrorWall"), m_wallMirrorEnabled ? 1 : 0);
        glUniform1i(glGetUniformLocation(m_program, "mirrorWallIndex"), m_mirrorWallIndex);
        
        // Рисуем комнату (6 граней)
        glBindBuffer(GL_ARRAY_BUFFER, m_roomVBO);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(3 * sizeof(float)));
        
        // 6 граней комнаты (каждая по 6 вершин)
        QVector3D roomColors[] = {
            {0.75, 0.0, 0.0},   // Left (red)
            {0.0, 0.75, 0.0},   // Right (green)
            {0.85, 0.85, 0.85}, // Top
            {0.85, 0.85, 0.85}, // Bottom
            {0.85, 0.85, 0.85}, // Back
            {0.85, 0.85, 0.85}  // Front
        };
        
        for (int i = 0; i < 6; ++i) {
            glUniform3f(glGetUniformLocation(m_program, "objectColor"), 
                       roomColors[i].x(), roomColors[i].y(), roomColors[i].z());
            glUniform1i(glGetUniformLocation(m_program, "currentWallIndex"), i);
            model.setToIdentity();
            glUniformMatrix4fv(glGetUniformLocation(m_program, "model"), 1, GL_FALSE, model.constData());
            glDrawArrays(GL_TRIANGLES, i * 6, 6);
        }
        
        // Рисуем куб 1
        glUniform1i(glGetUniformLocation(m_program, "useMirror"), m_cubeMirror ? 1 : 0);
        glUniform1i(glGetUniformLocation(m_program, "useTransparency"), m_cubeTransparent ? 1 : 0);
        if (m_cubeTransparent) glDepthMask(GL_FALSE);
        glUniform3f(glGetUniformLocation(m_program, "objectColor"), 0.8f, 0.8f, 0.8f);
        
        model.setToIdentity();
        model.translate(-0.4f, -0.6f, 0.0f);
        glUniformMatrix4fv(glGetUniformLocation(m_program, "model"), 1, GL_FALSE, model.constData());
        
        glBindBuffer(GL_ARRAY_BUFFER, m_cubeVBO);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(3 * sizeof(float)));
        glDrawArrays(GL_TRIANGLES, 0, m_cubeVertexCount);
        
        if (m_cubeTransparent) glDepthMask(GL_TRUE);
        // Рисуем куб 2
        model.setToIdentity();
        model.translate(0.4f, -0.6f, 0.0f);
        glUniformMatrix4fv(glGetUniformLocation(m_program, "model"), 1, GL_FALSE, model.constData());
        if (m_cubeTransparent) glDepthMask(GL_FALSE);
        glDrawArrays(GL_TRIANGLES, 0, m_cubeVertexCount);
        if (m_cubeTransparent) glDepthMask(GL_TRUE);
        
        // Рисуем сферу
        glUniform1i(glGetUniformLocation(m_program, "useMirror"), m_sphereMirror ? 1 : 0);
        glUniform1i(glGetUniformLocation(m_program, "useTransparency"), m_sphereTransparent ? 1 : 0);
        if (m_sphereTransparent) glDepthMask(GL_FALSE);
        glUniform3f(glGetUniformLocation(m_program, "objectColor"), 0.6f, 0.7f, 0.9f);
        
        model.setToIdentity();
        model.translate(0.0f, -0.5f, 0.2f);
        glUniformMatrix4fv(glGetUniformLocation(m_program, "model"), 1, GL_FALSE, model.constData());
        
        glBindBuffer(GL_ARRAY_BUFFER, m_sphereVBO);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(3 * sizeof(float)));
        glDrawArrays(GL_TRIANGLES, 0, m_sphereVertexCount);
        if (m_sphereTransparent) glDepthMask(GL_TRUE);
        
        glDisableVertexAttribArray(0);
        glDisableVertexAttribArray(1);
        glUseProgram(0);
    }
    
private:
    GLuint m_program = 0;
    GLuint m_cubeVBO = 0, m_sphereVBO = 0, m_roomVBO = 0;
    int m_cubeVertexCount = 0, m_sphereVertexCount = 0, m_roomVertexCount = 0;
    
    bool m_sphereMirror = false, m_cubeMirror = false;
    bool m_sphereTransparent = false, m_cubeTransparent = false;
    bool m_wallMirrorEnabled = false;
    int m_mirrorWallIndex = 0;
    bool m_light2Enabled = true;
    QVector3D m_light2Pos{0.5f, 0.8f, 0.5f};
    float m_camZ = 2.5f, m_fov = 60.0f;
};

// ========== MAIN WINDOW ==========
class MainWindow : public QMainWindow {
    Q_OBJECT
    
public:
    explicit MainWindow(QWidget* parent = nullptr) : QMainWindow(parent) {
        setWindowTitle("Cornell Room - OpenGL");
        resize(1100, 720);
        
        auto* central = new QWidget;
        auto* rootLayout = new QHBoxLayout(central);
        
        m_view = new CornellWidget;
        
        auto* scroll = new QScrollArea;
        scroll->setWidgetResizable(true);
        scroll->setMinimumWidth(280);
        
        auto* controls = new QWidget;
        auto* controlsLayout = new QVBoxLayout(controls);
        
        // Материалы
        auto* matGroup = new QGroupBox("Материалы");
        auto* matLayout = new QVBoxLayout(matGroup);
        auto* sphereMirror = new QCheckBox("Зеркальная сфера");
        auto* cubeMirror = new QCheckBox("Зеркальные кубы");
        auto* sphereTransparent = new QCheckBox("Прозрачная сфера");
        auto* cubeTransparent = new QCheckBox("Прозрачные кубы");
        matLayout->addWidget(sphereMirror);
        matLayout->addWidget(cubeMirror);
        matLayout->addWidget(sphereTransparent);
        matLayout->addWidget(cubeTransparent);
        controlsLayout->addWidget(matGroup);
        
        // Зеркальная стена
        auto* wallGroup = new QGroupBox("Зеркальная стена");
        auto* wallLayout = new QVBoxLayout(wallGroup);
        auto* wallMirror = new QCheckBox("Включить");
        auto* wallBox = new QComboBox;
        wallBox->addItems({"Левая (красная)", "Правая (зелёная)", "Потолок", "Пол", "Задняя", "Передняя"});
        wallLayout->addWidget(wallMirror);
        wallLayout->addWidget(wallBox);
        controlsLayout->addWidget(wallGroup);
        
        // Light 2
        auto* lightGroup = new QGroupBox("Доп. источник света");
        auto* lightLayout = new QFormLayout(lightGroup);
        auto* light2Enabled = new QCheckBox("Включить");
        light2Enabled->setChecked(true);
        auto* light2X = new QDoubleSpinBox; light2X->setRange(-0.9, 0.9); light2X->setValue(0.5);
        auto* light2Y = new QDoubleSpinBox; light2Y->setRange(-0.9, 0.9); light2Y->setValue(0.8);
        auto* light2Z = new QDoubleSpinBox; light2Z->setRange(-0.9, 0.9); light2Z->setValue(0.5);
        lightLayout->addRow(light2Enabled);
        lightLayout->addRow("X:", light2X);
        lightLayout->addRow("Y:", light2Y);
        lightLayout->addRow("Z:", light2Z);
        controlsLayout->addWidget(lightGroup);
        
        // Камера
        auto* camGroup = new QGroupBox("Камера");
        auto* camLayout = new QFormLayout(camGroup);
        auto* camZ = new QDoubleSpinBox; camZ->setRange(1.5, 5.0); camZ->setValue(2.5);
        auto* fov = new QDoubleSpinBox; fov->setRange(30, 100); fov->setValue(60);
        camLayout->addRow("Позиция Z:", camZ);
        camLayout->addRow("FOV:", fov);
        controlsLayout->addWidget(camGroup);
        
        controlsLayout->addStretch();
        scroll->setWidget(controls);
        
        rootLayout->addWidget(scroll);
        rootLayout->addWidget(m_view, 1);
        setCentralWidget(central);
        
        // Коннекты
        connect(sphereMirror, &QCheckBox::toggled, m_view, &CornellWidget::setSphereMirror);
        connect(cubeMirror, &QCheckBox::toggled, m_view, &CornellWidget::setCubeMirror);
        connect(sphereTransparent, &QCheckBox::toggled, m_view, &CornellWidget::setSphereTransparent);
        connect(cubeTransparent, &QCheckBox::toggled, m_view, &CornellWidget::setCubeTransparent);
        connect(wallMirror, &QCheckBox::toggled, m_view, &CornellWidget::setWallMirrorEnabled);
        connect(light2Enabled, &QCheckBox::toggled, m_view, &CornellWidget::setLight2Enabled);
        connect(wallBox, QOverload<int>::of(&QComboBox::currentIndexChanged), m_view, &CornellWidget::setMirrorWall);
        
        auto updateLight = [=]() {
            m_view->setLight2Position(light2X->value(), light2Y->value(), light2Z->value());
        };
        connect(light2X, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, updateLight);
        connect(light2Y, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, updateLight);
        connect(light2Z, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, updateLight);
        
        auto updateCam = [=]() {
            m_view->setCamera(camZ->value(), fov->value());
        };
        connect(camZ, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, updateCam);
        connect(fov, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, updateCam);
    }
    
private:
    CornellWidget* m_view;
};

// ========== MAIN ==========
int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    
    QSurfaceFormat format;
    format.setVersion(3, 3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setDepthBufferSize(24);
    QSurfaceFormat::setDefaultFormat(format);
    
    MainWindow window;
    window.show();
    
    return app.exec();
}

#include "main.moc"
