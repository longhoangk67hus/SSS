#include "glwidget.h"
#include <QMouseEvent>
#include <QWheelEvent>
#include <QDebug>
#include <QFileInfo>
#include <cmath>

#define SHADOW_RES 4096

GLWidget::GLWidget(QWidget *parent)
    : QOpenGLWidget(parent)
{
    m_enableSSS = true;
    m_intensity = 2.0f;
    
    m_profiles.append({"Jade", QVector3D(0.659f, 0.753f, 0.251f), 40.0f, 0.002f});
    m_profiles.append({"Human Skin", QVector3D(1.0f, 0.251f, 0.251f), 80.0f, 0.015f});
    m_profiles.append({"Wax", QVector3D(1.0f, 0.666f, 0.333f), 10.0f, 0.008f});
    m_profiles.append({"Marble", QVector3D(0.8f, 0.8f, 0.8f), 60.0f, 0.005f});
    m_currentProfileIdx = 0;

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

    if (!loadShader(m_shaderShadow, "../shaders/vertexDepth.vert", "../shaders/fragmentDepth.frag")) qDebug() << "Shadow shader failed";
    if (!loadShader(m_shaderLighting, "../shaders/vertex.vert", "../shaders/fragment.frag")) qDebug() << "Lighting shader failed";
    if (!loadShader(m_shaderBlur, "../shaders/sssBlur.vert", "../shaders/sssBlur.frag")) qDebug() << "Blur shader failed";
    if (!loadShader(m_shaderCombine, "../shaders/sssBlur.vert", "../shaders/combine.frag")) qDebug() << "Combine shader failed";

    // Quad for post-processing
    float quadVertices[] = {
        // positions   // texCoords
        -1.0f,  1.0f,  0.0f, 1.0f,
        -1.0f, -1.0f,  0.0f, 0.0f,
         1.0f, -1.0f,  1.0f, 0.0f,
        -1.0f,  1.0f,  0.0f, 1.0f,
         1.0f, -1.0f,  1.0f, 0.0f,
         1.0f,  1.0f,  1.0f, 1.0f
    };
    glGenVertexArrays(1, &m_quadVAO);
    glGenBuffers(1, &m_quadVBO);
    glBindVertexArray(m_quadVAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_quadVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), &quadVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(2); // Match location 2 in sssBlur.vert
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glBindVertexArray(0);

    // Load Monk Model
    QString modelPath = "D:/Workspace/QT/SSSGems/resources/models/dragon.obj";
    if (!Mesh::loadFromAssimp(modelPath, m_meshes, 999)) {
        qDebug() << "Failed to load model from" << modelPath;
    }

    // Load Textures for each mesh
    QString texDir = "D:/Workspace/QT/sss/Texture/Monk/";
    for (auto &mesh : m_meshes) {
        // mesh.material().albedo = Mesh::loadTexture(texDir + "nefrit_zedun_texture_BaseColor.png", this);
        // mesh.material().normal = Mesh::loadTexture(texDir + "nefrit_zedun_texture_Normal.png", this);

        // mesh.material().metallic = Mesh::loadTexture(texDir + "nefrit_zedun_texture_Metallic.png", this);
        // mesh.material().roughness = Mesh::loadTexture(texDir + "nefrit_zedun_texture_Roughness.png", this);
        
        mesh.upload(this);
    }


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
    // Light Setup (SSSGems style)
    QVector3D lightPos(0.0f, 4.0f, 4.0f); 
    QVector3D lightDir = -lightPos.normalized();
    float lightSize = 5.0f; 

    QMatrix4x4 lightProj;
    lightProj.ortho(-lightSize/2.0f, lightSize/2.0f, -lightSize/2.0f, lightSize/2.0f, -10.0f, 20.0f);
    QMatrix4x4 lightView;
    lightView.lookAt(lightPos, QVector3D(0,0,0), QVector3D(0,1,0));

    QMatrix4x4 lightBiasProjView;
    lightBiasProjView.translate(0.5f, 0.5f, 0.5f);
    lightBiasProjView.scale(0.5f, 0.5f, 0.5f);
    lightBiasProjView *= (lightProj * lightView);


    // PASS 1: Shadow Map
    glBindFramebuffer(GL_FRAMEBUFFER, m_fboShadow);
    glViewport(0, 0, SHADOW_RES, SHADOW_RES);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK); 

    m_shaderShadow.bind();
    m_shaderShadow.setUniformValue("camera.proj", lightProj);
    m_shaderShadow.setUniformValue("camera.view", lightView);
    for (auto &mesh : m_meshes) mesh.draw(this, m_shaderShadow);
    m_shaderShadow.release();

    // PASS 2: Lighting Pass
    glBindFramebuffer(GL_FRAMEBUFFER, m_enableSSS ? m_fboA : defaultFramebufferObject());
    glViewport(0, 0, width(), height());
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glCullFace(GL_BACK);

    m_shaderLighting.bind();
    m_shaderLighting.setUniformValue("camera.proj", m_proj);
    m_shaderLighting.setUniformValue("camera.view", m_camera.viewMatrix());
    
    m_shaderLighting.setUniformValue("light.biasProjView", lightBiasProjView);
    m_shaderLighting.setUniformValue("light.projView", lightProj * lightView);
    m_shaderLighting.setUniformValue("light.view", lightView);
    m_shaderLighting.setUniformValue("light.dir", lightDir);

    const SSSProfile &profile = m_profiles[m_currentProfileIdx];

    m_shaderLighting.setUniformValue("intensity", m_intensity);
    m_shaderLighting.setUniformValue("thicknessScale", profile.thicknessScale);
    m_shaderLighting.setUniformValue("u_enableSSS", m_enableSSS);

    m_shaderLighting.setUniformValue("u_sssColor", profile.scatterColor);
    // Màu bề mặt vật liệu #00A86B (jade đậm), RGB normalized (giữ cứng cho demo, nếu muốn đổi cả albedo thì có thể gán texture)
    m_shaderLighting.setUniformValue("u_materialColor", QVector3D(0.0f, 0.659f, 0.420f));

    glActiveTexture(GL_TEXTURE8); 
    glBindTexture(GL_TEXTURE_2D, m_texShadowDist);
    m_shaderLighting.setUniformValue("texDepth", 8);

    glActiveTexture(GL_TEXTURE9); 
    glBindTexture(GL_TEXTURE_2D, m_texShadowDepth);
    m_shaderLighting.setUniformValue("texShadow", 9);

    for (auto &mesh : m_meshes) mesh.draw(this, m_shaderLighting);
    m_shaderLighting.release();

    if (m_enableSSS) {
        // PASS 3: Horizontal Blur -> FBO B
        glDisable(GL_DEPTH_TEST);
        glBindFramebuffer(GL_FRAMEBUFFER, m_fboB);
        glViewport(0, 0, width(), height());
        glClear(GL_COLOR_BUFFER_BIT); // No depth buffer to clear here
        m_shaderBlur.bind();
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, m_texColorA); m_shaderBlur.setUniformValue("u_colorTex", 0);
        glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, m_texDepthA); m_shaderBlur.setUniformValue("u_depthTex", 1);
        m_shaderBlur.setUniformValue("u_dir", QVector2D(1.0f, 0.0f));
        m_shaderBlur.setUniformValue("u_sssWidth", profile.sssWidth);

        m_shaderBlur.setUniformValue("u_fov", 45.0f);
        
        glBindVertexArray(m_quadVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);
        m_shaderBlur.release();

        // PASS 4: Vertical Blur -> FBO C (thay vì thẳng ra screen)
        glBindFramebuffer(GL_FRAMEBUFFER, m_fboC);  // đổi từ defaultFramebufferObject()
        glViewport(0, 0, width(), height());
        glClear(GL_COLOR_BUFFER_BIT);
        m_shaderBlur.bind();
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, m_texColorB); m_shaderBlur.setUniformValue("u_colorTex", 0);
        glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, m_texDepthA); m_shaderBlur.setUniformValue("u_depthTex", 1);
        m_shaderBlur.setUniformValue("u_dir", QVector2D(0.0f, 1.0f));
        m_shaderBlur.setUniformValue("u_sssWidth", profile.sssWidth);
        m_shaderBlur.setUniformValue("u_fov", 45.0f);
        glBindVertexArray(m_quadVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);
        m_shaderBlur.release();

        // PASS 5: Combine (blur result + specular) -> Screen
        glBindFramebuffer(GL_FRAMEBUFFER, defaultFramebufferObject());
        glViewport(0, 0, width(), height());
        glClear(GL_COLOR_BUFFER_BIT);
        m_shaderCombine.bind();

        // Blur result (diffuse + SSS đã blur)
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, m_texColorC);
        m_shaderCombine.setUniformValue("u_blurredTex", 0);

        // Depth để reconstruct normal cho specular
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, m_texDepthA);
        m_shaderCombine.setUniformValue("u_depthTex", 1);

        // Material maps — nếu có
        if (m_meshes[0].material().albedo.isValid()) {
            glActiveTexture(GL_TEXTURE2);
            glBindTexture(GL_TEXTURE_2D, m_meshes[0].material().albedo.id);
            m_shaderCombine.setUniformValue("u_albedoMap", 2);
            m_shaderCombine.setUniformValue("u_hasAlbedoMap", true);
        } else {
            m_shaderCombine.setUniformValue("u_hasAlbedoMap", false);
        }

        if (m_meshes[0].material().roughness.isValid()) {
            glActiveTexture(GL_TEXTURE3);
            glBindTexture(GL_TEXTURE_2D, m_meshes[0].material().roughness.id);
            m_shaderCombine.setUniformValue("u_roughnessMap", 3);
            m_shaderCombine.setUniformValue("u_hasRoughnessMap", true);
        } else {
            m_shaderCombine.setUniformValue("u_hasRoughnessMap", false);
        }

        if (m_meshes[0].material().metallic.isValid()) {
            glActiveTexture(GL_TEXTURE4);
            glBindTexture(GL_TEXTURE_2D, m_meshes[0].material().metallic.id);
            m_shaderCombine.setUniformValue("u_specularMap", 4);
            m_shaderCombine.setUniformValue("u_hasSpecularMap", true);
        } else {
            m_shaderCombine.setUniformValue("u_hasSpecularMap", false);
        }

        // Light & camera uniforms cho specular
        m_shaderCombine.setUniformValue("u_lightDir", lightDir);
        m_shaderCombine.setUniformValue("u_resolution", QVector2D(width(), height()));
        m_shaderCombine.setUniformValue("u_near", 0.01f);
        m_shaderCombine.setUniformValue("u_far", 100.0f);

        // Fallback values nếu không có texture
        m_shaderCombine.setUniformValue("u_materialColor", QVector3D(0.0f, 0.659f, 0.420f));
        m_shaderCombine.setUniformValue("u_specularStrength", 0.3f);
        m_shaderCombine.setUniformValue("u_roughnessValue", 0.4f);

        glBindVertexArray(m_quadVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);
        m_shaderCombine.release();


        glEnable(GL_DEPTH_TEST); // Restore
    }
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

    // Initialize FBO A (Lighting output)
    glGenFramebuffers(1, &m_fboA);
    glBindFramebuffer(GL_FRAMEBUFFER, m_fboA);
    glGenTextures(1, &m_texColorA);
    glBindTexture(GL_TEXTURE_2D, m_texColorA);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, w, h, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_texColorA, 0);

    glGenTextures(1, &m_texDepthA);
    glBindTexture(GL_TEXTURE_2D, m_texDepthA);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F, w, h, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, m_texDepthA, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // Initialize FBO B (Blur X output)
    glGenFramebuffers(1, &m_fboB);
    glBindFramebuffer(GL_FRAMEBUFFER, m_fboB);
    glGenTextures(1, &m_texColorB);
    glBindTexture(GL_TEXTURE_2D, m_texColorB);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, w, h, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_texColorB, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // Initialize FBO C (Combine output — blur vertical kết quả lưu vào đây thay vì screen)
    glGenFramebuffers(1, &m_fboC);
    glBindFramebuffer(GL_FRAMEBUFFER, m_fboC);
    glGenTextures(1, &m_texColorC);
    glBindTexture(GL_TEXTURE_2D, m_texColorC);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, w, h, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_texColorC, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    m_lastW = w; m_lastH = h;
}

