#include "glwidget.h"
#include <QMouseEvent>
#include <QWheelEvent>
#include <QKeyEvent>
#include <iostream>
#include <cmath>
#include <vector>

std::vector<float> GenerateGaussianKernel(int radius, float sigma) {
    std::vector<float> kernel(radius + 1);
    float sum = 0.0f;
    for (int i = 0; i <= radius; i++) {
        float x = (float)i;
        kernel[i] = std::exp(-(x * x) / (2.0f * sigma * sigma));
        sum += (i == 0 ? 1.0f : 2.0f) * kernel[i];
    }
    for (int i = 0; i <= radius; i++) kernel[i] /= sum;
    return kernel;
}

GLWidget::GLWidget(QWidget *parent) : QOpenGLWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);
    m_gaussianKernel = GenerateGaussianKernel(BLUR_RADIUS, BLUR_SIGMA);
}

GLWidget::~GLWidget() {
    makeCurrent();
    if (m_quadVao) glDeleteVertexArrays(1, &m_quadVao);
    if (m_quadVbo) glDeleteBuffers(1, &m_quadVbo);
    delete m_gbufferFbo; delete m_depthFrontFbo; delete m_depthBackFbo;
    delete m_irradianceFbo; delete m_blurFbo1; delete m_blurFbo2; delete m_sssResultFbo;
    doneCurrent();
}

void GLWidget::initializeGL() {
    initializeOpenGLFunctions();
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);  // TEST: màu đen
    QString shaderPath = "D:/Workspace/QT/sss/shaders";
    loadShaderProgram(m_gbufferProgram, shaderPath + "/vert_gbuffer.glsl", shaderPath + "/frag_gbuffer.glsl");
    loadShaderProgram(m_depthFrontProgram, shaderPath + "/vert_depth.glsl", shaderPath + "/frag_depth_front.glsl");
    loadShaderProgram(m_depthBackProgram, shaderPath + "/vert_depth.glsl", shaderPath + "/frag_depth_back.glsl");
    loadShaderProgram(m_irradianceProgram, shaderPath + "/vert_irradiance.glsl", shaderPath + "/frag_irradiance.glsl");
    loadShaderProgram(m_blurProgram, shaderPath + "/vert_blur.glsl", shaderPath + "/frag_blur.glsl");
    loadShaderProgram(m_ssssFinalProgram, shaderPath + "/vert_sss_final.glsl", shaderPath + "/frag_sss_final.glsl");
    loadShaderProgram(m_screenProgram, shaderPath + "/fbo_vert.glsl", shaderPath + "/fbo_frag.glsl");
    initQuad();
    QString modelPath = "D:/Workspace/QT/sss/Model/skatin_jade_dragon.glb";
    if (Mesh::loadFromAssimp(modelPath, m_meshes)) {
        for (auto &mesh : m_meshes) mesh.upload(this);
        int totalVerts = 0;
        for (const auto &mesh : m_meshes) totalVerts += mesh.vertexCount();
        std::cerr << "Loaded " << m_meshes.size() << " meshes, " << totalVerts << " vertices\n";
    }
    m_model.setToIdentity(); m_model.scale(0.1f);
    recreateFbos(width(), height());
}

void GLWidget::resizeGL(int w, int h) {
    glViewport(0, 0, w, h);
    m_proj.setToIdentity();
    m_proj.perspective(45.0f, (float)w / (float)h, m_near, m_far);
    recreateFbos(w, h);
}

