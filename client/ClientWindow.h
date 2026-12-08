#ifndef CHATROOM_CLIENTWINDOW_H
#define CHATROOM_CLIENTWINDOW_H

#include "../common/Protocol.h"

#include <QMainWindow>
#include <QTcpSocket>

class QComboBox;
class QCloseEvent;
class QJsonArray;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QStackedWidget;
class QSpinBox;
class QTextBrowser;
class QWidget;

class ClientWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit ClientWindow(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void connectToServer();
    void handleConnected();
    void readAvailable();
    void handleDisconnected();
    void handleSocketError(QAbstractSocket::SocketError error);
    void sendMessage();
    void leaveChat();

private:
    void handlePacket(const QJsonObject &packet);
    void sendPacket(const QJsonObject &packet);
    void updateUsers(const QJsonArray &users);
    void appendLine(const QString &text, const QString &color);
    void returnToLogin(const QString &status);

    QTcpSocket *m_socket;
    ChatProtocol::JsonLineParser m_parser;
    QStackedWidget *m_pages;
    QWidget *m_loginPage;
    QWidget *m_chatPage;
    QLineEdit *m_hostEdit;
    QLineEdit *m_nameEdit;
    QSpinBox *m_portSpin;
    QLabel *m_loginStatus;
    QPushButton *m_connectButton;
    QTextBrowser *m_transcript;
    QListWidget *m_users;
    QComboBox *m_recipient;
    QLineEdit *m_messageEdit;
    QPushButton *m_sendButton;
    QPushButton *m_leaveButton;
    QLabel *m_chatStatus;
    QString m_userName;
    bool m_loginPending;
    bool m_loggedIn;
    bool m_userRequestedExit;
    bool m_errorShown;
};

#endif // CHATROOM_CLIENTWINDOW_H
