#include "clientwindow.h"
#include "chatclient.h"

#include <QComboBox>
#include <QDateTime>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QRegularExpressionValidator>
#include <QSplitter>
#include <QStatusBar>
#include <QTextBrowser>
#include <QVBoxLayout>

ClientWindow::ClientWindow(QWidget *parent)
    : QMainWindow(parent), m_client(new ChatClient(this))
{
    setWindowTitle(QStringLiteral("并发聊天室 · 客户端"));
    resize(760, 560);

    QWidget *central = new QWidget(this);
    QVBoxLayout *root = new QVBoxLayout(central);

    QLabel *title = new QLabel(QStringLiteral("并发聊天室"), central);
    QFont titleFont = title->font();
    titleFont.setPointSize(20);
    titleFont.setBold(true);
    title->setFont(titleFont);
    title->setStyleSheet(QStringLiteral("color:#17324d; padding:6px 0;"));
    root->addWidget(title);

    QHBoxLayout *connectRow = new QHBoxLayout;
    m_hostEdit = new QLineEdit(QStringLiteral("127.0.0.1"), central);
    m_hostEdit->setPlaceholderText(QStringLiteral("服务器地址"));
    m_portEdit = new QLineEdit(QStringLiteral("45454"), central);
    m_portEdit->setMaximumWidth(90);
    m_portEdit->setValidator(new QRegularExpressionValidator(QRegularExpression(QStringLiteral("[0-9]{1,5}")), m_portEdit));
    m_nameEdit = new QLineEdit(central);
    m_nameEdit->setPlaceholderText(QStringLiteral("昵称"));
    m_connectButton = new QPushButton(QStringLiteral("连接"), central);
    connectRow->addWidget(new QLabel(QStringLiteral("服务器"), central));
    connectRow->addWidget(m_hostEdit, 2);
    connectRow->addWidget(m_portEdit);
    connectRow->addWidget(new QLabel(QStringLiteral("昵称"), central));
    connectRow->addWidget(m_nameEdit, 1);
    connectRow->addWidget(m_connectButton);
    root->addLayout(connectRow);

    QSplitter *splitter = new QSplitter(Qt::Horizontal, central);
    m_chatView = new QTextBrowser(splitter);
    m_chatView->setOpenExternalLinks(false);
    m_chatView->setStyleSheet(QStringLiteral("QTextBrowser{background:#f8fafc;border:1px solid #d9e2ec;border-radius:8px;padding:8px;}"));
    QWidget *onlinePanel = new QWidget(splitter);
    QVBoxLayout *onlineLayout = new QVBoxLayout(onlinePanel);
    QLabel *onlineTitle = new QLabel(QStringLiteral("在线成员"), onlinePanel);
    QFont onlineFont = onlineTitle->font();
    onlineFont.setBold(true);
    onlineTitle->setFont(onlineFont);
    m_userList = new QListWidget(onlinePanel);
    m_userList->setStyleSheet(QStringLiteral("QListWidget{border:1px solid #d9e2ec;border-radius:8px;background:white;}"));
    onlineLayout->addWidget(onlineTitle);
    onlineLayout->addWidget(m_userList);
    splitter->addWidget(m_chatView);
    splitter->addWidget(onlinePanel);
    splitter->setStretchFactor(0, 4);
    splitter->setStretchFactor(1, 1);
    root->addWidget(splitter, 1);

    QHBoxLayout *sendRow = new QHBoxLayout;
    m_targetBox = new QComboBox(central);
    m_targetBox->addItem(QStringLiteral("所有人"));
    m_targetBox->setMinimumWidth(110);
    m_messageEdit = new QLineEdit(central);
    m_messageEdit->setPlaceholderText(QStringLiteral("输入消息，按 Enter 发送"));
    m_sendButton = new QPushButton(QStringLiteral("发送"), central);
    m_sendButton->setEnabled(false);
    sendRow->addWidget(m_targetBox);
    sendRow->addWidget(m_messageEdit, 1);
    sendRow->addWidget(m_sendButton);
    root->addLayout(sendRow);

    m_stateLabel = new QLabel(QStringLiteral("● 未连接"), central);
    m_stateLabel->setStyleSheet(QStringLiteral("color:#9b2c2c; padding:4px 0;"));
    root->addWidget(m_stateLabel);

    setCentralWidget(central);
    statusBar()->showMessage(QStringLiteral("请填写昵称后连接"));

    connect(m_connectButton, &QPushButton::clicked, this, &ClientWindow::toggleConnection);
    connect(m_sendButton, &QPushButton::clicked, this, &ClientWindow::sendCurrentMessage);
    connect(m_messageEdit, &QLineEdit::returnPressed, this, &ClientWindow::sendCurrentMessage);
    connect(m_client, &ChatClient::jsonArrived, this, &ClientWindow::handleJson);
    connect(m_client, &ChatClient::stateTextChanged, this, &ClientWindow::updateConnectionState);
    connect(m_client, &ChatClient::clientLog, this, &ClientWindow::appendNotice);
}

