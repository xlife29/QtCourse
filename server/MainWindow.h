#ifndef CHATROOM_SERVER_MAINWINDOW_H
#define CHATROOM_SERVER_MAINWINDOW_H

#include "ChatServer.h"

#include <QFile>
#include <QMainWindow>

class QLabel;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    bool startServer(quint16 port);
    bool setLogFilePath(const QString &path);

private slots:
    void toggleServer();
    void updateServerState(bool running, quint16 port);
    void updateClients(const QStringList &userNames);
    void appendLog(const QString &message);

private:
    ChatServer *m_server;
    QSpinBox *m_port;
    QLabel *m_status;
    QLabel *m_clientCount;
    QListWidget *m_clients;
    QPlainTextEdit *m_log;
    QPushButton *m_toggleButton;
    QFile m_logFile;
};

#endif // CHATROOM_SERVER_MAINWINDOW_H
