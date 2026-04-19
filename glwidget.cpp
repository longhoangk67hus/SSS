#include "glwidget.h"
#include <QMouseEvent>
#include <QWheelEvent>
#include <QKeyEvent>
#include <QDebug>
#include <cmath>
#include <vector>

std::vector<float> GenerateGaussianKernel(int r, float s) {
    std::vector<float> k(r+1);
    float sum=0;
    for(int i=0;i<=r;i++) {
        float x=(float)i;
        k[i]=std::exp(-(x*x)/(2.0f*s*s));
        sum+=(i==0?1:2)*k[i];
    }
    for(int i=0;i<=r;i++)k[i]/=sum;
    return k;
}

GLWidget::GLWidget(QWidget*program):QOpenGLWidget(program){
    setFocusPolicy(Qt::StrongFocus);
    m_frameTimer.setInterval(16);
    connect(&m_frameTimer,&QTimer::timeout,this,QOverload<>::of(&GLWidget::update));
    m_frameTimer.start();
    m_gaussianKernel=GenerateGaussianKernel(BLUR_RADIUS,BLUR_SIGMA);
}

GLWidget::~GLWidget(){
    makeCurrent();
    if(m_quadVao)glDeleteVertexArrays(1,&m_quadVao);
    if(m_quadVbo)glDeleteBuffers(1,&m_quadVbo);
    delete m_gbufferFbo;
    delete m_depthFrontFbo;delete m_depthBackFbo;delete m_irradianceFbo;
    delete m_blurFbo1;delete m_blurFbo2;delete m_sssResultFbo;
    doneCurrent();
}

void GLWidget::initializeGL(){
    initializeOpenGLFunctions();
    glEnable(GL_DEPTH_TEST);
    QString program="D:/Workspace/QT/sss";QString s=program+"/shaders";
    if(!loadShaderProgram(m_gbufferProgram,s+"/vert_gbuffer.glsl",s+"/frag_gbuffer.glsl"))qWarning()<<"gbuffer";
    if(!loadShaderProgram(m_depthFrontProgram,s+"/vert_depth.glsl",s+"/frag_depth_front.glsl"))qWarning()<<"depth_front";
    if(!loadShaderProgram(m_depthBackProgram,s+"/vert_depth.glsl",s+"/frag_depth_back.glsl"))qWarning()<<"depth_back";
    if(!loadShaderProgram(m_blurProgram,s+"/vert_blur.glsl",s+"/frag_blur.glsl"))qWarning()<<"blur";
    if(!loadShaderProgram(m_ssssFinalProgram,s+"/vert_sss_final.glsl",s+"/frag_sss_final.glsl"))qWarning()<<"sss_final";
    if(!loadShaderProgram(m_screenProgram,s+"/fbo_vert.glsl",s+"/fbo_frag.glsl"))qWarning()<<"screen";
    initQuad();
    QVector<Mesh>meshes;
    if(Mesh::loadFromAssimp(program+"/Model/skatin_jade_dragon.glb",meshes)){
        if(!meshes.isEmpty()){m_mesh=meshes[0];m_mesh.upload(this);}
    }
    m_model.setToIdentity();m_model.scale(0.5f);
    recreateFbos(width(),height());
}

void GLWidget::resizeGL(int w,int h){
    glViewport(0,0,w,h);
    m_proj.setToIdentity();
    m_proj.perspective(45.0f,static_cast<float>(w)/static_cast<float>(h),0.001f,1000.0f);
    m_lightProj.setToIdentity();
    m_lightProj.perspective(90.0f,static_cast<float>(w)/static_cast<float>(h),0.001f,1000.0f);
    recreateFbos(w,h);
}

