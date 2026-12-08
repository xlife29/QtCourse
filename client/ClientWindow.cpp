#include "ClientWindow.h"

#include <QCloseEvent>
#include <QComboBox>
#include <QDateTime>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonValue>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QOverload>
#include <QPushButton>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTextBrowser>
#include <QVBoxLayout>
#include <QWidget>

ClientWindow::ClientWindow(QWidget *parent)
    : QMainWindow(parent), m_socket(new QTcpSocket(this)),
      m_pages(new QStackedWidget(this)), m_loginPage(nullptr), m_chatPage(nullptr),
      m_hostEdit(nullptr), m_nameEdit(nullptr), m_portSpin(nullptr),
      m_loginStatus(nullptr), m_connectButton(nullptr), m_transcript(nullptr),
      m_users(nullptr), m_recipient(nullptr), m_messageEdit(nullptr),
      m_sendButton(nullptr), m_leaveButton(nullptr), m_chatStatus(nullptr),
      m_loginPending(false), m_loggedIn(false), m_userRequestedExit(false),
      m_errorShown(false)
{
    setWindowTitle(QStringLiteral("多人聊天室 · 客户端"));
    resize(980, 680);
    setMinimumSize(760, 540);
    setCentralWidget(m_pages);

    m_loginPage = new QWidget(m_pages);
    auto *loginRoot = new QVBoxLayout(m_loginPage);
    loginRoot->setContentsMargins(50, 38, 50, 42);
    loginRoot->setSpacing(18);

    auto *loginTitle = new QLabel(QStringLiteral("一起聊聊"), m_loginPage);
    loginTitle->setObjectName(QStringLiteral("pageTitle"));
    auto *loginSubtitle = new QLabel(QStringLiteral("连接到聊天室服务器，开始多人实时交流。"), m_loginPage);
    loginSubtitle->setObjectName(QStringLiteral("subtitle"));
    loginRoot->addWidget(loginTitle);
    loginRoot->addWidget(loginSubtitle);
    loginRoot->addStretch();

    auto *loginCard = new QWidget(m_loginPage);
    loginCard->setObjectName(QStringLiteral("loginCard"));
    loginCard->setMaximumWidth(500);
    auto *cardLayout = new QVBoxLayout(loginCard);
    cardLayout->setContentsMargins(28, 26, 28, 26);
    cardLayout->setSpacing(16);
    auto *cardTitle = new QLabel(QStringLiteral("登录聊天室"), loginCard);
    cardTitle->setObjectName(QStringLiteral("panelTitle"));
    cardLayout->addWidget(cardTitle);

    auto *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    form->setHorizontalSpacing(18);
    form->setVerticalSpacing(12);
    m_hostEdit = new QLineEdit(QStringLiteral("127.0.0.1"), loginCard);
    m_portSpin = new QSpinBox(loginCard);
    m_portSpin->setRange(1, 65535);
    m_portSpin->setValue(45454);
    m_nameEdit = new QLineEdit(loginCard);
    m_nameEdit->setMaxLength(20);
    m_nameEdit->setPlaceholderText(QStringLiteral("请输入 1–20 个字符"));
    form->addRow(QStringLiteral("服务器地址"), m_hostEdit);
    form->addRow(QStringLiteral("端口"), m_portSpin);
    form->addRow(QStringLiteral("昵称"), m_nameEdit);
    cardLayout->addLayout(form);

    m_connectButton = new QPushButton(QStringLiteral("连接并进入"), loginCard);
    m_connectButton->setObjectName(QStringLiteral("primaryButton"));
    cardLayout->addWidget(m_connectButton);
    m_loginStatus = new QLabel(QStringLiteral("未连接"), loginCard);
    m_loginStatus->setObjectName(QStringLiteral("statusText"));
    m_loginStatus->setWordWrap(true);
    cardLayout->addWidget(m_loginStatus);

    auto *cardRow = new QHBoxLayout;
    cardRow->addStretch();
    cardRow->addWidget(loginCard);
    cardRow->addStretch();
    loginRoot->addLayout(cardRow);
    loginRoot->addStretch();
    auto *loginFoot = new QLabel(QStringLiteral("消息使用 UTF-8 JSON 传输 · 支持广播和私聊"), m_loginPage);
    loginFoot->setObjectName(QStringLiteral("subtitle"));
    loginRoot->addWidget(loginFoot);

    m_chatPage = new QWidget(m_pages);
    auto *chatRoot = new QVBoxLayout(m_chatPage);
    chatRoot->setContentsMargins(22, 18, 22, 18);
    chatRoot->setSpacing(12);
    auto *chatHeader = new QHBoxLayout;
    auto *chatTitle = new QLabel(QStringLiteral("聊天室"), m_chatPage);
    chatTitle->setObjectName(QStringLiteral("pageTitle"));
    m_chatStatus = new QLabel(QStringLiteral("● 已连接"), m_chatPage);
    m_chatStatus->setObjectName(QStringLiteral("connectedStatus"));
    chatHeader->addWidget(chatTitle);
    chatHeader->addStretch();
    chatHeader->addWidget(m_chatStatus);
    chatRoot->addLayout(chatHeader);

    auto *conversation = new QHBoxLayout;
    conversation->setSpacing(14);
    auto *messagePanel = new QWidget(m_chatPage);
    messagePanel->setObjectName(QStringLiteral("panel"));
    auto *messagePanelLayout = new QVBoxLayout(messagePanel);
    messagePanelLayout->setContentsMargins(14, 14, 14, 14);
    m_transcript = new QTextBrowser(messagePanel);
    m_transcript->setOpenExternalLinks(false);
    m_transcript->setObjectName(QStringLiteral("transcript"));
    messagePanelLayout->addWidget(m_transcript);

    auto *composeRow = new QHBoxLayout;
    composeRow->setSpacing(8);
    m_recipient = new QComboBox(messagePanel);
    m_recipient->addItem(QStringLiteral("所有人（广播）"), QString());
    m_recipient->setMinimumWidth(150);
    m_messageEdit = new QLineEdit(messagePanel);
    m_messageEdit->setMaxLength(ChatProtocol::MaxMessageChars);
    m_messageEdit->setPlaceholderText(QStringLiteral("输入消息，按 Enter 发送"));
    m_sendButton = new QPushButton(QStringLiteral("发送"), messagePanel);
    m_sendButton->setObjectName(QStringLiteral("primaryButton"));
    composeRow->addWidget(m_recipient);
    composeRow->addWidget(m_messageEdit, 1);
    composeRow->addWidget(m_sendButton);
    messagePanelLayout->addLayout(composeRow);

    auto *usersPanel = new QWidget(m_chatPage);
    usersPanel->setObjectName(QStringLiteral("panel"));
    usersPanel->setMinimumWidth(190);
    auto *usersLayout = new QVBoxLayout(usersPanel);
    usersLayout->setContentsMargins(14, 14, 14, 14);
    auto *usersTitle = new QLabel(QStringLiteral("在线成员"), usersPanel);
    usersTitle->setObjectName(QStringLiteral("panelTitle"));
    m_users = new QListWidget(usersPanel);
    m_users->setObjectName(QStringLiteral("userList"));
    usersLayout->addWidget(usersTitle);
    usersLayout->addWidget(m_users, 1);
    m_leaveButton = new QPushButton(QStringLiteral("退出聊天室"), usersPanel);
    usersLayout->addWidget(m_leaveButton);

    conversation->addWidget(messagePanel, 4);
    conversation->addWidget(usersPanel, 1);
    chatRoot->addLayout(conversation, 1);
    m_pages->addWidget(m_loginPage);
    m_pages->addWidget(m_chatPage);
    m_pages->setCurrentWidget(m_loginPage);

    setStyleSheet(QStringLiteral(
        "QMainWindow, QWidget { background: #f3f7f8; color: #17343d; font-family: 'Microsoft YaHei UI', 'Segoe UI'; font-size: 10pt; }"
        "#pageTitle { font-size: 23pt; font-weight: 700; color: #123c45; }"
        "#subtitle, #statusText { color: #66818a; }"
        "#loginCard, #panel { background: #ffffff; border: 1px solid #dbe7e9; border-radius: 13px; }"
        "#panelTitle { font-size: 12pt; font-weight: 650; color: #244b54; }"
        "QLineEdit, QSpinBox, QComboBox { background: white; border: 1px solid #c9d9dc; border-radius: 7px; padding: 8px 10px; selection-background-color: #85c8bb; }"
        "QLineEdit:focus, QSpinBox:focus, QComboBox:focus { border: 1px solid #168a7b; }"
        "QPushButton { border: 1px solid #cadbdd; background: white; border-radius: 8px; padding: 9px 16px; font-weight: 600; }"
        "QPushButton:hover { background: #edf7f6; }"
        "#primaryButton { background: #087f72; color: white; border: 0; }"
        "#primaryButton:hover { background: #066c61; }"
        "#transcript, #userList { background: #fbfdfd; border: 1px solid #e5edef; border-radius: 9px; padding: 9px; }"
        "#connectedStatus { color: #07836f; font-weight: 650; }"));

    connect(m_connectButton, &QPushButton::clicked,
            this, &ClientWindow::connectToServer);
    connect(m_nameEdit, &QLineEdit::returnPressed,
            this, &ClientWindow::connectToServer);
    connect(m_socket, &QTcpSocket::connected,
            this, &ClientWindow::handleConnected);
    connect(m_socket, &QTcpSocket::readyRead,
            this, &ClientWindow::readAvailable);
    connect(m_socket, &QTcpSocket::disconnected,
            this, &ClientWindow::handleDisconnected);
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
    connect(m_socket, &QTcpSocket::errorOccurred,
            this, &ClientWindow::handleSocketError);
#else
    connect(m_socket,
            QOverload<QAbstractSocket::SocketError>::of(&QTcpSocket::error),
            this, &ClientWindow::handleSocketError);
#endif
    connect(m_sendButton, &QPushButton::clicked,
            this, &ClientWindow::sendMessage);
    connect(m_messageEdit, &QLineEdit::returnPressed,
            this, &ClientWindow::sendMessage);
    connect(m_leaveButton, &QPushButton::clicked,
            this, &ClientWindow::leaveChat);
}

