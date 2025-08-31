#include <QApplication>
#include <QMainWindow>
#include <QLabel>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QMainWindow window;
    QLabel *label = new QLabel("Hello, world!", &window);
    label->setAlignment(Qt::AlignCenter);
    window.setCentralWidget(label);
    window.resize(300, 200);
    window.setWindowTitle("Hola Mundo");
    window.show();
    return app.exec();
}
