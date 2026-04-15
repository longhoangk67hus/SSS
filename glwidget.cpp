#include "glwidget.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QFileInfo>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QKeyEvent>
#include <QDebug>

namespace {
constexpr int kSampleCount = 13;
const QVector2D kSamplePositions[kSampleCount] = {
    {0.000000f, 0.000000f},
    {1.633992f, 0.036795f},
    {0.177801f, 1.717593f},
    {-0.194906f, 0.091094f},
    {-0.239737f, -0.220217f},
    {-0.003530f, -0.118219f},
    {1.320107f, -0.181542f},
    {5.970690f, 0.253378f},
    {-1.089250f, 4.958349f},
    {-4.015465f, 4.156699f},
    {-4.063099f, -4.110150f},
    {-0.638605f, -6.297663f},
    {2.542348f, -3.245901f}
};

const QVector3D kSampleWeights[kSampleCount] = {
    {0.220441f, 0.487000f, 0.635000f},
    {0.076356f, 0.064487f, 0.039097f},
    {0.116515f, 0.103222f, 0.064912f},
    {0.064844f, 0.086388f, 0.062272f},
    {0.131798f, 0.151695f, 0.103676f},
    {0.025690f, 0.042728f, 0.033003f},
    {0.048593f, 0.064740f, 0.046131f},
    {0.048092f, 0.003042f, 0.000400f},
    {0.048845f, 0.005406f, 0.001222f},
    {0.051322f, 0.006034f, 0.001420f},
    {0.061428f, 0.009152f, 0.002511f},
    {0.030936f, 0.002868f, 0.000652f},
    {0.073580f, 0.023239f, 0.009703f}
};
} // namespace

GLWidget::GLWidget(QWidget *parent)
    : QOpenGLWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    m_frameTimer.setInterval(16);
    connect(&m_frameTimer, &QTimer::timeout, this, QOverload<>::of(&GLWidget::update));
    m_frameTimer.start();
}

GLWidget::~GLWidget()
{
    makeCurrent();
    if (m_quadVao != 0)
        glDeleteVertexArrays(1, &m_quadVao);
    if (m_quadVbo != 0)
        glDeleteBuffers(1, &m_quadVbo);
    delete m_shadowFbo;
    delete m_irradianceFbo;
    delete m_ssssFbo;
    doneCurrent();
}

void GLWidget::initializeGL()
{
    initializeOpenGLFunctions();
    glEnable(GL_DEPTH_TEST);

    // Use absolute paths directly
    const QString projectRoot = "D:/Workspace/QT/sss";
    const QString shadersPath = projectRoot + "/shaders";

    // Log to file
    QFile logFile("D:/Workspace/QT/sss/init_log.txt");
    if (logFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&logFile);
        out << "InitializeGL started\n";
        logFile.close();
    }

    const QString shadowVert = shadersPath + "/vert_shadowmap.glsl";
    const QString shadowFrag = shadersPath + "/frag_shadowmap.glsl";
    const QString ssssVert = shadersPath + "/vert_ssss.glsl";
    const QString ssssFrag = shadersPath + "/frag_ssss.glsl";
    const QString screenVert = shadersPath + "/fbo_vert.glsl";
    const QString screenFrag = shadersPath + "/fbo_frag.glsl";

    if (!loadShaderProgram(m_shadowProgram, shadowVert, shadowFrag))
        qWarning() << "Failed to load shadowmap shader";
    if (!loadShaderProgram(m_ssssProgram, ssssVert, ssssFrag))
        qWarning() << "Failed to load SSSS shader";
    if (!loadShaderProgram(m_screenProgram, screenVert, screenFrag))
        qWarning() << "Failed to load screen shader";

    initQuad();

    // Load Head.fbx model
    const QString modelPath = projectRoot + "/Model/Head.fbx";
    const QString textureDir = projectRoot + "/Texture";

    if (logFile.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&logFile);
        out << "Model path: " << modelPath << " exists: " << QFileInfo(modelPath).exists() << "\n";
        logFile.close();
    }

    QVector<Mesh> meshes;

    if (logFile.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&logFile);
        out << "Attempting to load with Assimp...\n";
        logFile.close();
    }

    if (Mesh::loadFromAssimp(modelPath, meshes)) {
        if (logFile.open(QIODevice::Append | QIODevice::Text)) {
            QTextStream out(&logFile);
            out << "Assimp loaded " << meshes.size() << " meshes\n";
            logFile.close();
        }
        qDebug() << "Assimp loaded" << meshes.size() << "mesh(es)";

        // Load and assign textures manually
        if (!meshes.isEmpty()) {
            Mesh &mesh = meshes[0];

            // Load Albedo (Diffuse)
            QString albedoPath = textureDir + "/Face_Albedo.tga";
            if (QFileInfo(albedoPath).exists()) {
                TextureData albedo = loadTextureFromPath(albedoPath, this);
                if (albedo.isValid()) {
                    mesh.setDiffuseTexture(albedo);
                    qDebug() << "Loaded Albedo texture";
                }
            } else {
                qWarning() << "Albedo not found:" << albedoPath;
            }

            // Load Normal
            QString normalPath = textureDir + "/Face_Normal.tga";
            if (QFileInfo(normalPath).exists()) {
                TextureData normal = loadTextureFromPath(normalPath, this);
                if (normal.isValid()) {
                    mesh.setNormalTexture(normal);
                    qDebug() << "Loaded Normal texture";
                }
            } else {
                qWarning() << "Normal not found:" << normalPath;
            }

            // Load Roughness
            QString roughnessPath = textureDir + "/Face_Roughness.tga";
            if (QFileInfo(roughnessPath).exists()) {
                TextureData roughness = loadTextureFromPath(roughnessPath, this);
                if (roughness.isValid()) {
                    mesh.setRoughnessTexture(roughness);
                    qDebug() << "Loaded Roughness texture";
                }
            } else {
                qWarning() << "Roughness not found:" << roughnessPath;
            }

            // Load Specular (as Metallic)
            QString specularPath = textureDir + "/Face_Specular.tga";
            if (QFileInfo(specularPath).exists()) {
                TextureData specular = loadTextureFromPath(specularPath, this);
                if (specular.isValid()) {
                    mesh.setMetallicTexture(specular);
                    qDebug() << "Loaded Specular texture";
                }
            } else {
                qWarning() << "Specular not found:" << specularPath;
            }

            m_mesh = mesh;
            m_mesh.upload(this);
            if (logFile.open(QIODevice::Append | QIODevice::Text)) {
                QTextStream out(&logFile);
                out << "Mesh uploaded, vertex count: " << m_mesh.vertexCount() << "\n";
                logFile.close();
            }
            qDebug() << "Mesh uploaded successfully, vertex count:" << m_mesh.vertexCount();
        }
    } else {
        if (logFile.open(QIODevice::Append | QIODevice::Text)) {
            QTextStream out(&logFile);
            out << "ERROR: Assimp failed to load model\n";
            logFile.close();
        }
        qWarning() << "ERROR: Assimp failed to load model";
    }

    m_model.setToIdentity();
    m_model.scale(1.0f);

    recreateFbos(width(), height());
}

