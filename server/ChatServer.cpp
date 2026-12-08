#include "ChatServer.h"

#include <QDateTime>
#include <QJsonArray>
#include <QMetaObject>
#include <QRegularExpression>

ChatServer::ChatServer(QObject *parent)
    : QTcpServer(parent)
{
    qRegisterMetaType<QJsonObject>("QJsonObject");
    qRegisterMetaType<ClientWorker *>("ClientWorker*");
}

ChatServer::~ChatServer()
{
    close();
    const QList<QThread *> threads = m_threads.values();
    for (QThread *thread : threads) {
        if (thread && thread->isRunning())
            thread->quit();
    }
    for (QThread *thread : threads) {
        if (thread && thread->isRunning())
            thread->wait(2000);
    }
}

bool ChatServer::start(quint16 port, QString *errorMessage)
{
    if (isListening())
        return true;
    if (!m_sessions.isEmpty()) {
        if (errorMessage)
            *errorMessage = QStringLiteral("正在清理已断开的连接，请稍后再启动");
        return false;
    }

    if (!listen(QHostAddress::AnyIPv4, port)) {
        if (errorMessage)
            *errorMessage = errorString();
        emit logMessage(QStringLiteral("服务器启动失败：%1").arg(errorString()));
        emit serverStateChanged(false, 0);
        return false;
    }

    emit logMessage(QStringLiteral("服务器已启动，监听端口 %1").arg(serverPort()));
    emit serverStateChanged(true, serverPort());
    return true;
}

void ChatServer::stop()
{
    if (!isListening())
        return;

    close();
    emit logMessage(QStringLiteral("服务器已停止，正在断开客户端"));
    emit serverStateChanged(false, 0);

    const QList<Session> sessions = m_sessions.values();
    for (const Session &session : sessions) {
        if (session.worker)
            QMetaObject::invokeMethod(session.worker, "abortConnection",
                                      Qt::QueuedConnection);
    }
}

bool ChatServer::isListening() const
{
    return QTcpServer::isListening();
}

quint16 ChatServer::listeningPort() const
{
    return isListening() ? serverPort() : 0;
}

int ChatServer::clientCount() const
{
    return m_usersByKey.size();
}

void ChatServer::incomingConnection(qintptr socketDescriptor)
{
    QThread *thread = new QThread(this);
    ClientWorker *worker = new ClientWorker;
    worker->moveToThread(thread);

    Session session;
    session.thread = thread;
    session.worker = worker;
    m_sessions.insert(worker, session);
    m_threads.insert(thread);

    connect(thread, &QThread::started, worker,
            [worker, socketDescriptor]() { worker->startConnection(socketDescriptor); });
    connect(worker, &ClientWorker::packetReceived,
            this, &ChatServer::handlePacket, Qt::QueuedConnection);
    connect(worker, &ClientWorker::logMessage,
            this, &ChatServer::logMessage, Qt::QueuedConnection);
    connect(worker, &ClientWorker::disconnected,
            this, &ChatServer::handleDisconnected, Qt::QueuedConnection);
    connect(worker, &ClientWorker::finished,
            thread, &QThread::quit, Qt::DirectConnection);
    connect(thread, &QThread::finished,
            worker, &QObject::deleteLater);
    connect(thread, &QThread::finished, this, [this, thread]() {
        m_threads.remove(thread);
        thread->deleteLater();
    });

    thread->start();
    emit logMessage(QStringLiteral("已为新连接创建工作线程"));
}