void GLWidget::paintGL() {
    if (m_meshes.isEmpty()) return;
    QMatrix4x4 view = m_camera.viewMatrix();
    QVector3D lightPos(0, 0, 2.5f);
    static int frameCount = 0;
    if (frameCount++ % 60 == 0) std::cerr << "Frame " << frameCount << "\n";

    m_gbufferFbo->bind();
    glViewport(0, 0, m_gbufferFbo->width(), m_gbufferFbo->height());
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    m_gbufferProgram.bind();
    m_gbufferProgram.setUniformValue("model", m_model);
    m_gbufferProgram.setUniformValue("view", view);
    m_gbufferProgram.setUniformValue("projection", m_proj);
    for (auto &mesh : m_meshes) mesh.draw(this);
    m_gbufferProgram.release();
    m_gbufferFbo->release();

    m_depthFrontFbo->bind();
    glViewport(0, 0, m_depthFrontFbo->width(), m_depthFrontFbo->height());
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    m_depthFrontProgram.bind();
    m_depthFrontProgram.setUniformValue("model", m_model);
    m_depthFrontProgram.setUniformValue("view", view);
    m_depthFrontProgram.setUniformValue("projection", m_proj);
    m_depthFrontProgram.setUniformValue("near", m_near);
    m_depthFrontProgram.setUniformValue("far", m_far);
    for (auto &mesh : m_meshes) mesh.draw(this);
    m_depthFrontProgram.release();
    m_depthFrontFbo->release();

    m_depthBackFbo->bind();
    glViewport(0, 0, m_depthBackFbo->width(), m_depthBackFbo->height());
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glCullFace(GL_FRONT);
    m_depthBackProgram.bind();
    m_depthBackProgram.setUniformValue("model", m_model);
    m_depthBackProgram.setUniformValue("view", view);
    m_depthBackProgram.setUniformValue("projection", m_proj);
    m_depthBackProgram.setUniformValue("near", m_near);
    m_depthBackProgram.setUniformValue("far", m_far);
    for (auto &mesh : m_meshes) mesh.draw(this);
    m_depthBackProgram.release();
    m_depthBackFbo->release();
    glDisable(GL_CULL_FACE);

    m_irradianceFbo->bind();
    glViewport(0, 0, m_irradianceFbo->width(), m_irradianceFbo->height());
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    m_irradianceProgram.bind();
    m_irradianceProgram.setUniformValue("model", m_model);
    m_irradianceProgram.setUniformValue("view", view);
    m_irradianceProgram.setUniformValue("projection", m_proj);
    QVector3D lightDir = QVector3D(0, 1, 1).normalized();
    m_irradianceProgram.setUniformValue("lightDir", lightDir);
    for (auto &mesh : m_meshes) mesh.draw(this);
    m_irradianceProgram.release();
    m_irradianceFbo->release();

    m_blurFbo1->bind();
    glViewport(0, 0, m_blurFbo1->width(), m_blurFbo1->height());
    glClear(GL_COLOR_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    m_blurProgram.bind();
    m_blurProgram.setUniformValue("image", 0);
    m_blurProgram.setUniformValue("horizontal", true);
    float texelSize = 1.0f / m_blurFbo1->width();
    m_blurProgram.setUniformValue("texOffset", texelSize);
    for (size_t i = 0; i < m_gaussianKernel.size() && i < 5; i++)
        m_blurProgram.setUniformValue(("kernel[" + std::to_string(i) + "]").c_str(), (float)m_gaussianKernel[i]);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_irradianceFbo->texture());
    drawQuad();
    m_blurProgram.release();
    m_blurFbo1->release();

    m_blurFbo2->bind();
    glViewport(0, 0, m_blurFbo2->width(), m_blurFbo2->height());
    glClear(GL_COLOR_BUFFER_BIT);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_blurFbo1->texture());
    drawQuad();
    m_blurProgram.release();
    m_blurFbo2->release();
    glEnable(GL_DEPTH_TEST);

    // Render final output: model + irradiance + blur + SSS
    glBindFramebuffer(GL_FRAMEBUFFER, defaultFramebufferObject());
    glViewport(0, 0, width(), height());
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    
    // 1. Render G-buffer (base color)
    m_gbufferProgram.bind();
    m_gbufferProgram.setUniformValue("model", m_model);
    m_gbufferProgram.setUniformValue("view", view);
    m_gbufferProgram.setUniformValue("projection", m_proj);
    for (auto &mesh : m_meshes) mesh.draw(this);
    m_gbufferProgram.release();
    
    // 2. Overlay irradiance (diffuse - lighten thin areas for translucency)
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);  // Screen blend - lighten
    m_irradianceProgram.bind();
    m_irradianceProgram.setUniformValue("model", m_model);
    m_irradianceProgram.setUniformValue("view", view);
    m_irradianceProgram.setUniformValue("projection", m_proj);
    m_irradianceProgram.setUniformValue("lightDir", lightDir);
    for (auto &mesh : m_meshes) mesh.draw(this);
    m_irradianceProgram.release();
    glDisable(GL_BLEND);
}

