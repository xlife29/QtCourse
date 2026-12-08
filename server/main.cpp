#include "MainWindow.h"

#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("ChatRoomServer"));
    QCoreApplication::setApplicationVersion(QStringLiteral("1.0"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Qt 多线程聊天室服务器"));
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption portOption(QStringList() << QStringLiteral("p")
                                                       << QStringLiteral("port"),
                                        QStringLiteral("自动启动监听端口"),
                                        QStringLiteral("port"),
                                        QStringLiteral("45454"));
    const QCommandLineOption headlessOption(QStringList() << QStringLiteral("headless"),
                                            QStringLiteral("隐藏窗口，供自动化连接检查使用"));
    const QCommandLineOption logFileOption(QStringList() << QStringLiteral("log-file"),
                                           QStringLiteral("日志文件路径"),
                                           QStringLiteral("path"));
    parser.addOption(portOption);
    parser.addOption(headlessOption);
    parser.addOption(logFileOption);
    parser.process(app);

    bool validPort = false;
    const uint parsedPort = parser.value(portOption).toUInt(&validPort);
    if (!validPort || parsedPort == 0 || parsedPort > 65535) {
        return 2;
    }

    MainWindow window;
    if (parser.isSet(logFileOption) && !window.setLogFilePath(parser.value(logFileOption)))
        return 4;
    if (!window.startServer(static_cast<quint16>(parsedPort)))
        return 3;
    if (!parser.isSet(headlessOption))
        window.show();
    return app.exec();
}