void GLWidget::resizeGL(int w, int h)
{
    glViewport(0, 0, w, h);
    m_proj.setToIdentity();
    m_proj.perspective(45.0f, static_cast<float>(w) / static_cast<float>(h), 0.001f, 1000.0f);
    m_lightProj.setToIdentity();
    m_lightProj.perspective(90.0f, static_cast<float>(w) / static_cast<float>(h), 0.001f, 1000.0f);
    recreateFbos(w, h);
}

void GLWidget::paintGL()
{
    if (!m_mesh.isReady()) {
        qWarning() << "Mesh not ready";
        return;
    }

    const QMatrix4x4 view = m_camera.viewMatrix();
    QMatrix4x4 lightView;
    lightView.lookAt(m_lightPos, QVector3D(0.0f, 0.0f, 0.0f), QVector3D(0.0f, 1.0f, 0.0f));

    // Pass 1: shadowmap
    if (m_shadowFbo) {
        m_shadowFbo->bind();
        glViewport(0, 0, m_shadowFbo->width(), m_shadowFbo->height());
        glEnable(GL_DEPTH_TEST);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        m_shadowProgram.bind();
        m_shadowProgram.setUniformValue("model", m_model);
        m_shadowProgram.setUniformValue("lightView", lightView);
        m_shadowProgram.setUniformValue("projection", m_lightProj);
        m_shadowProgram.setUniformValue("lightPos", m_lightPos);

        m_mesh.draw(this);
        m_shadowProgram.release();
        m_shadowFbo->release();
    }

    // Pass 2: Screen Space Subsurface Scattering
    if (m_ssssFbo) {
        m_ssssFbo->bind();
        glViewport(0, 0, m_ssssFbo->width(), m_ssssFbo->height());
        glEnable(GL_DEPTH_TEST);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        m_ssssProgram.bind();
        m_ssssProgram.setUniformValue("model", m_model);
        m_ssssProgram.setUniformValue("view", view);
        m_ssssProgram.setUniformValue("projection", m_proj);
        m_ssssProgram.setUniformValue("lightPos", m_lightPos);
        m_ssssProgram.setUniformValue("lightColor", QVector3D(1.0f, 1.0f, 1.0f));
        m_ssssProgram.setUniformValue("viewPos", m_camera.position());
        m_ssssProgram.setUniformValue("transmittanceScale", m_transmittanceScale);
        m_ssssProgram.setUniformValue("sssIntensity", m_sssIntensity);
        m_ssssProgram.setUniformValue("sssWidth", m_sssWidth);
        m_ssssProgram.setUniformValue("sssEnabled", m_sssEnabled);

        // Set texture uniforms
        m_ssssProgram.setUniformValue("uAlbedo", 0);
        m_ssssProgram.setUniformValue("uNormal", 1);
        m_ssssProgram.setUniformValue("uRoughness", 2);
        m_ssssProgram.setUniformValue("uMetallic", 3);

        m_mesh.draw(this);
        m_ssssProgram.release();
        m_ssssFbo->release();
    }

    // Pass 3: combine to screen
    glBindFramebuffer(GL_FRAMEBUFFER, defaultFramebufferObject());
    glViewport(0, 0, width(), height());
    glDisable(GL_DEPTH_TEST);
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    m_screenProgram.bind();
    m_screenProgram.setUniformValue("screenWidth", width());
    m_screenProgram.setUniformValue("screenHeight", height());
    m_screenProgram.setUniformValue("renderState", 0);
    m_screenProgram.setUniformValueArray("samplePositions", kSamplePositions, kSampleCount);
    m_screenProgram.setUniformValueArray("sampleWeights", kSampleWeights, kSampleCount);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_shadowFbo ? m_shadowFbo->texture() : 0);
    m_screenProgram.setUniformValue("shadowmapTexture", 0);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, m_ssssFbo ? m_ssssFbo->texture() : 0);
    m_screenProgram.setUniformValue("irradianceTexture", 1);

    glBindVertexArray(m_quadVao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);

    m_screenProgram.release();
}

