#include <QApplication>
#include <QMainWindow>
#include <QSurfaceFormat>
#include <iostream>

#include "glwidget.h"

int main(int argc, char *argv[])
{
    try {
        std::cerr << "App starting\n";
        QSurfaceFormat format;
        format.setDepthBufferSize(24);
        format.setStencilBufferSize(8);
        format.setVersion(3, 3);
        format.setProfile(QSurfaceFormat::CoreProfile);
        QSurfaceFormat::setDefaultFormat(format);

        QApplication app(argc, argv);
        std::cerr << "QApplication created\n";

        QMainWindow window;
        window.setWindowTitle("Screen Space Subsurface Scattering");
        std::cerr << "QMainWindow created\n";

        auto *glWidget = new GLWidget(&window);
        std::cerr << "GLWidget created\n";
        window.setCentralWidget(glWidget);
        std::cerr << "GLWidget set as central\n";
        window.resize(1024, 768);
        window.setMinimumSize(640, 480);
        window.show();
        std::cerr << "Window shown\n";
        window.raise();
        window.activateWindow();
        glWidget->setFocus();
        std::cerr << "GLWidget has focus\n";

        return app.exec();
    } catch (const std::exception &e) {
        std::cerr << "Exception: " << e.what() << "\n";
        return 1;
    } catch (...) {
        std::cerr << "Unknown exception\n";
        return 1;
    }
}
