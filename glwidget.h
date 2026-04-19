#pragma once

#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <QOpenGLFramebufferObject>
#include <QTimer>
#include <QVector2D>
#include <QVector3D>

#include "Mesh.h"
#include "camera.h"

// Forward declare texture loader
TextureData loadTextureFromPath(const QString &filePath, QOpenGLFunctions_3_3_Core *gl);

class GLWidget : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core
{
    Q_OBJECT
public:
    explicit GLWidget(QWidget *parent = nullptr);
    ~GLWidget() override;

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;

    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    bool loadShaderProgram(QOpenGLShaderProgram &program, const QString &vertPath, const QString &fragPath);
    void initQuad();
    void recreateFbos(int width, int height);

    Mesh m_mesh;
    Camera m_camera;

    // SSS Pipeline shaders
    QOpenGLShaderProgram m_gbufferProgram;           // Pass 1: G-buffer
    QOpenGLShaderProgram m_depthFrontProgram;        // Pass 2: Front depth
    QOpenGLShaderProgram m_depthBackProgram;         // Pass 3: Back depth
    QOpenGLShaderProgram m_blurProgram;              // Pass 4-5: Separable blur
    QOpenGLShaderProgram m_ssssFinalProgram;         // Pass 6: SSS final
    QOpenGLShaderProgram m_screenProgram;            // Final screen blit

    // SSS Pipeline FBOs
    QOpenGLFramebufferObject *m_gbufferFbo = nullptr;        // G-buffer
    QOpenGLFramebufferObject *m_depthFrontFbo = nullptr;     // Front depth
    QOpenGLFramebufferObject *m_depthBackFbo = nullptr;      // Back depth
    QOpenGLFramebufferObject *m_irradianceFbo = nullptr;     // Irradiance before blur
    QOpenGLFramebufferObject *m_blurFbo1 = nullptr;          // Blur pass 1 (horizontal)
    QOpenGLFramebufferObject *m_blurFbo2 = nullptr;          // Blur pass 2 (vertical)
    QOpenGLFramebufferObject *m_sssResultFbo = nullptr;      // Final SSS result

    GLuint m_quadVao = 0;
    GLuint m_quadVbo = 0;
    QPoint m_lastMouse;
    QTimer m_frameTimer;

    QMatrix4x4 m_model;
    QMatrix4x4 m_proj;

    QVector3D m_lightPos = QVector3D(0.0f, 0.0f, 2.5f);

    // Jade material parameters
    QVector3D m_jadeScatterColor = QVector3D(0.2f, 0.9f, 0.6f);  // Green scatter for jade
    float m_jadeThicknessScale = 2.0f;
    float m_jadeIntensity = 1.5f;

    // SSS toggle
    bool m_sssEnabled = true;

    // Gaussian blur parameters
    static constexpr int BLUR_RADIUS = 8;
    static constexpr float BLUR_SIGMA = 2.0f;
    std::vector<float> m_gaussianKernel;
    float m_near = 0.1f;
    float m_far = 100.0f;
};