void ClientWindow::connectToServer()
{
    if (m_socket->state() != QAbstractSocket::UnconnectedState) {
        m_loginStatus->setText(QStringLiteral("正在连接或等待服务器响应"));
        return;
    }

    m_userName = m_nameEdit->text().trimmed();
    if (m_userName.isEmpty()) {
        m_loginStatus->setText(QStringLiteral("请先填写昵称"));
        m_nameEdit->setFocus();
        return;
    }
    if (m_hostEdit->text().trimmed().isEmpty()) {
        m_loginStatus->setText(QStringLiteral("请填写服务器地址"));
        m_hostEdit->setFocus();
        return;
    }

    m_parser.reset();
    m_loginPending = true;
    m_loggedIn = false;
    m_userRequestedExit = false;
    m_errorShown = false;
    m_connectButton->setEnabled(false);
    m_loginStatus->setText(QStringLiteral("正在连接 %1:%2…")
                               .arg(m_hostEdit->text().trimmed())
                               .arg(m_portSpin->value()));
    m_socket->connectToHost(m_hostEdit->text().trimmed(),
                            static_cast<quint16>(m_portSpin->value()));
}

void ClientWindow::handleConnected()
{
    QJsonObject login = ChatProtocol::packet(QStringLiteral("login"));
    login.insert(QStringLiteral("username"), m_userName);
    sendPacket(login);
    m_loginStatus->setText(QStringLiteral("TCP 已连接，正在验证昵称…"));
}

