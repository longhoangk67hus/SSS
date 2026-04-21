#include "glwidget.h"
#include <QMouseEvent>
#include <QWheelEvent>
#include <QKeyEvent>
#include <iostream>
#include <cmath>
#include <vector>

// =====================
// Gaussian Kernel Generator
// =====================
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

// =====================
// Constructor / Destructor
// =====================
GLWidget::GLWidget(QWidget *parent) : QOpenGLWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);
    m_gaussianKernel = GenerateGaussianKernel(BLUR_RADIUS, 2.0f);
}

GLWidget::~GLWidget() {
    makeCurrent();
    if (m_quadVAO) glDeleteVertexArrays(1, &m_quadVAO);
    if (m_quadVBO) glDeleteBuffers(1, &m_quadVBO);
    delete m_gbufferFbo; delete m_depthFrontFbo; delete m_depthBackFbo;
    delete m_irradianceFbo; delete m_blurFbo1; delete m_blurFbo2; delete m_finalFbo;
    doneCurrent();
}

// =====================
// Initialize
// =====================
void GLWidget::initializeGL() {
    initializeOpenGLFunctions();
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    QString shaderPath = "D:/Workspace/QT/sss/shaders";
    loadShader(m_gbufferProgram, 
               shaderPath + "/gbuffer.vert", 
               shaderPath + "/gbuffer.frag");
    loadShader(m_depthProgram, 
               shaderPath + "/depth.vert", 
               shaderPath + "/depth.frag");
    loadShader(m_irradianceProgram, 
               shaderPath + "/quad.vert", 
               shaderPath + "/irradiance.frag");
    loadShader(m_blurProgram, 
               shaderPath + "/quad.vert", 
               shaderPath + "/blur.frag");
    loadShader(m_sssProgram, 
               shaderPath + "/quad.vert", 
               shaderPath + "/frag_sss_final.glsl");

    initQuad();

    // Load OBJ or FBX model - only first mesh
    QString modelPath = "D:/Workspace/QT/sss/Model/zen_monk_GOLD.obj";
    if (Mesh::loadFromAssimp(modelPath, m_meshes, 1)) {
        for (auto &mesh : m_meshes) mesh.upload(this);
        
        // Load texture for mesh
        QString texturePath = "D:/Workspace/QT/sss/Texture/nefrit_zedun_texture_BaseColor.png";
        std::cerr << "Loading texture: " << texturePath.toStdString() << "\n";
        for (auto &mesh : m_meshes) {
            mesh.material().albedo = Mesh::loadTexture(texturePath, this);
            if (mesh.material().albedo.isValid()) {
                std::cerr << "Texture loaded OK, ID: " << mesh.material().albedo.id << "\n";
            } else {
                std::cerr << "Texture FAILED to load!\n";
            }
        }
        
        int totalVerts = 0;
        for (const auto &mesh : m_meshes) totalVerts += mesh.vertexCount();
        std::cerr << "Loaded " << m_meshes.size() << " meshes, " 
                  << totalVerts << " vertices\n";
    } else {
        std::cerr << "Failed to load model: " << modelPath.toStdString() << "\n";
    }

    m_model.setToIdentity();
    m_model.scale(1.0f);  // Scale up 10x from before

    // Set initial projection
    m_proj.setToIdentity();
    m_proj.perspective(45.0f, (float)width() / (float)height(), m_near, m_far);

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

    // SSS pipeline with light gray background
    glClearColor(0.7f, 0.7f, 0.7f, 1.0f);  // Light gray background
    
    passGBuffer();
    passDepthFront();
    passDepthBack();
    passIrradiance();
    passBlur();
    passSSSFinal();
}

// =====================
// PASS: G-Buffer
// =====================
void GLWidget::passGBuffer() {
    m_gbufferFbo->bind();
    glViewport(0, 0, m_gbufferFbo->width(), m_gbufferFbo->height());
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);

    QMatrix4x4 view = m_camera.viewMatrix();

    m_gbufferProgram.bind();
    m_gbufferProgram.setUniformValue("model", m_model);
    m_gbufferProgram.setUniformValue("view", view);
    m_gbufferProgram.setUniformValue("projection", m_proj);
    for (auto &mesh : m_meshes) mesh.draw(this, m_gbufferProgram);
    m_gbufferProgram.release();

    m_gbufferFbo->release();
}