void ClientWindow::setConnectionDefaults(const QString &host, quint16 port, const QString &nickname)
{
    m_hostEdit->setText(host);
    m_portEdit->setText(QString::number(port));
    m_nameEdit->setText(nickname);
    if (!nickname.isEmpty())
        setWindowTitle(QStringLiteral("并发聊天室 · %1").arg(nickname));
}

void ClientWindow::connectNow()
{
    if (!m_client->isConnected())
        toggleConnection();
}

void ClientWindow::toggleConnection()
{
    if (m_client->isConnected()) {
        m_client->disconnectFromServer();
        return;
    }

    const QString host = m_hostEdit->text().trimmed();
    const QString nickname = m_nameEdit->text().trimmed();
    bool ok = false;
    const uint port = m_portEdit->text().toUInt(&ok);
    if (host.isEmpty() || nickname.isEmpty() || !ok || port == 0 || port > 65535) {
        statusBar()->showMessage(QStringLiteral("请填写有效的地址、端口和昵称"), 3000);
        return;
    }
    m_client->connectToServer(host, static_cast<quint16>(port), nickname);
}

void ClientWindow::sendCurrentMessage()
{
    const QString text = m_messageEdit->text().trimmed();
    if (!m_client->isConnected() || text.isEmpty())
        return;
    m_client->sendMessage(text, m_targetBox->currentText());
    m_messageEdit->clear();
    m_messageEdit->setFocus();
}

void ClientWindow::handleJson(const QJsonObject &object)
{
    const QString type = object.value(QStringLiteral("type")).toString();
    if (type == QStringLiteral("message")) {
        appendMessage(object.value(QStringLiteral("sender")).toString(),
                      object.value(QStringLiteral("text")).toString(),
                      object.value(QStringLiteral("time")).toString(),
                      object.value(QStringLiteral("private")).toBool());
    } else if (type == QStringLiteral("system")) {
        appendNotice(object.value(QStringLiteral("text")).toString());
    } else if (type == QStringLiteral("error")) {
        appendNotice(QStringLiteral("错误：%1").arg(object.value(QStringLiteral("text")).toString()));
    } else if (type == QStringLiteral("userlist")) {
        const QString selected = m_targetBox->currentText();
        m_userList->clear();
        m_targetBox->clear();
        m_targetBox->addItem(QStringLiteral("所有人"));
        const QJsonArray users = object.value(QStringLiteral("users")).toArray();
        for (const QJsonValue &value : users) {
            const QString name = value.toString();
            m_userList->addItem(name);
            m_targetBox->addItem(name);
        }
        const int index = m_targetBox->findText(selected);
        m_targetBox->setCurrentIndex(index >= 0 ? index : 0);
        statusBar()->showMessage(QStringLiteral("在线人数：%1").arg(users.size()));
    }
}

void ClientWindow::updateConnectionState(const QString &text, bool connected)
{
    m_stateLabel->setText(QStringLiteral("● %1").arg(text));
    m_stateLabel->setStyleSheet(connected
        ? QStringLiteral("color:#1f7a4d; padding:4px 0;")
        : QStringLiteral("color:#9b2c2c; padding:4px 0;"));
    m_sendButton->setEnabled(connected);
    m_hostEdit->setEnabled(!connected);
    m_portEdit->setEnabled(!connected);
    m_nameEdit->setEnabled(!connected);
    m_connectButton->setText(connected ? QStringLiteral("断开") : QStringLiteral("连接"));
    if (!connected) {
        m_userList->clear();
        m_targetBox->clear();
        m_targetBox->addItem(QStringLiteral("所有人"));
    }
}

void ClientWindow::appendNotice(const QString &text)
{
    m_chatView->append(QStringLiteral("<p style='color:#637381;text-align:center;'>—— %1 ——</p>")
                           .arg(htmlEscaped(text)));
}

void ClientWindow::appendMessage(const QString &sender, const QString &text, const QString &time, bool isPrivate)
{
    const QString badge = isPrivate ? QStringLiteral(" <span style='color:#7b61a8;'>[私聊]</span>") : QString();
    m_chatView->append(QStringLiteral("<p><b style='color:#176b87;'>%1</b>%2 <span style='color:#8a94a0;'>%3</span><br>%4</p>")
                           .arg(htmlEscaped(sender), badge, htmlEscaped(time), htmlEscaped(text)));
}

QString ClientWindow::htmlEscaped(const QString &text) const
{
    return text.toHtmlEscaped().replace(QStringLiteral("\n"), QStringLiteral("<br>"));
}

