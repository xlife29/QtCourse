#ifndef CHATROOM_CHATSERVER_H
#define CHATROOM_CHATSERVER_H

#include "ClientWorker.h"

#include <QHash>
#include <QHostAddress>
#include <QSet>
#include <QTcpServer>
#include <QThread>

class ChatServer : public QTcpServer
{
    Q_OBJECT
public:
    explicit ChatServer(QObject *parent = nullptr);
    ~ChatServer() override;

    bool start(quint16 port, QString *errorMessage = nullptr);
    void stop();
    bool isListening() const;
    quint16 listeningPort() const;
    int clientCount() const;

signals:
    void logMessage(const QString &message);
    void clientsChanged(const QStringList &userNames);
    void serverStateChanged(bool running, quint16 port);

protected:
    void incomingConnection(qintptr socketDescriptor) override;

private slots:
    void handlePacket(ClientWorker *worker, const QJsonObject &packet);
    void handleDisconnected(ClientWorker *worker);

private:
    struct Session {
        QThread *thread;
        ClientWorker *worker;
        QString userName;
    };

    QStringList userNames() const;
    void sendTo(ClientWorker *worker, const QJsonObject &packet);
    void sendError(ClientWorker *worker, const QString &message, bool closeAfterWrite = false);
    void broadcast(const QJsonObject &packet);
    void broadcastUserList();
    void sendSystemMessage(const QString &text);

    QHash<ClientWorker *, Session> m_sessions;
    QHash<QString, ClientWorker *> m_usersByKey;
    QSet<QThread *> m_threads;
};

#endif // CHATROOM_CHATSERVER_H