void GLWidget::paintGL(){
    if(!m_mesh.isReady())return;
    QMatrix4x4 view=m_camera.viewMatrix();

    if(m_sssEnabled) {
        // Full SSS Pipeline
        if(m_gbufferFbo){m_gbufferFbo->bind();glViewport(0,0,m_gbufferFbo->width(),m_gbufferFbo->height());glEnable(GL_DEPTH_TEST);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);m_gbufferProgram.bind();m_gbufferProgram.setUniformValue("model",m_model);m_gbufferProgram.setUniformValue("view",view);m_gbufferProgram.setUniformValue("projection",m_proj);m_mesh.draw(this);m_gbufferProgram.release();m_gbufferFbo->release();}
        if(m_depthFrontFbo){m_depthFrontFbo->bind();glViewport(0,0,m_depthFrontFbo->width(),m_depthFrontFbo->height());glEnable(GL_DEPTH_TEST);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glCullFace(GL_BACK);glEnable(GL_CULL_FACE);m_depthFrontProgram.bind();m_depthFrontProgram.setUniformValue("model",m_model);m_depthFrontProgram.setUniformValue("view",view);m_depthFrontProgram.setUniformValue("projection",m_proj);m_mesh.draw(this);m_depthFrontProgram.release();m_depthFrontFbo->release();}
        if(m_depthBackFbo){m_depthBackFbo->bind();glViewport(0,0,m_depthBackFbo->width(),m_depthBackFbo->height());glEnable(GL_DEPTH_TEST);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glCullFace(GL_FRONT);m_depthBackProgram.bind();m_depthBackProgram.setUniformValue("model",m_model);m_depthBackProgram.setUniformValue("view",view);m_depthBackProgram.setUniformValue("projection",m_proj);m_mesh.draw(this);m_depthBackProgram.release();m_depthBackFbo->release();}
        glDisable(GL_CULL_FACE);
        if(m_blurFbo1){m_blurFbo1->bind();glViewport(0,0,m_blurFbo1->width(),m_blurFbo1->height());glDisable(GL_DEPTH_TEST);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);m_blurProgram.bind();m_blurProgram.setUniformValue("inputTexture",0);m_blurProgram.setUniformValue("direction",QVector2D(1,0));m_blurProgram.setUniformValue("radius",BLUR_RADIUS);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,m_irradianceFbo?m_irradianceFbo->texture():0);glBindVertexArray(m_quadVao);glDrawArrays(GL_TRIANGLES,0,6);glBindVertexArray(0);m_blurProgram.release();m_blurFbo1->release();}
        if(m_blurFbo2){m_blurFbo2->bind();glViewport(0,0,m_blurFbo2->width(),m_blurFbo2->height());glDisable(GL_DEPTH_TEST);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);m_blurProgram.bind();m_blurProgram.setUniformValue("inputTexture",0);m_blurProgram.setUniformValue("direction",QVector2D(0,1));m_blurProgram.setUniformValue("radius",BLUR_RADIUS);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,m_blurFbo1?m_blurFbo1->texture():0);glBindVertexArray(m_quadVao);glDrawArrays(GL_TRIANGLES,0,6);glBindVertexArray(0);m_blurProgram.release();m_blurFbo2->release();}
        if(m_sssResultFbo){m_sssResultFbo->bind();glViewport(0,0,m_sssResultFbo->width(),m_sssResultFbo->height());glEnable(GL_DEPTH_TEST);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);m_ssssFinalProgram.bind();m_ssssFinalProgram.setUniformValue("model",m_model);m_ssssFinalProgram.setUniformValue("view",view);m_ssssFinalProgram.setUniformValue("projection",m_proj);m_ssssFinalProgram.setUniformValue("lightPos",m_lightPos);m_ssssFinalProgram.setUniformValue("lightColor",QVector3D(1,1,1));m_ssssFinalProgram.setUniformValue("viewPos",m_camera.position());m_ssssFinalProgram.setUniformValue("scatterColor",m_jadeScatterColor);m_ssssFinalProgram.setUniformValue("thicknessScale",m_jadeThicknessScale);m_ssssFinalProgram.setUniformValue("intensity",m_jadeIntensity);m_ssssFinalProgram.setUniformValue("near",m_near);m_ssssFinalProgram.setUniformValue("far",m_far);m_ssssFinalProgram.setUniformValue("uAlbedo",0);m_ssssFinalProgram.setUniformValue("depthFrontTexture",1);m_ssssFinalProgram.setUniformValue("depthBackTexture",2);m_ssssFinalProgram.setUniformValue("blurredIrradianceTexture",3);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,m_gbufferFbo?m_gbufferFbo->texture():0);glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,m_depthFrontFbo?m_depthFrontFbo->texture():0);glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,m_depthBackFbo?m_depthBackFbo->texture():0);glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,m_blurFbo2?m_blurFbo2->texture():0);m_mesh.draw(this);m_ssssFinalProgram.release();m_sssResultFbo->release();}
    } else {
        // Simple direct render without SSS
        glBindFramebuffer(GL_FRAMEBUFFER,defaultFramebufferObject());glViewport(0,0,width(),height());glEnable(GL_DEPTH_TEST);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);m_gbufferProgram.bind();m_gbufferProgram.setUniformValue("model",m_model);m_gbufferProgram.setUniformValue("view",view);m_gbufferProgram.setUniformValue("projection",m_proj);m_mesh.draw(this);m_gbufferProgram.release();
    }

    // Final screen blit
    glBindFramebuffer(GL_FRAMEBUFFER,defaultFramebufferObject());glViewport(0,0,width(),height());glDisable(GL_DEPTH_TEST);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);m_screenProgram.bind();m_screenProgram.setUniformValue("screenWidth",width());m_screenProgram.setUniformValue("screenHeight",height());m_screenProgram.setUniformValue("renderState",0);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,m_sssEnabled?(m_sssResultFbo?m_sssResultFbo->texture():0):(m_gbufferFbo?m_gbufferFbo->texture():0));m_screenProgram.setUniformValue("shadowmapTexture",0);glBindVertexArray(m_quadVao);glDrawArrays(GL_TRIANGLES,0,6);glBindVertexArray(0);m_screenProgram.release();
}

