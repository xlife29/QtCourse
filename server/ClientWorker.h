#ifndef CHATROOM_CLIENTWORKER_H
#define CHATROOM_CLIENTWORKER_H

#include "../common/Protocol.h"

#include <QJsonObject>
#include <QObject>
#include <QTcpSocket>

class ClientWorker : public QObject
{
    Q_OBJECT
public:
    explicit ClientWorker(QObject *parent = nullptr);

public slots:
    void startConnection(qintptr socketDescriptor);
    void sendPacket(const QJsonObject &packet);
    void closeAfterWrite();
    void abortConnection();

signals:
    void packetReceived(ClientWorker *worker, const QJsonObject &packet);
    void logMessage(const QString &message);
    void disconnected(ClientWorker *worker);
    void finished();

private slots:
    void readAvailable();
    void handleDisconnected();
    void handleSocketError(QAbstractSocket::SocketError error);
    void handleBytesWritten(qint64 bytes);

private:
    void finishOnce();

    QTcpSocket *m_socket;
    ChatProtocol::JsonLineParser m_parser;
    bool m_finished;
    bool m_closeAfterWrite;
};

#endif // CHATROOM_CLIENTWORKER_H
