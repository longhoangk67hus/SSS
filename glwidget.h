#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <QOpenGLFramebufferObject>
#include <QTimer>
#include <QVector2D>
#include <QVector3D>

#include "mesh.h"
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

    QOpenGLShaderProgram m_shadowProgram;
    QOpenGLShaderProgram m_irradianceProgram;
    QOpenGLShaderProgram m_screenProgram;
    QOpenGLShaderProgram m_ssssProgram;
    QOpenGLShaderProgram m_blurProgram;

    QOpenGLFramebufferObject *m_shadowFbo = nullptr;
    QOpenGLFramebufferObject *m_irradianceFbo = nullptr;
    QOpenGLFramebufferObject *m_ssssFbo = nullptr;
    QOpenGLFramebufferObject *m_blurFbo1 = nullptr;
    QOpenGLFramebufferObject *m_blurFbo2 = nullptr;

    GLuint m_quadVao = 0;
    GLuint m_quadVbo = 0;

    QMatrix4x4 m_model;
    QMatrix4x4 m_proj;
    QMatrix4x4 m_lightProj;

    QVector3D m_lightPos = QVector3D(0.0f, 0.0f, 2.5f);
    QVector3D m_objectColor = QVector3D(0.7f, 0.4f, 0.4f);
    float m_transmittanceScale = 0.15f;  // Reduced from 0.5
    float m_powBase = 2.0f;
    float m_powFactor = 1.5f;

    // SSSS parameters
    float m_sssIntensity = 1.5f;  // Reduced from 3.0
    float m_sssWidth = 1.0f;
    int m_sssEnabled = 1;

    QPoint m_lastMouse;

    QTimer m_frameTimer;
};
