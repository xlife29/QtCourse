#include "ClientWorker.h"

#include <QOverload>

ClientWorker::ClientWorker(QObject *parent)
    : QObject(parent), m_socket(nullptr), m_finished(false), m_closeAfterWrite(false)
{
}

void ClientWorker::startConnection(qintptr socketDescriptor)
{
    if (m_socket || m_finished)
        return;

    m_socket = new QTcpSocket(this);
    connect(m_socket, &QTcpSocket::readyRead, this, &ClientWorker::readAvailable);
    connect(m_socket, &QTcpSocket::disconnected,
            this, &ClientWorker::handleDisconnected);
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
    connect(m_socket, &QTcpSocket::errorOccurred,
            this, &ClientWorker::handleSocketError);
#else
    connect(m_socket,
            QOverload<QAbstractSocket::SocketError>::of(&QTcpSocket::error),
            this, &ClientWorker::handleSocketError);
#endif
    connect(m_socket, &QTcpSocket::bytesWritten,
            this, &ClientWorker::handleBytesWritten);

    if (!m_socket->setSocketDescriptor(socketDescriptor)) {
        emit logMessage(QStringLiteral("无法接管客户端 socket：%1")
                            .arg(m_socket->errorString()));
        finishOnce();
        return;
    }
    emit logMessage(QStringLiteral("客户端 TCP 连接已接入"));
}

void ClientWorker::readAvailable()
{
    if (!m_socket)
        return;

    QList<QJsonObject> packets;
    QString errorMessage;
    if (!m_parser.feed(m_socket->readAll(), &packets, &errorMessage)) {
        emit logMessage(QStringLiteral("客户端协议错误：%1").arg(errorMessage));
        m_socket->abort();
        return;
    }

    for (const QJsonObject &packet : packets)
        emit packetReceived(this, packet);
}

void ClientWorker::sendPacket(const QJsonObject &packet)
{
    if (!m_socket || m_socket->state() == QAbstractSocket::UnconnectedState)
        return;

    if (m_socket->write(ChatProtocol::encode(packet)) < 0) {
        emit logMessage(QStringLiteral("向客户端写入失败：%1")
                            .arg(m_socket->errorString()));
        m_socket->abort();
    }
}

void ClientWorker::closeAfterWrite()
{
    if (!m_socket || m_socket->state() == QAbstractSocket::UnconnectedState) {
        finishOnce();
        return;
    }

    if (m_socket->bytesToWrite() == 0)
        m_socket->disconnectFromHost();
    else
        m_closeAfterWrite = true;
}

void ClientWorker::abortConnection()
{
    if (!m_socket || m_socket->state() == QAbstractSocket::UnconnectedState) {
        finishOnce();
        return;
    }
    m_socket->abort();
}

void ClientWorker::handleDisconnected()
{
    finishOnce();
}

void ClientWorker::handleSocketError(QAbstractSocket::SocketError error)
{
    if (error == QAbstractSocket::RemoteHostClosedError) {
        emit logMessage(QStringLiteral("客户端关闭了 TCP 连接"));
    } else if (m_socket) {
        emit logMessage(QStringLiteral("客户端 socket 错误：%1")
                            .arg(m_socket->errorString()));
    }
}

void ClientWorker::handleBytesWritten(qint64 bytes)
{
    Q_UNUSED(bytes)
    if (m_closeAfterWrite && m_socket && m_socket->bytesToWrite() == 0) {
        m_closeAfterWrite = false;
        m_socket->disconnectFromHost();
    }
}

void ClientWorker::finishOnce()
{
    if (m_finished)
        return;
    m_finished = true;
    emit disconnected(this);
    emit finished();
}
