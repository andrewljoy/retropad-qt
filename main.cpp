#include <QApplication>
#include <QStyleFactory>
#include "mainwindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("RetroPad Qt");
    app.setApplicationVersion("1.0");
    app.setOrganizationName("xAI Example");

    // Use Fusion style for a more classic look on Linux
    app.setStyle(QStyleFactory::create("Fusion"));

    MainWindow window;
    window.show();

    return app.exec();
}
