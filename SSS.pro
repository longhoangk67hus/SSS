QT += widgets gui opengl openglwidgets

CONFIG += c++17 console

# Assimp configuration
ASSIMP_PATH = "D:/Assimp/assimp-6.0.4"
ASSIMP_BUILD = "D:/Assimp/assimp-6.0.4/build"
INCLUDEPATH += $$ASSIMP_PATH/include $$ASSIMP_BUILD/include
# Link with the MinGW-built import library
LIBS += -L$$ASSIMP_BUILD/bin -lassimp

# OpenGL functions
DEFINES += QT_NO_KEYWORDS

# Ensure shaders/models are reachable from run directory
# (Qt Creator usually runs from the build folder)

# Source and header files
SOURCES += \
    camera.cpp \
    glwidget.cpp \
    main.cpp \
    mainwindow.cpp \
    mesh.cpp \
    main.cpp \
    glwidget.cpp \
    Mesh.cpp \
    camera.cpp

HEADERS += \
    camera.h \
    glwidget.h \
    mainwindow.h \
    mesh.h \
    glwidget.h \
    Mesh.h \
    camera.h

FORMS += \
    mainwindow.ui

DISTFILES += \
    Model/zen_monk_GOLD.obj \
    Shaders/combine.frag \
    Shaders/fragment.frag \
    Shaders/fragmentDepth.frag \
    Shaders/sssBlur.frag \
    Shaders/sssBlur.vert \
    Shaders/vertex.vert \
    Shaders/vertexDepth.vert \
    Texture/nefrit_zedun_texture_BaseColor.png \
    Texture/nefrit_zedun_texture_Metallic.png \
    Texture/nefrit_zedun_texture_Normal.png \
    Texture/nefrit_zedun_texture_Roughness.png

