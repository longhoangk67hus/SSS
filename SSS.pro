QT += widgets gui opengl openglwidgets

CONFIG += c++17 console

SOURCES += \
    src/main.cpp \
    src/glwidget.cpp \
    src/mesh.cpp \
    src/camera.cpp

HEADERS += \
    src/glwidget.h \
    src/mesh.h \
    src/camera.h

INCLUDEPATH += src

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
