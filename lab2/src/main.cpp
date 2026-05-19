#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("Lab2 — Градационные преобразования");
    MainWindow w;
    w.resize(1280, 800);
    w.show();
    return app.exec();
}