void ChatServer::handlePacket(ClientWorker *worker, const QJsonObject &packet)
{
    auto sessionIt = m_sessions.find(worker);
    if (sessionIt == m_sessions.end())
        return;

    const QString type = packet.value(QStringLiteral("type")).toString();
    if (sessionIt->userName.isEmpty()) {
        if (type != QStringLiteral("login")) {
            sendError(worker, QStringLiteral("请先登录聊天室"), true);
            return;
        }

        const QString userName = packet.value(QStringLiteral("username")).toString().trimmed();
        static const QRegularExpression controlCharacters(QStringLiteral("[\\x00-\\x1F\\x7F]"));
        if (userName.isEmpty() || userName.size() > 20
                || userName.contains(controlCharacters)) {
            sendError(worker, QStringLiteral("昵称长度须为 1 到 20 个字符，且不能包含控制字符"), true);
            return;
        }

        const QString key = userName.toCaseFolded();
        if (m_usersByKey.contains(key)) {
            sendError(worker, QStringLiteral("该昵称已在使用，请换一个昵称"), true);
            emit logMessage(QStringLiteral("拒绝重复昵称：%1").arg(userName));
            return;
        }

        sessionIt->userName = userName;
        m_usersByKey.insert(key, worker);

        QJsonObject welcome = ChatProtocol::packet(QStringLiteral("welcome"));
        welcome.insert(QStringLiteral("username"), userName);
        sendTo(worker, welcome);
        emit clientsChanged(userNames());
        sendSystemMessage(QStringLiteral("%1 加入了聊天室").arg(userName));
        broadcastUserList();
        emit logMessage(QStringLiteral("用户登录：%1，当前在线 %2 人")
                            .arg(userName).arg(m_usersByKey.size()));
        return;
    }

    if (type == QStringLiteral("message")) {
        const QString text = packet.value(QStringLiteral("text")).toString().trimmed();
        if (text.isEmpty() || text.size() > ChatProtocol::MaxMessageChars) {
            sendError(worker, QStringLiteral("消息不能为空，且不能超过 %1 个字符")
                                  .arg(ChatProtocol::MaxMessageChars));
            return;
        }

        QJsonObject message = ChatProtocol::packet(QStringLiteral("broadcast"));
        message.insert(QStringLiteral("sender"), sessionIt->userName);
        message.insert(QStringLiteral("text"), text);
        message.insert(QStringLiteral("time"), QDateTime::currentDateTime().toString(Qt::ISODate));
        broadcast(message);
        emit logMessage(QStringLiteral("广播消息，发送者=%1，内容=%2")
                            .arg(sessionIt->userName, text));
        return;
    }

    if (type == QStringLiteral("private")) {
        const QString text = packet.value(QStringLiteral("text")).toString().trimmed();
        const QString recipient = packet.value(QStringLiteral("recipient")).toString().trimmed();
        if (text.isEmpty() || text.size() > ChatProtocol::MaxMessageChars) {
            sendError(worker, QStringLiteral("私聊内容不能为空，且不能超过 %1 个字符")
                                  .arg(ChatProtocol::MaxMessageChars));
            return;
        }

        ClientWorker *target = m_usersByKey.value(recipient.toCaseFolded(), nullptr);
        if (!target) {
            sendError(worker, QStringLiteral("用户“%1”当前不在线").arg(recipient));
            return;
        }

        QJsonObject message = ChatProtocol::packet(QStringLiteral("private"));
        message.insert(QStringLiteral("sender"), sessionIt->userName);
        message.insert(QStringLiteral("recipient"), m_sessions.value(target).userName);
        message.insert(QStringLiteral("text"), text);
        message.insert(QStringLiteral("time"), QDateTime::currentDateTime().toString(Qt::ISODate));
        sendTo(target, message);
        if (target != worker)
            sendTo(worker, message);
        emit logMessage(QStringLiteral("私聊消息，发送者=%1，接收者=%2")
                            .arg(sessionIt->userName, m_sessions.value(target).userName));
        return;
    }

    if (type == QStringLiteral("logout")) {
        emit logMessage(QStringLiteral("用户主动退出：%1").arg(sessionIt->userName));
        QMetaObject::invokeMethod(worker, "closeAfterWrite", Qt::QueuedConnection);
        return;
    }

    sendError(worker, QStringLiteral("不支持的消息类型：%1").arg(type));
}

void ChatServer::handleDisconnected(ClientWorker *worker)
{
    auto sessionIt = m_sessions.find(worker);
    if (sessionIt == m_sessions.end())
        return;

    const QString userName = sessionIt->userName;
    if (!userName.isEmpty()) {
        m_usersByKey.remove(userName.toCaseFolded());
        emit logMessage(QStringLiteral("用户离线：%1，当前在线 %2 人")
                            .arg(userName).arg(m_usersByKey.size()));
    } else {
        emit logMessage(QStringLiteral("未登录客户端连接已关闭"));
    }

    m_sessions.erase(sessionIt);
    emit clientsChanged(userNames());
    if (!userName.isEmpty() && isListening()) {
        sendSystemMessage(QStringLiteral("%1 离开了聊天室").arg(userName));
        broadcastUserList();
    }
}

QStringList ChatServer::userNames() const
{
    QStringList names;
    names.reserve(m_usersByKey.size());
    for (auto it = m_usersByKey.cbegin(); it != m_usersByKey.cend(); ++it) {
        const auto sessionIt = m_sessions.constFind(it.value());
        if (sessionIt != m_sessions.cend() && !sessionIt->userName.isEmpty())
            names.append(sessionIt->userName);
    }
    names.sort(Qt::CaseInsensitive);
    return names;
}

void ChatServer::sendTo(ClientWorker *worker, const QJsonObject &packet)
{
    if (!worker)
        return;
    QMetaObject::invokeMethod(worker, "sendPacket", Qt::QueuedConnection,
                              Q_ARG(QJsonObject, packet));
}

void ChatServer::sendError(ClientWorker *worker, const QString &message,
                           bool closeAfterWrite)
{
    QJsonObject errorPacket = ChatProtocol::packet(QStringLiteral("error"));
    errorPacket.insert(QStringLiteral("message"), message);
    sendTo(worker, errorPacket);
    if (closeAfterWrite)
        QMetaObject::invokeMethod(worker, "closeAfterWrite", Qt::QueuedConnection);
}

void ChatServer::broadcast(const QJsonObject &packet)
{
    for (auto it = m_sessions.cbegin(); it != m_sessions.cend(); ++it) {
        if (!it->userName.isEmpty())
            sendTo(it.key(), packet);
    }
}

void ChatServer::broadcastUserList()
{
    QJsonArray users;
    const QStringList names = userNames();
    for (const QString &name : names)
        users.append(name);

    QJsonObject packet = ChatProtocol::packet(QStringLiteral("users"));
    packet.insert(QStringLiteral("users"), users);
    broadcast(packet);
}

void ChatServer::sendSystemMessage(const QString &text)
{
    QJsonObject packet = ChatProtocol::packet(QStringLiteral("system"));
    packet.insert(QStringLiteral("text"), text);
    packet.insert(QStringLiteral("time"), QDateTime::currentDateTime().toString(Qt::ISODate));
    broadcast(packet);
}