void GLWidget::deleteFBOs()
{
    if (m_fboShadow) glDeleteFramebuffers(1, &m_fboShadow);
    if (m_texShadowDist) glDeleteTextures(1, &m_texShadowDist);
    if (m_texShadowDepth) glDeleteTextures(1, &m_texShadowDepth);
    m_fboShadow = 0; m_texShadowDist = 0; m_texShadowDepth = 0;

    if (m_fboA) glDeleteFramebuffers(1, &m_fboA);
    if (m_texColorA) glDeleteTextures(1, &m_texColorA);
    if (m_texDepthA) glDeleteTextures(1, &m_texDepthA);
    m_fboA = 0; m_texColorA = 0; m_texDepthA = 0;

    if (m_fboB) glDeleteFramebuffers(1, &m_fboB);
    if (m_texColorB) glDeleteTextures(1, &m_texColorB);
    m_fboB = 0; m_texColorB = 0;

    if (m_fboC)      glDeleteFramebuffers(1, &m_fboC);
    if (m_texColorC) glDeleteTextures(1, &m_texColorC);
    m_fboC = 0; m_texColorC = 0;
}

bool GLWidget::loadShader(QOpenGLShaderProgram &prog, const QString &vs, const QString &fs)
{
    prog.removeAllShaders();
    if (!prog.addShaderFromSourceFile(QOpenGLShader::Vertex, vs)) return false;
    if (!prog.addShaderFromSourceFile(QOpenGLShader::Fragment, fs)) return false;
    return prog.link();
}

#pragma region InputKey
void GLWidget::mousePressEvent(QMouseEvent *event) { m_lastMouse = event->pos(); }
void GLWidget::mouseMoveEvent(QMouseEvent *event) {
    int dx = event->position().x() - m_lastMouse.x();
    int dy = event->position().y() - m_lastMouse.y();
    m_camera.rotate(dx, dy);
    m_lastMouse = event->pos();
    update();
}
void GLWidget::wheelEvent(QWheelEvent *event) {
    m_camera.zoom(event->angleDelta().y() > 0 ? 1 : -1);
    update();
}
void GLWidget::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Space || event->key() == Qt::Key_S) {
        m_enableSSS = !m_enableSSS;
        qDebug() << "SSS is now:" << (m_enableSSS ? "ENABLED" : "DISABLED");
        update();
    }
    else if (event->key() >= Qt::Key_1 && event->key() <= Qt::Key_4) {
        int idx = event->key() - Qt::Key_1;
        if (idx < m_profiles.size()) {
            m_currentProfileIdx = idx;
            qDebug() << "Switched to SSS Profile:" << m_profiles[m_currentProfileIdx].name;
            update();
        }
    }
}
#pragma endregion InputKey