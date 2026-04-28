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
    src/main.cpp \
    src/glwidget.cpp \
    src/Mesh.cpp \
    src/camera.cpp

HEADERS += \
    camera.h \
    glwidget.h \
    mainwindow.h \
    mesh.h \
    src/glwidget.h \
    src/Mesh.h \
    src/camera.h

FORMS += \
    mainwindow.ui

DISTFILES += \
    Model/zen_monk_GOLD.obj \
    Shaders/fragment.frag \
    Shaders/fragmentDepth.frag \
    Shaders/vertex.vert \
    Shaders/vertexDepth.vert \
    Texture/nefrit_zedun_texture_BaseColor.png \
    Texture/nefrit_zedun_texture_Metallic.png \
    Texture/nefrit_zedun_texture_Normal.png \
    Texture/nefrit_zedun_texture_Roughness.png

