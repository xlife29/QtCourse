#include "MainWindow.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QStyle>
#include <QVBoxLayout>
#include <QWidget>
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_server(new ChatServer(this))
{
    m_logFile.setFileName(QDir::current().filePath(QStringLiteral("chat_server.log")));
    setWindowTitle(QStringLiteral("多人聊天室 · 服务器"));
    resize(900, 620);
    setMinimumSize(720, 480);

    auto *central = new QWidget(this);
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(22, 18, 22, 20);
    root->setSpacing(14);

    auto *title = new QLabel(QStringLiteral("聊天室服务器"), central);
    title->setObjectName(QStringLiteral("pageTitle"));
    auto *subtitle = new QLabel(QStringLiteral("TCP · JSON · 每个客户端由独立工作线程处理"), central);
    subtitle->setObjectName(QStringLiteral("subtitle"));
    root->addWidget(title);
    root->addWidget(subtitle);

    auto *toolbar = new QHBoxLayout;
    toolbar->setSpacing(10);
    auto *portLabel = new QLabel(QStringLiteral("监听端口"), central);
    m_port = new QSpinBox(central);
    m_port->setRange(1, 65535);
    m_port->setValue(45454);
    m_port->setFixedWidth(115);
    m_toggleButton = new QPushButton(QStringLiteral("启动服务器"), central);
    m_toggleButton->setObjectName(QStringLiteral("primaryButton"));
    m_status = new QLabel(QStringLiteral("● 已停止"), central);
    m_status->setObjectName(QStringLiteral("stoppedStatus"));
    toolbar->addWidget(portLabel);
    toolbar->addWidget(m_port);
    toolbar->addWidget(m_toggleButton);
    toolbar->addSpacing(12);
    toolbar->addWidget(m_status);
    toolbar->addStretch();
    root->addLayout(toolbar);

    auto *content = new QHBoxLayout;
    content->setSpacing(14);
    auto *clientPanel = new QWidget(central);
    clientPanel->setObjectName(QStringLiteral("panel"));
    clientPanel->setMinimumWidth(210);
    auto *clientLayout = new QVBoxLayout(clientPanel);
    clientLayout->setContentsMargins(16, 15, 16, 15);
    auto *clientHeader = new QHBoxLayout;
    auto *clientTitle = new QLabel(QStringLiteral("在线成员"), clientPanel);
    clientTitle->setObjectName(QStringLiteral("panelTitle"));
    m_clientCount = new QLabel(QStringLiteral("0 人"), clientPanel);
    m_clientCount->setObjectName(QStringLiteral("countBadge"));
    clientHeader->addWidget(clientTitle);
    clientHeader->addStretch();
    clientHeader->addWidget(m_clientCount);
    clientLayout->addLayout(clientHeader);
    m_clients = new QListWidget(clientPanel);
    m_clients->setObjectName(QStringLiteral("clientList"));
    clientLayout->addWidget(m_clients);

    auto *logPanel = new QWidget(central);
    logPanel->setObjectName(QStringLiteral("panel"));
    auto *logLayout = new QVBoxLayout(logPanel);
    logLayout->setContentsMargins(16, 15, 16, 15);
    auto *logTitle = new QLabel(QStringLiteral("服务器事件日志"), logPanel);
    logTitle->setObjectName(QStringLiteral("panelTitle"));
    logLayout->addWidget(logTitle);
    m_log = new QPlainTextEdit(logPanel);
    m_log->setReadOnly(true);
    m_log->setMaximumBlockCount(3000);
    m_log->setObjectName(QStringLiteral("logView"));
    logLayout->addWidget(m_log);

    content->addWidget(clientPanel, 1);
    content->addWidget(logPanel, 3);
    root->addLayout(content, 1);
    setCentralWidget(central);

    setStyleSheet(QStringLiteral(
        "QMainWindow, QWidget { background: #f3f7f8; color: #17343d; font-family: 'Microsoft YaHei UI', 'Segoe UI'; font-size: 10pt; }"
        "#pageTitle { font-size: 22pt; font-weight: 700; color: #123c45; }"
        "#subtitle { color: #66818a; margin-bottom: 4px; }"
        "#panel { background: #ffffff; border: 1px solid #dbe7e9; border-radius: 12px; }"
        "#panelTitle { font-size: 12pt; font-weight: 650; color: #244b54; }"
        "#countBadge { background: #e7f5f2; color: #087b68; border-radius: 10px; padding: 4px 9px; font-weight: 600; }"
        "#clientList, #logView { background: #fbfdfd; border: 1px solid #e5edef; border-radius: 8px; padding: 8px; }"
        "#logView { font-family: Consolas, 'Microsoft YaHei UI'; font-size: 9pt; }"
        "QSpinBox { background: white; border: 1px solid #c9d9dc; border-radius: 7px; padding: 7px; }"
        "QPushButton { border: 1px solid #cadbdd; background: white; border-radius: 8px; padding: 9px 17px; font-weight: 600; }"
        "QPushButton:hover { background: #edf7f6; }"
        "#primaryButton { background: #087f72; color: white; border: 0; }"
        "#primaryButton:hover { background: #066c61; }"
        "#runningStatus { color: #07836f; font-weight: 700; }"
        "#stoppedStatus { color: #819299; font-weight: 700; }"));

    connect(m_toggleButton, &QPushButton::clicked, this, &MainWindow::toggleServer);
    connect(m_server, &ChatServer::serverStateChanged,
            this, &MainWindow::updateServerState);
    connect(m_server, &ChatServer::clientsChanged,
            this, &MainWindow::updateClients);
    connect(m_server, &ChatServer::logMessage,
            this, &MainWindow::appendLog);
    updateClients(QStringList());
}