// =====================
// PASS: Depth Front
// =====================
void GLWidget::passDepthFront() {
    m_depthFrontFbo->bind();
    glViewport(0, 0, m_depthFrontFbo->width(), m_depthFrontFbo->height());
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glEnable(GL_DEPTH_TEST);

    QMatrix4x4 view = m_camera.viewMatrix();

    m_depthProgram.bind();
    m_depthProgram.setUniformValue("model", m_model);
    m_depthProgram.setUniformValue("view", view);
    m_depthProgram.setUniformValue("projection", m_proj);
    for (auto &mesh : m_meshes) mesh.draw(this, m_depthProgram);
    m_depthProgram.release();

    glDisable(GL_CULL_FACE);
    m_depthFrontFbo->release();
}

// =====================
// PASS: Depth Back
// =====================
void GLWidget::passDepthBack() {
    m_depthBackFbo->bind();
    glViewport(0, 0, m_depthBackFbo->width(), m_depthBackFbo->height());
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_FRONT);
    glEnable(GL_DEPTH_TEST);

    QMatrix4x4 view = m_camera.viewMatrix();

    m_depthProgram.bind();
    m_depthProgram.setUniformValue("model", m_model);
    m_depthProgram.setUniformValue("view", view);
    m_depthProgram.setUniformValue("projection", m_proj);
    for (auto &mesh : m_meshes) mesh.draw(this, m_depthProgram);
    m_depthProgram.release();

    glDisable(GL_CULL_FACE);
    m_depthBackFbo->release();
}

// =====================
// PASS: Irradiance
// =====================
void GLWidget::passIrradiance() {
    m_irradianceFbo->bind();
    glViewport(0, 0, m_irradianceFbo->width(), m_irradianceFbo->height());
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);

    QMatrix4x4 view = m_camera.viewMatrix();

    m_irradianceProgram.bind();
    m_irradianceProgram.setUniformValue("model", m_model);
    m_irradianceProgram.setUniformValue("view", view);
    m_irradianceProgram.setUniformValue("projection", m_proj);
    m_irradianceProgram.setUniformValue("lightDir", m_lightDir);
    for (auto &mesh : m_meshes) mesh.draw(this, m_irradianceProgram);
    m_irradianceProgram.release();

    m_irradianceFbo->release();
}

// =====================
// PASS: Blur (2 passes)
// =====================
void GLWidget::passBlur() {
    // Blur Horizontal
    m_blurFbo1->bind();
    glViewport(0, 0, m_blurFbo1->width(), m_blurFbo1->height());
    glClear(GL_COLOR_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);

    m_blurProgram.bind();
    m_blurProgram.setUniformValue("image", 0);
    m_blurProgram.setUniformValue("horizontal", true);
    float texelSize = 1.0f / m_blurFbo1->width();
    m_blurProgram.setUniformValue("texOffset", texelSize);
    for (size_t i = 0; i < m_gaussianKernel.size() && i < 5; i++) {
        m_blurProgram.setUniformValue(
            ("kernel[" + std::to_string(i) + "]").c_str(),
            (float)m_gaussianKernel[i]);
    }
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_irradianceFbo->texture());
    drawQuad();
    m_blurProgram.release();
    m_blurFbo1->release();

    // Blur Vertical
    m_blurFbo2->bind();
    glViewport(0, 0, m_blurFbo2->width(), m_blurFbo2->height());
    glClear(GL_COLOR_BUFFER_BIT);

    m_blurProgram.bind();
    m_blurProgram.setUniformValue("image", 0);
    m_blurProgram.setUniformValue("horizontal", false);
    texelSize = 1.0f / m_blurFbo2->height();
    m_blurProgram.setUniformValue("texOffset", texelSize);
    for (size_t i = 0; i < m_gaussianKernel.size() && i < 5; i++) {
        m_blurProgram.setUniformValue(
            ("kernel[" + std::to_string(i) + "]").c_str(),
            (float)m_gaussianKernel[i]);
    }
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_blurFbo1->texture());
    drawQuad();
    m_blurProgram.release();
    m_blurFbo2->release();

    glEnable(GL_DEPTH_TEST);
}

