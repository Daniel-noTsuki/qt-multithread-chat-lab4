#include "serverwindow.h"
#include "chatserver.h"

#include <QApplication>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpressionValidator>
#include <QStatusBar>
#include <QVBoxLayout>

ServerWindow::ServerWindow(QWidget *parent)
    : QMainWindow(parent), m_server(new ChatServer(this))
{
    setWindowTitle(QStringLiteral("并发聊天室 · 服务器控制台"));
    resize(820, 560);

    QWidget *central = new QWidget(this);
    QVBoxLayout *root = new QVBoxLayout(central);

    QLabel *title = new QLabel(QStringLiteral("多线程聊天室服务器"), central);
    QFont titleFont = title->font();
    titleFont.setPointSize(20);
    titleFont.setBold(true);
    title->setFont(titleFont);
    title->setStyleSheet(QStringLiteral("color:#17324d; padding:6px 0;"));
    root->addWidget(title);

    QHBoxLayout *controls = new QHBoxLayout;
    controls->addWidget(new QLabel(QStringLiteral("监听端口"), central));
    m_portEdit = new QLineEdit(QStringLiteral("45454"), central);
    m_portEdit->setMaximumWidth(110);
    m_portEdit->setValidator(new QRegularExpressionValidator(QRegularExpression(QStringLiteral("[0-9]{1,5}")), m_portEdit));
    controls->addWidget(m_portEdit);
    m_toggleButton = new QPushButton(QStringLiteral("启动服务器"), central);
    controls->addWidget(m_toggleButton);
    controls->addStretch();
    m_stateLabel = new QLabel(QStringLiteral("● 已停止"), central);
    m_stateLabel->setStyleSheet(QStringLiteral("color:#9b2c2c; font-weight:600;"));
    controls->addWidget(m_stateLabel);
    m_countLabel = new QLabel(QStringLiteral("在线 0 人"), central);
    m_countLabel->setStyleSheet(QStringLiteral("background:#edf2f7; border-radius:8px; padding:6px 12px;"));
    controls->addWidget(m_countLabel);
    root->addLayout(controls);

    m_logView = new QPlainTextEdit(central);
    m_logView->setReadOnly(true);
    m_logView->setPlaceholderText(QStringLiteral("服务器运行日志将在这里显示……"));
    m_logView->setStyleSheet(QStringLiteral("QPlainTextEdit{font-family:Menlo,Consolas,monospace;font-size:12px;background:#0f1720;color:#d7e3ef;border:0;border-radius:8px;padding:8px;}"));
    root->addWidget(m_logView, 1);

    QLabel *hint = new QLabel(QStringLiteral("每个客户端连接由独立 QThread 处理；用户表和广播调度只在服务器主线程修改。"), central);
    hint->setStyleSheet(QStringLiteral("color:#52606d; padding-top:4px;"));
    root->addWidget(hint);

    setCentralWidget(central);
    statusBar()->showMessage(QStringLiteral("等待启动"));

    connect(m_toggleButton, &QPushButton::clicked, this, &ServerWindow::toggleServer);
    connect(m_server, &ChatServer::logMessage, m_logView, &QPlainTextEdit::appendPlainText);
    connect(m_server, &ChatServer::stateChanged, this, &ServerWindow::updateState);
    connect(m_server, &ChatServer::onlineCountChanged, this, [this](int count) {
        m_countLabel->setText(QStringLiteral("在线 %1 人").arg(count));
    });
}

bool ServerWindow::startOnPort(quint16 port)
{
    m_portEdit->setText(QString::number(port));
    return m_server->start(port);
}

void ServerWindow::toggleServer()
{
    if (m_server->isListening()) {
        m_server->stop();
        return;
    }

    bool ok = false;
    const uint value = m_portEdit->text().toUInt(&ok);
    if (!ok || value == 0 || value > 65535) {
        statusBar()->showMessage(QStringLiteral("端口必须在 1～65535 之间"), 3000);
        return;
    }
    if (!m_server->start(static_cast<quint16>(value)))
        statusBar()->showMessage(QStringLiteral("启动失败，请查看日志"), 3000);
}

void ServerWindow::updateState(bool running, quint16 port)
{
    m_portEdit->setEnabled(!running);
    m_toggleButton->setText(running ? QStringLiteral("停止服务器") : QStringLiteral("启动服务器"));
    m_stateLabel->setText(running ? QStringLiteral("● 运行中") : QStringLiteral("● 已停止"));
    m_stateLabel->setStyleSheet(running
        ? QStringLiteral("color:#1f7a4d; font-weight:600;")
        : QStringLiteral("color:#9b2c2c; font-weight:600;"));
    statusBar()->showMessage(running
        ? QStringLiteral("正在监听 0.0.0.0:%1").arg(port)
        : QStringLiteral("服务器已停止"));
    if (!running)
        m_countLabel->setText(QStringLiteral("在线 0 人"));
}