bool GLWidget::loadShaderProgram(QOpenGLShaderProgram &prog, const QString &vert, const QString &frag) {
    prog.removeAllShaders();
    bool ok = prog.addShaderFromSourceFile(QOpenGLShader::Vertex, vert);
    ok &= prog.addShaderFromSourceFile(QOpenGLShader::Fragment, frag);
    ok &= prog.link();
    if (!ok) std::cerr << "Error: " << prog.log().toStdString() << "\n";
    return ok;
}

void GLWidget::initQuad() {
    float v[] = {-1,1,0,1,-1,-1,0,0,1,-1,1,0,-1,1,0,1,1,-1,1,0,1,1,1,1};
    glGenVertexArrays(1, &m_quadVao);
    glGenBuffers(1, &m_quadVbo);
    glBindVertexArray(m_quadVao);
    glBindBuffer(GL_ARRAY_BUFFER, m_quadVbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, 0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 16, (void*)8);
    glBindVertexArray(0);
}

void GLWidget::drawQuad() {
    glBindVertexArray(m_quadVao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}

void GLWidget::recreateFbos(int w, int h) {
    if (w == m_lastFboWidth && h == m_lastFboHeight) return;
    m_lastFboWidth = w; m_lastFboHeight = h;
    if (w <= 0 || h <= 0) return;
    delete m_gbufferFbo; delete m_depthFrontFbo; delete m_depthBackFbo;
    delete m_irradianceFbo; delete m_blurFbo1; delete m_blurFbo2; delete m_sssResultFbo;
    QOpenGLFramebufferObjectFormat fmt;
    fmt.setAttachment(QOpenGLFramebufferObject::CombinedDepthStencil);
    m_gbufferFbo = new QOpenGLFramebufferObject(w, h, fmt);
    m_depthFrontFbo = new QOpenGLFramebufferObject(w, h, fmt);
    m_depthBackFbo = new QOpenGLFramebufferObject(w, h, fmt);
    m_irradianceFbo = new QOpenGLFramebufferObject(w, h, fmt);
    m_blurFbo1 = new QOpenGLFramebufferObject(w, h, fmt);
    m_blurFbo2 = new QOpenGLFramebufferObject(w, h, fmt);
    m_sssResultFbo = new QOpenGLFramebufferObject(w, h, fmt);
}

void GLWidget::mousePressEvent(QMouseEvent *e) { 
    m_lastMouse = e->pos(); 
}
void GLWidget::mouseMoveEvent(QMouseEvent *e) {
    QPoint d = e->pos() - m_lastMouse;
    m_lastMouse = e->pos();
    if (e->buttons() & Qt::LeftButton) {
        m_camera.rotate(d.x() * 0.005f, -d.y() * 0.005f);
        update();
    }
    else if (e->buttons() & Qt::RightButton) {
        m_camera.pan(d.x(), d.y());
        update();
    }
}
void GLWidget::wheelEvent(QWheelEvent *e) { 
    m_camera.zoom(-e->angleDelta().y() / 120.0f * 0.2f); 
    update();
}
void GLWidget::keyPressEvent(QKeyEvent *e) {
    if (e->key() == Qt::Key_R) {
        m_camera.reset();
        update();
    }
    else if (e->key() == Qt::Key_Escape) if (auto *w = window()) w->close();
    QOpenGLWidget::keyPressEvent(e);
}
