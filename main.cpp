#include <QApplication>
#include <QMainWindow>
#include <QSurfaceFormat>

#include "glwidget.h"

int main(int argc, char *argv[])
{
    QSurfaceFormat format;
    format.setDepthBufferSize(24);
    format.setStencilBufferSize(8);
    format.setVersion(3, 3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    QSurfaceFormat::setDefaultFormat(format);

    QApplication app(argc, argv);

    QMainWindow window;
    window.setWindowTitle("Screen Space Subsurface Scattering");

    auto *glWidget = new GLWidget(&window);
    window.setCentralWidget(glWidget);
    window.resize(1024, 768);
    window.setMinimumSize(640, 480);
    window.show();
    window.raise();
    window.activateWindow();

    return app.exec();
}
