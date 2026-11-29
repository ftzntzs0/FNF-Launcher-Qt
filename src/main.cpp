#include "MainWindow.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setOrganizationName("FNFVsliceLauncher");
    app.setApplicationName("FNFVsliceLauncher");

    MainWindow window;
    window.show();

    return app.exec();
}
