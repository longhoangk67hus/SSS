#pragma once

#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <QOpenGLFramebufferObject>
#include <QTimer>
#include <QVector>
#include <QMatrix4x4>
#include <QVector3D>
#include <QPoint>

#include "Mesh.h"
#include "camera.h"

class GLWidget : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core
{
    Q_OBJECT

public:
    explicit GLWidget(QWidget *parent = nullptr);
    ~GLWidget() override;

protected:
    // Qt overrides
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;

    // input
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    // ===== INIT =====
    bool loadShader(QOpenGLShaderProgram &prog,
                    const QString &vs,
                    const QString &fs);

    void initQuad();
    void drawQuad();

    void recreateFbos(int w, int h);

    // ===== RENDER PASSES =====
    void passGBuffer();
    void passDepthFront();
    void passDepthBack();
    void passIrradiance();
    void passBlur();
    void passSSSFinal();

private:
    // ===== DATA =====
    QVector<Mesh> m_meshes;
    Camera m_camera;

    QMatrix4x4 m_model;
    QMatrix4x4 m_proj;

    QVector3D m_lightDir = QVector3D(-0.5f, -1.0f, -0.3f).normalized();

    float m_near = 0.1f;
    float m_far  = 100.0f;

    // ===== SHADERS =====
    QOpenGLShaderProgram m_gbufferProgram;
    QOpenGLShaderProgram m_depthProgram;
    QOpenGLShaderProgram m_irradianceProgram;
    QOpenGLShaderProgram m_blurProgram;
    QOpenGLShaderProgram m_sssProgram;

    // ===== FBO =====
    QOpenGLFramebufferObject *m_gbufferFbo = nullptr;
    QOpenGLFramebufferObject *m_depthFrontFbo = nullptr;
    QOpenGLFramebufferObject *m_depthBackFbo  = nullptr;
    QOpenGLFramebufferObject *m_irradianceFbo = nullptr;
    QOpenGLFramebufferObject *m_blurFbo1 = nullptr;
    QOpenGLFramebufferObject *m_blurFbo2 = nullptr;
    QOpenGLFramebufferObject *m_finalFbo = nullptr;

    // ===== TEXTURE HANDLES =====
    GLuint m_gNormalTex = 0;
    GLuint m_gAlbedoTex = 0;

    GLuint m_depthFrontTex = 0;
    GLuint m_depthBackTex = 0;

    GLuint m_irradianceTex = 0;
    GLuint m_blurTex1 = 0;
    GLuint m_blurTex2 = 0;

    GLuint m_finalTex = 0;

    // ===== QUAD =====
    GLuint m_quadVAO = 0;
    GLuint m_quadVBO = 0;

    // ===== INPUT =====
    QPoint m_lastMouse;
    QTimer m_timer;

    // ===== SSS PARAMS =====
    QVector3D m_scatterColor = QVector3D(0.2f, 0.9f, 0.6f); // jade
    float m_thicknessScale = 2.0f;
    float m_intensity = 1.5f;

    // ===== FLAGS =====
    bool m_enableSSS = true;

    // ===== BLUR =====
    static constexpr int BLUR_RADIUS = 4;
    std::vector<float> m_gaussianKernel;

    // ===== CACHE =====
    int m_lastW = -1;
    int m_lastH = -1;
};