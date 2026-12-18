/**
 * @file main.cpp
 * @brief Point d'entrée de l'application.
 * @author BARRO Lamine
 */

#include "mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MainWindow w;
    w.show();
    return QApplication::exec();
}