void ClientWindow::readAvailable()
{
    QList<QJsonObject> packets;
    QString errorMessage;
    if (!m_parser.feed(m_socket->readAll(), &packets, &errorMessage)) {
        m_loginStatus->setText(QStringLiteral("服务器消息解析失败：%1").arg(errorMessage));
        m_socket->abort();
        return;
    }

    for (const QJsonObject &packet : packets)
        handlePacket(packet);
}

void ClientWindow::handlePacket(const QJsonObject &packet)
{
    const QString type = packet.value(QStringLiteral("type")).toString();
    if (type == QStringLiteral("welcome")) {
        m_userName = packet.value(QStringLiteral("username")).toString(m_userName);
        m_loginPending = false;
        m_loggedIn = true;
        m_connectButton->setEnabled(true);
        m_chatStatus->setText(QStringLiteral("● 已连接 · %1").arg(m_userName));
        m_pages->setCurrentWidget(m_chatPage);
        appendLine(QStringLiteral("已连接到聊天室，欢迎 %1。可在发送框选择广播或私聊。")
                       .arg(m_userName), QStringLiteral("#538078"));
        statusBar()->showMessage(QStringLiteral("已连接到服务器"), 4000);
        return;
    }

    if (type == QStringLiteral("error")) {
        const QString message = packet.value(QStringLiteral("message")).toString();
        if (m_loginPending) {
            m_loginPending = false;
            m_connectButton->setEnabled(true);
            m_loginStatus->setText(message);
        } else if (m_loggedIn) {
            statusBar()->showMessage(message, 5000);
        }
        if (!m_errorShown) {
            m_errorShown = true;
            QMessageBox::warning(this, QStringLiteral("聊天室提示"), message);
        }
        return;
    }

    if (type == QStringLiteral("users")) {
        updateUsers(packet.value(QStringLiteral("users")).toArray());
    } else if (type == QStringLiteral("system")) {
        appendLine(packet.value(QStringLiteral("text")).toString(), QStringLiteral("#71878c"));
    } else if (type == QStringLiteral("broadcast")) {
        const QString sender = packet.value(QStringLiteral("sender")).toString();
        const QString text = packet.value(QStringLiteral("text")).toString();
        appendLine(QStringLiteral("%1：%2").arg(sender, text), QStringLiteral("#244b54"));
    } else if (type == QStringLiteral("private")) {
        const QString sender = packet.value(QStringLiteral("sender")).toString();
        const QString recipient = packet.value(QStringLiteral("recipient")).toString();
        const QString text = packet.value(QStringLiteral("text")).toString();
        const QString direction = sender == m_userName
                ? QStringLiteral("私聊给 %1").arg(recipient)
                : QStringLiteral("来自 %1 的私聊").arg(sender);
        appendLine(QStringLiteral("[%1] %2").arg(direction, text), QStringLiteral("#6d55a1"));
    }
}

