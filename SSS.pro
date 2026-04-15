QT += widgets \
    openglwidgets \
    gui\
    opengl

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    Camera.cpp \
    glwidget.cpp \
    main.cpp \
    mainwindow.cpp \
    mesh.cpp

HEADERS += \
    Camera.h \
    glwidget.h \
    mainwindow.h \
    mesh.h

FORMS += \
    mainwindow.ui

# Assimp configuration
ASSIMP_PATH = D:/Assimp/assimp
INCLUDEPATH += $$ASSIMP_PATH/include
INCLUDEPATH += $$ASSIMP_PATH/build/include
LIBS += -L$$ASSIMP_PATH/build/lib -lassimp


# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

DISTFILES += \
    Model/Head.fbx \
    Shaders/fbo_frag.glsl \
    Shaders/fbo_vert.glsl \
    Shaders/frag_shadowmap.glsl \
    Shaders/frag_ssss.glsl \
    Shaders/vert_shadowmap.glsl \
    Shaders/vert_ssss.glsl \
    Shaders/vert_ssss.glsl \
    Texture/Face_Albedo.tga \
    Texture/Face_Normal.tga \
    Texture/Face_Roughness.tga \
    Texture/Face_Specular.tga
