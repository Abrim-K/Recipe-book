#include "MainWindow.h"
#include <QApplication>
#include <QSettings>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("RecipeBook");
    QApplication::setOrganizationName("Abrim");
    QSettings::setDefaultFormat(QSettings::IniFormat);
    MainWindow window;
    window.show();
    return app.exec();
}