// =====================
// PASS: SSS Final
// =====================
void GLWidget::passSSSFinal() {
    glBindFramebuffer(GL_FRAMEBUFFER, defaultFramebufferObject());
    glViewport(0, 0, width(), height());
    glClearColor(0.7f, 0.7f, 0.7f, 1.0f);  // Light gray background
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);

    QMatrix4x4 view = m_camera.viewMatrix();

    // Just render mesh with base albedo
    m_gbufferProgram.bind();
    m_gbufferProgram.setUniformValue("model", m_model);
    m_gbufferProgram.setUniformValue("view", view);
    m_gbufferProgram.setUniformValue("projection", m_proj);
    // Set sampler uniforms
    m_gbufferProgram.setUniformValue("albedoTex", 0);
    m_gbufferProgram.setUniformValue("normalTex", 1);
    for (auto &mesh : m_meshes) mesh.draw(this, m_gbufferProgram);
    m_gbufferProgram.release();
}

// =====================
// Helper: Load Shader
// =====================
bool GLWidget::loadShader(QOpenGLShaderProgram &prog,
                          const QString &vs,
                          const QString &fs) {
    prog.removeAllShaders();
    bool ok = prog.addShaderFromSourceFile(QOpenGLShader::Vertex, vs);
    ok &= prog.addShaderFromSourceFile(QOpenGLShader::Fragment, fs);
    ok &= prog.link();
    if (!ok) std::cerr << "Shader error: " << prog.log().toStdString() << "\n";
    return ok;
}

// =====================
// Helper: Init Quad
// =====================
void GLWidget::initQuad() {
    float v[] = {
        -1, 1, 0, 1,    // top-left
        -1, -1, 0, 0,   // bottom-left
        1, -1, 1, 0,    // bottom-right
        -1, 1, 0, 1,    // top-left
        1, -1, 1, 0,    // bottom-right
        1, 1, 1, 1      // top-right
    };

    glGenVertexArrays(1, &m_quadVAO);
    glGenBuffers(1, &m_quadVBO);
    glBindVertexArray(m_quadVAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_quadVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, 0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 16, (void*)8);

    glBindVertexArray(0);
}

void GLWidget::drawQuad() {
    glBindVertexArray(m_quadVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}

// =====================
// Helper: Recreate FBOs
// =====================
void GLWidget::recreateFbos(int w, int h) {
    if (w == m_lastW && h == m_lastH) return;
    m_lastW = w; m_lastH = h;
    if (w <= 0 || h <= 0) return;

    delete m_gbufferFbo; delete m_depthFrontFbo; delete m_depthBackFbo;
    delete m_irradianceFbo; delete m_blurFbo1; delete m_blurFbo2; delete m_finalFbo;

    QOpenGLFramebufferObjectFormat fmt;
    fmt.setAttachment(QOpenGLFramebufferObject::CombinedDepthStencil);

    m_gbufferFbo = new QOpenGLFramebufferObject(w, h, fmt);
    m_depthFrontFbo = new QOpenGLFramebufferObject(w, h, fmt);
    m_depthBackFbo = new QOpenGLFramebufferObject(w, h, fmt);
    m_irradianceFbo = new QOpenGLFramebufferObject(w, h, fmt);
    m_blurFbo1 = new QOpenGLFramebufferObject(w, h, fmt);
    m_blurFbo2 = new QOpenGLFramebufferObject(w, h, fmt);
    m_finalFbo = new QOpenGLFramebufferObject(w, h, fmt);
}

// =====================
// Input Events
// =====================
void GLWidget::mousePressEvent(QMouseEvent *e) {
    m_lastMouse = e->pos();
}

void GLWidget::mouseMoveEvent(QMouseEvent *e) {
    QPoint d = e->pos() - m_lastMouse;
    m_lastMouse = e->pos();
    if (e->buttons() & Qt::LeftButton) {
        m_camera.rotate(d.x() * 0.005f, -d.y() * 0.005f);
        update();
    } else if (e->buttons() & Qt::RightButton) {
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
    } else if (e->key() == Qt::Key_Escape) {
        if (auto *w = window()) w->close();
    }
    QOpenGLWidget::keyPressEvent(e);
}
