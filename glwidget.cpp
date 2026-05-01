#include "glwidget.h"
#include <QMouseEvent>
#include <QWheelEvent>
#include <QDebug>
#include <cmath>

#define SHADOW_RES 4096

GLWidget::GLWidget(QWidget *parent)
    : QOpenGLWidget(parent)
{
    m_enableSSS = true;
    m_intensity = 1.0f;
    m_thicknessScale = 10.0f;
    
    connect(&m_timer, &QTimer::timeout, [this]() { update(); });
}

GLWidget::~GLWidget()
{
    makeCurrent();
    deleteFBOs();
}

void GLWidget::initializeGL()
{
    initializeOpenGLFunctions();
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    loadShader(m_shaderShadow, "../shaders/vertexDepth.vert", "../shaders/fragmentDepth.frag");
    loadShader(m_shaderLighting, "../shaders/vertex.vert", "../shaders/fragment.frag");

    QString modelPath = "D:/Workspace/QT/SSSGems/resources/models/bunny.obj";
    if (!Mesh::loadFromAssimp(modelPath, m_meshes, 999)) {
        qDebug() << "Failed to load model from" << modelPath;
    }
    for (auto &mesh : m_meshes) mesh.upload(this);

    m_lastW = width();
    m_lastH = height();
    initFBOs(width(), height());
}

void GLWidget::resizeGL(int w, int h)
{
    m_proj.setToIdentity();
    m_proj.perspective(45.0f, (float)w / h, 0.01f, 100.0f);
    initFBOs(w, h);
}

void GLWidget::paintGL()
{
    // Light Setup (EXACT SSSGems settings)
    QVector3D lightPos(2.0f, 2.0f, 2.0f); 
    QVector3D lightDir = -lightPos.normalized();
    float lightSize = 5.0f; 

    QMatrix4x4 lightProj;
    lightProj.ortho(-lightSize/2.0f, lightSize/2.0f, -lightSize/2.0f, lightSize/2.0f, -10.0f, 20.0f);
    QMatrix4x4 lightView;
    lightView.lookAt(lightPos, QVector3D(0,0,0), QVector3D(0,1,0));

    QMatrix4x4 bias;
    bias.translate(0.5f, 0.5f, 0.5f);
    bias.scale(0.5f, 0.5f, 0.5f);
    QMatrix4x4 lightBiasProjView = bias * lightProj * lightView;

    // PASS 1: Shadow/Depth Map
    glBindFramebuffer(GL_FRAMEBUFFER, m_fboShadow);
    glViewport(0, 0, SHADOW_RES, SHADOW_RES);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f); // SSSGems default clear
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK); 

    m_shaderShadow.bind();
    m_shaderShadow.setUniformValue("camera.proj", lightProj);
    m_shaderShadow.setUniformValue("camera.view", lightView);
    for (auto &mesh : m_meshes) mesh.draw(this, m_shaderShadow);
    m_shaderShadow.release();

    // PASS 2: Lighting Pass -> Screen
    glBindFramebuffer(GL_FRAMEBUFFER, defaultFramebufferObject());
    glViewport(0, 0, width(), height());
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glCullFace(GL_BACK);

    m_shaderLighting.bind();
    m_shaderLighting.setUniformValue("camera.proj", m_proj);
    m_shaderLighting.setUniformValue("camera.view", m_camera.viewMatrix());
    
    // Fill all DirectionalLightData uniforms
    m_shaderLighting.setUniformValue("light.biasProjView", lightBiasProjView);
    m_shaderLighting.setUniformValue("light.projView", lightProj * lightView);
    m_shaderLighting.setUniformValue("light.view", lightView);
    m_shaderLighting.setUniformValue("light.dir", lightDir);

    glActiveTexture(GL_TEXTURE0); 
    glBindTexture(GL_TEXTURE_2D, m_texShadowDist);
    m_shaderLighting.setUniformValue("texDepth", 0);

    glActiveTexture(GL_TEXTURE1); 
    glBindTexture(GL_TEXTURE_2D, m_texShadowDepth);
    m_shaderLighting.setUniformValue("texShadow", 1);

    for (auto &mesh : m_meshes) mesh.draw(this, m_shaderLighting);
    m_shaderLighting.release();
}

void GLWidget::initFBOs(int w, int h)
{
    if (w == m_lastW && h == m_lastH && m_fboShadow != 0) return;
    deleteFBOs();

    glGenFramebuffers(1, &m_fboShadow);
    glBindFramebuffer(GL_FRAMEBUFFER, m_fboShadow);

    glGenTextures(1, &m_texShadowDist);
    glBindTexture(GL_TEXTURE_2D, m_texShadowDist);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, SHADOW_RES, SHADOW_RES, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_texShadowDist, 0);

    glGenTextures(1, &m_texShadowDepth);
    glBindTexture(GL_TEXTURE_2D, m_texShadowDepth);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F, SHADOW_RES, SHADOW_RES, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, m_texShadowDepth, 0);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    m_lastW = w; m_lastH = h;
}

void GLWidget::deleteFBOs()
{
    if (m_fboShadow) glDeleteFramebuffers(1, &m_fboShadow);
    if (m_texShadowDist) glDeleteTextures(1, &m_texShadowDist);
    if (m_texShadowDepth) glDeleteTextures(1, &m_texShadowDepth);
    m_fboShadow = 0; m_texShadowDist = 0; m_texShadowDepth = 0;
}

bool GLWidget::loadShader(QOpenGLShaderProgram &prog, const QString &vs, const QString &fs)
{
    prog.removeAllShaders();
    if (!prog.addShaderFromSourceFile(QOpenGLShader::Vertex, vs)) return false;
    if (!prog.addShaderFromSourceFile(QOpenGLShader::Fragment, fs)) return false;
    return prog.link();
}

void GLWidget::mousePressEvent(QMouseEvent *event) { m_lastMouse = event->pos(); }
void GLWidget::mouseMoveEvent(QMouseEvent *event) {
    int dx = event->x() - m_lastMouse.x();
    int dy = event->y() - m_lastMouse.y();
    m_camera.rotate(dx, dy);
    m_lastMouse = event->pos();
    update();
}
void GLWidget::wheelEvent(QWheelEvent *event) {
    m_camera.zoom(event->angleDelta().y() > 0 ? 1 : -1);
    update();
}