bool MainWindow::startServer(quint16 port)
{
    m_port->setValue(port);
    QString errorMessage;
    const bool started = m_server->start(port, &errorMessage);
    if (!started)
        appendLog(QStringLiteral("启动失败：%1").arg(errorMessage));
    return started;
}

bool MainWindow::setLogFilePath(const QString &path)
{
    if (m_logFile.isOpen())
        m_logFile.close();
    m_logFile.setFileName(path);
    return m_logFile.open(QIODevice::WriteOnly | QIODevice::Append);
}

void MainWindow::toggleServer()
{
    if (m_server->isListening()) {
        m_server->stop();
        return;
    }

    QString errorMessage;
    if (!m_server->start(static_cast<quint16>(m_port->value()), &errorMessage))
        appendLog(QStringLiteral("启动失败：%1").arg(errorMessage));
}

void MainWindow::updateServerState(bool running, quint16 port)
{
    if (running) {
        m_status->setText(QStringLiteral("● 运行中 · %1").arg(port));
        m_status->setObjectName(QStringLiteral("runningStatus"));
        m_toggleButton->setText(QStringLiteral("停止服务器"));
        m_port->setEnabled(false);
    } else {
        m_status->setText(QStringLiteral("● 已停止"));
        m_status->setObjectName(QStringLiteral("stoppedStatus"));
        m_toggleButton->setText(QStringLiteral("启动服务器"));
        m_port->setEnabled(true);
    }
    m_status->style()->unpolish(m_status);
    m_status->style()->polish(m_status);
}

void MainWindow::updateClients(const QStringList &userNames)
{
    m_clients->clear();
    for (const QString &name : userNames)
        m_clients->addItem(QStringLiteral("●  %1").arg(name));
    m_clientCount->setText(QStringLiteral("%1 人").arg(userNames.size()));
}

void MainWindow::appendLog(const QString &message)
{
    const QString time = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"));
    const QString line = QStringLiteral("[%1] %2").arg(time, message);
    m_log->appendPlainText(line);
    if (!m_logFile.isOpen())
        m_logFile.open(QIODevice::WriteOnly | QIODevice::Append);
    if (m_logFile.isOpen()) {
        m_logFile.write(line.toUtf8());
        m_logFile.write("\n");
        m_logFile.flush();
    }
}
