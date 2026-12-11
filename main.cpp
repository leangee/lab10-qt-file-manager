#include "filemanager.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName("QtLabs");
    QCoreApplication::setApplicationName("FileManagerLab");
    FileManager window;
    window.show();
    return app.exec();
}