void ClientWindow::handleDisconnected()
{
    const bool wasLoggedIn = m_loggedIn;
    const bool wasLoginPending = m_loginPending;
    m_loggedIn = false;
    m_loginPending = false;
    m_connectButton->setEnabled(true);
    m_users->clear();
    m_recipient->clear();
    m_recipient->addItem(QStringLiteral("所有人（广播）"), QString());

    if (m_userRequestedExit) {
        returnToLogin(QStringLiteral("已退出聊天室，可重新连接。"));
    } else if (wasLoggedIn) {
        returnToLogin(QStringLiteral("服务器连接已断开，请检查服务器状态后重连。"));
        if (!m_errorShown) {
            m_errorShown = true;
            QMessageBox::warning(this, QStringLiteral("连接已断开"),
                                 QStringLiteral("服务器连接已断开。你可以检查服务器状态后重新连接。"));
        }
    } else if (wasLoginPending) {
        returnToLogin(QStringLiteral("连接已关闭，请检查地址、端口和服务器状态。"));
    }
    m_userRequestedExit = false;
}

void ClientWindow::handleSocketError(QAbstractSocket::SocketError error)
{
    Q_UNUSED(error)
    const QString message = m_socket->errorString();
    if (m_loginPending) {
        m_loginPending = false;
        m_connectButton->setEnabled(true);
        m_loginStatus->setText(QStringLiteral("连接失败：%1").arg(message));
        if (!m_errorShown) {
            m_errorShown = true;
            QMessageBox::warning(this, QStringLiteral("连接失败"), message);
        }
    } else if (m_loggedIn) {
        statusBar()->showMessage(QStringLiteral("网络错误：%1").arg(message), 6000);
    }
}