void GLWidget::mousePressEvent(QMouseEvent*e){m_lastMouse=e->pos();}
void GLWidget::mouseMoveEvent(QMouseEvent*e){QPoint d=e->pos()-m_lastMouse;m_lastMouse=e->pos();float s=0.005f;if(e->buttons()&Qt::LeftButton)m_camera.rotate(d.x()*s,-d.y()*s);else if(e->buttons()&Qt::RightButton)m_camera.pan(d.x(),d.y());}
void GLWidget::wheelEvent(QWheelEvent*e){float d=-e->angleDelta().y()/120.0f*1.5f;m_camera.zoom(d);}
void GLWidget::keyPressEvent(QKeyEvent*e){
    if(e->key()==Qt::Key_R)m_camera.reset();
    else if(e->key()==Qt::Key_S){m_sssEnabled=!m_sssEnabled;qDebug()<<"SSS"<<(m_sssEnabled?"ENABLED":"DISABLED");}
    else if(e->key()==Qt::Key_Escape){if(auto*w=window())w->close();}
    QOpenGLWidget::keyPressEvent(e);
}

bool GLWidget::loadShaderProgram(QOpenGLShaderProgram &program,const QString &vertexShaderPath,const QString &fragmentShaderPath){
    program.removeAllShaders();bool ok=true;
    ok&=program.addShaderFromSourceFile(QOpenGLShader::Vertex,vertexShaderPath);
    ok&=program.addShaderFromSourceFile(QOpenGLShader::Fragment,fragmentShaderPath);
    ok&=program.link();
    if(!ok)qWarning()<<"Shader:"<<program.log();
    return ok;
}

void GLWidget::initQuad(){
    float vertexShaderPath[]={-1,+1,0,1,-1,-1,0,0,+1,-1,1,0,-1,+1,0,1,+1,-1,1,0,+1,+1,1,1};
    glGenVertexArrays(1,&m_quadVao);glGenBuffers(1,&m_quadVbo);
    glBindVertexArray(m_quadVao);glBindBuffer(GL_ARRAY_BUFFER,m_quadVbo);
    glBufferData(GL_ARRAY_BUFFER,sizeof(vertexShaderPath),vertexShaderPath,GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,16,(void*)0);
    glEnableVertexAttribArray(1);glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,16,(void*)8);
    glBindVertexArray(0);
}

void GLWidget::recreateFbos(int w,int h){
    delete m_gbufferFbo;
    delete m_depthFrontFbo;delete m_depthBackFbo;delete m_irradianceFbo;
    delete m_blurFbo1;delete m_blurFbo2;delete m_sssResultFbo;
    QOpenGLFramebufferObjectFormat fmt;
    fmt.setAttachment(QOpenGLFramebufferObject::CombinedDepthStencil);
    fmt.setTextureTarget(GL_TEXTURE_2D);fmt.setInternalTextureFormat(GL_RGB);
    QOpenGLFramebufferObjectFormat fmt16;
    fmt16.setAttachment(QOpenGLFramebufferObject::CombinedDepthStencil);
    fmt16.setTextureTarget(GL_TEXTURE_2D);fmt16.setInternalTextureFormat(GL_RGB16F);
    m_gbufferFbo=new QOpenGLFramebufferObject(w,h,fmt16);
    m_depthFrontFbo=new QOpenGLFramebufferObject(w,h,fmt);
    m_depthBackFbo=new QOpenGLFramebufferObject(w,h,fmt);
    m_irradianceFbo=new QOpenGLFramebufferObject(w,h,fmt16);
    m_blurFbo1=new QOpenGLFramebufferObject(w,h,fmt16);
    m_blurFbo2=new QOpenGLFramebufferObject(w,h,fmt16);
    m_sssResultFbo=new QOpenGLFramebufferObject(w,h,fmt);
}

void GLWidget::renderFullScreenQuad(){
    glBindVertexArray(m_quadVao);
    glDrawArrays(GL_TRIANGLES,0,6);
    glBindVertexArray(0);
}