void GLWidget::mousePressEvent(QMouseEvent *event)
{
    m_lastMouse = event->pos();
}

void GLWidget::mouseMoveEvent(QMouseEvent *event)
{
    const QPoint delta = event->pos() - m_lastMouse;
    m_lastMouse = event->pos();

    const float sensitivity = 0.005f;

    // Left click: rotate
    if (event->buttons() & Qt::LeftButton) {
        m_camera.rotate(delta.x() * sensitivity, -delta.y() * sensitivity);
    }
    // Right click: pan
    else if (event->buttons() & Qt::RightButton) {
        m_camera.pan(delta.x(), delta.y());
    }
}

void GLWidget::wheelEvent(QWheelEvent *event)
{
    // More sensitive zoom (increased multiplier for faster zoom)
    const float delta = -event->angleDelta().y() / 120.0f * 1.5f;
    m_camera.zoom(delta);
}

void GLWidget::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_R) {
        m_camera.reset();
    } else if (event->key() == Qt::Key_S) {
        m_sssEnabled = !m_sssEnabled;
        qDebug() << "SSS" << (m_sssEnabled ? "ENABLED" : "DISABLED");
    } else if (event->key() == Qt::Key_Escape) {
        if (auto *w = window())
            w->close();
    }
    QOpenGLWidget::keyPressEvent(event);
}

bool GLWidget::loadShaderProgram(QOpenGLShaderProgram &program, const QString &vertPath, const QString &fragPath)
{
    program.removeAllShaders();
    bool ok = true;
    if (!QFileInfo::exists(vertPath))
        qWarning() << "Missing vertex shader:" << vertPath;
    if (!QFileInfo::exists(fragPath))
        qWarning() << "Missing fragment shader:" << fragPath;
    ok &= program.addShaderFromSourceFile(QOpenGLShader::Vertex, vertPath);
    ok &= program.addShaderFromSourceFile(QOpenGLShader::Fragment, fragPath);
    ok &= program.link();
    if (!ok) {
        qWarning() << "Shader error:" << program.log();
    }
    return ok;
}

void GLWidget::initQuad()
{
    const float quadVerts[] = {
        -1.0f, +1.0f, 0.0f, 1.0f,
        -1.0f, -1.0f, 0.0f, 0.0f,
        +1.0f, -1.0f, 1.0f, 0.0f,
        -1.0f, +1.0f, 0.0f, 1.0f,
        +1.0f, -1.0f, 1.0f, 0.0f,
        +1.0f, +1.0f, 1.0f, 1.0f
    };

    glGenVertexArrays(1, &m_quadVao);
    glGenBuffers(1, &m_quadVbo);
    glBindVertexArray(m_quadVao);
    glBindBuffer(GL_ARRAY_BUFFER, m_quadVbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVerts), quadVerts, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 4, reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 4, reinterpret_cast<void*>(sizeof(float) * 2));
    glBindVertexArray(0);
}

void GLWidget::recreateFbos(int width, int height)
{
    delete m_shadowFbo;
    delete m_irradianceFbo;
    delete m_ssssFbo;

    QOpenGLFramebufferObjectFormat format;
    format.setAttachment(QOpenGLFramebufferObject::CombinedDepthStencil);
    format.setTextureTarget(GL_TEXTURE_2D);
    format.setInternalTextureFormat(GL_RGB);

    m_shadowFbo = new QOpenGLFramebufferObject(width, height, format);
    m_irradianceFbo = new QOpenGLFramebufferObject(width, height, format);
    m_ssssFbo = new QOpenGLFramebufferObject(width, height, format);

    if (!m_shadowFbo->isValid())
        qWarning() << "Shadow FBO invalid";
    if (!m_irradianceFbo->isValid())
        qWarning() << "Irradiance FBO invalid";
    if (!m_ssssFbo->isValid())
        qWarning() << "SSSS FBO invalid";
}
