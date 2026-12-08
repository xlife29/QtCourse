#include "ClientWindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("ChatRoomClient"));
    QCoreApplication::setApplicationVersion(QStringLiteral("1.0"));

    ClientWindow window;
    window.show();
    return app.exec();
}
