#include "installerwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    InstallerWindow w;
    w.show();
    return a.exec();
}
