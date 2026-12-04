#include "chatclient.h"

#include <QJsonDocument>
#include <QJsonParseError>

ChatClient::ChatClient(QObject *parent)
    : QObject(parent)
{
    connect(&m_socket, &QTcpSocket::connected, this, &ChatClient::connected);
    connect(&m_socket, &QTcpSocket::disconnected, this, &ChatClient::disconnected);
    connect(&m_socket, &QTcpSocket::readyRead, this, &ChatClient::readAvailableData);
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
    connect(&m_socket, &QTcpSocket::errorOccurred, this, &ChatClient::socketError);
#else
    connect(&m_socket, QOverload<QAbstractSocket::SocketError>::of(&QTcpSocket::error),
            this, &ChatClient::socketError);
#endif
}

void ChatClient::connectToServer(const QString &host, quint16 port, const QString &nickname)
{
    if (m_socket.state() != QAbstractSocket::UnconnectedState)
        m_socket.abort();
    m_nickname = nickname.trimmed();
    m_loggedIn = false;
    m_hadSocketError = false;
    emit stateTextChanged(QStringLiteral("正在连接 %1:%2……").arg(host).arg(port), false);
    m_socket.connectToHost(host, port);
}

void ChatClient::disconnectFromServer()
{
    if (m_socket.state() == QAbstractSocket::ConnectedState) {
        QJsonObject logout;
        logout.insert(QStringLiteral("type"), QStringLiteral("logout"));
        sendObject(logout);
        m_socket.flush();
    }
    m_socket.disconnectFromHost();
}

void ChatClient::sendMessage(const QString &text, const QString &target)
{
    QJsonObject message;
    message.insert(QStringLiteral("type"), QStringLiteral("message"));
    message.insert(QStringLiteral("text"), text);
    message.insert(QStringLiteral("target"), target);
    sendObject(message);
}

bool ChatClient::isConnected() const
{
    return m_socket.state() == QAbstractSocket::ConnectedState;
}

void ChatClient::connected()
{
    emit stateTextChanged(QStringLiteral("TCP 已连接，正在登录……"), false);
    QJsonObject login;
    login.insert(QStringLiteral("type"), QStringLiteral("login"));
    login.insert(QStringLiteral("name"), m_nickname);
    sendObject(login);
}

void ChatClient::disconnected()
{
    if (!m_hadSocketError)
        emit stateTextChanged(m_loggedIn
                                  ? QStringLiteral("已与服务器断开")
                                  : QStringLiteral("连接未建立"),
                              false);
}

void ChatClient::readAvailableData()
{
    m_receiveBuffer.append(m_socket.readAll());
    while (true) {
        const int newline = m_receiveBuffer.indexOf('\n');
        if (newline < 0)
            break;
        const QByteArray frame = m_receiveBuffer.left(newline).trimmed();
        m_receiveBuffer.remove(0, newline + 1);
        if (frame.isEmpty())
            continue;

        QJsonParseError error;
        const QJsonDocument document = QJsonDocument::fromJson(frame, &error);
        if (error.error != QJsonParseError::NoError || !document.isObject()) {
            emit clientLog(QStringLiteral("收到无法解析的数据：%1").arg(error.errorString()));
            continue;
        }
        const QJsonObject object = document.object();
        if (object.value(QStringLiteral("type")).toString() == QStringLiteral("login_ack")) {
            m_loggedIn = true;
            emit stateTextChanged(QStringLiteral("已登录：%1").arg(object.value(QStringLiteral("name")).toString()), true);
        }
        emit jsonArrived(object);
    }
}

void ChatClient::socketError(QAbstractSocket::SocketError error)
{
    m_hadSocketError = true;
    QString message;
    if (!m_loggedIn) {
        switch (error) {
        case QAbstractSocket::HostNotFoundError:
            message = QStringLiteral("找不到服务器，请检查服务器地址");
            break;
        case QAbstractSocket::SocketTimeoutError:
            message = QStringLiteral("连接超时，请检查网络和端口");
            break;
        case QAbstractSocket::ConnectionRefusedError:
        case QAbstractSocket::RemoteHostClosedError:
        default:
            message = QStringLiteral("连接被拒绝，请确认服务器已启动");
            break;
        }
    } else {
        message = error == QAbstractSocket::RemoteHostClosedError
            ? QStringLiteral("服务器已关闭，连接中断")
            : QStringLiteral("网络异常，连接中断");
    }
    emit stateTextChanged(message, false);
}

void ChatClient::sendObject(const QJsonObject &object)
{
    if (m_socket.state() != QAbstractSocket::ConnectedState)
        return;
    QByteArray frame = QJsonDocument(object).toJson(QJsonDocument::Compact);
    frame.append('\n');
    m_socket.write(frame);
}
