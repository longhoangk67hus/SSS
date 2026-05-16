#pragma once

#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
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
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;

    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    // Helper to create FBOs
    void initFBOs(int w, int h);
    void deleteFBOs();

    // Helper to load shaders
    bool loadShader(QOpenGLShaderProgram &prog, const QString &vs, const QString &fs);

private:
    // Model and Camera
    QVector<Mesh> m_meshes;
    Camera m_camera;
    QMatrix4x4 m_proj;
    QTimer m_timer;

    // Shaders
    QOpenGLShaderProgram m_shaderShadow;   // Pass 1
    QOpenGLShaderProgram m_shaderLighting; // Pass 2
    QOpenGLShaderProgram m_shaderBlur;     // Pass 3 & 4
    QOpenGLShaderProgram m_shaderCombine; // Pass 5: combine



    // FBOs & Textures
    GLuint m_fboShadow = 0;
    GLuint m_texShadowDepth = 0; // Standard depth map [0,1]
    GLuint m_texShadowDist = 0;  // Linear distance map (SSSGems style)

    GLuint m_fboA = 0;
    GLuint m_texColorA = 0;      // RGB: Color, A: SSS Strength
    GLuint m_texDepthA = 0;      // Scene linear depth for blur

    GLuint m_fboB = 0;
    GLuint m_texColorB = 0;      // Intermediate blur result

    // Post-processing Quad
    GLuint m_quadVAO = 0;
    GLuint m_quadVBO = 0;

    // FBO C
    GLuint m_fboC      = 0;
    GLuint m_texColorC = 0;

    struct SSSProfile {
        QString name;
        QVector3D scatterColor;
        float thicknessScale;
        float sssWidth;
    };
    QVector<SSSProfile> m_profiles;
    int m_currentProfileIdx = 0;

    float m_intensity = 1.0f;
    bool m_enableSSS = true;

    // Input state
    QPoint m_lastMouse;
    int m_lastW = -1;
    int m_lastH = -1;
};