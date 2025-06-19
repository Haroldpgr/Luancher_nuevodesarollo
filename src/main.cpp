#include <QGuiApplication>
#include <QApplication>
#include "MainWindow.h"

int main(int argc, char *argv[]) {
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);

    QApplication app(argc, argv);
    MainWindow w;
    w.show();
    return app.exec();
}