void ClientWindow::sendMessage()
{
    if (!m_loggedIn || m_socket->state() != QAbstractSocket::ConnectedState)
        return;

    const QString text = m_messageEdit->text().trimmed();
    if (text.isEmpty())
        return;
    const QString recipient = m_recipient->currentData().toString();
    QJsonObject packet = ChatProtocol::packet(recipient.isEmpty()
                                               ? QStringLiteral("message")
                                               : QStringLiteral("private"));
    packet.insert(QStringLiteral("text"), text);
    if (!recipient.isEmpty())
        packet.insert(QStringLiteral("recipient"), recipient);
    sendPacket(packet);
    m_messageEdit->clear();
}

void ClientWindow::leaveChat()
{
    if (!m_loggedIn)
        return;
    m_userRequestedExit = true;
    m_leaveButton->setEnabled(false);
    QJsonObject logout = ChatProtocol::packet(QStringLiteral("logout"));
    sendPacket(logout);
    m_socket->disconnectFromHost();
    m_chatStatus->setText(QStringLiteral("正在退出…"));
}

void ClientWindow::updateUsers(const QJsonArray &users)
{
    const QString selected = m_recipient->currentData().toString();
    m_users->clear();
    m_recipient->clear();
    m_recipient->addItem(QStringLiteral("所有人（广播）"), QString());
    for (const QJsonValue &value : users) {
        if (!value.isString())
            continue;
        const QString name = value.toString();
        m_users->addItem(name);
        if (name != m_userName)
            m_recipient->addItem(QStringLiteral("私聊：%1").arg(name), name);
    }
    const int selectedIndex = m_recipient->findData(selected);
    if (selectedIndex >= 0)
        m_recipient->setCurrentIndex(selectedIndex);
}

void ClientWindow::appendLine(const QString &text, const QString &color)
{
    if (!m_transcript)
        return;
    const QString safeText = text.toHtmlEscaped();
    m_transcript->append(QStringLiteral("<span style=\"color:%1\">%2</span>")
                             .arg(color, safeText));
}

void ClientWindow::sendPacket(const QJsonObject &packet)
{
    if (m_socket->state() != QAbstractSocket::ConnectedState)
        return;
    if (m_socket->write(ChatProtocol::encode(packet)) < 0)
        statusBar()->showMessage(QStringLiteral("发送失败：%1").arg(m_socket->errorString()), 5000);
}

void ClientWindow::returnToLogin(const QString &status)
{
    m_pages->setCurrentWidget(m_loginPage);
    m_loginStatus->setText(status);
    m_chatStatus->setText(QStringLiteral("● 未连接"));
    m_leaveButton->setEnabled(true);
    statusBar()->showMessage(status, 6000);
}

void ClientWindow::closeEvent(QCloseEvent *event)
{
    if (m_loggedIn && m_socket->state() == QAbstractSocket::ConnectedState) {
        QJsonObject logout = ChatProtocol::packet(QStringLiteral("logout"));
        sendPacket(logout);
        m_socket->disconnectFromHost();
    }
    event->accept();
}
