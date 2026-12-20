/**
 * @file UI/main_gui.cpp
 * @brief Punto de entrada de la aplicación gráfica en Qt 6.
 */

#include <QApplication>

#include "UI/main_window.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    MainWindow window;
    window.show();
    return app.exec();
}