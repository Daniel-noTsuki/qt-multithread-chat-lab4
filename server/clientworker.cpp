#include "clientworker.h"

#include <QJsonDocument>
#include <QJsonParseError>
#include <QThread>

ClientWorker::ClientWorker(QTcpSocket *socket, QObject *parent)
    : QObject(parent), m_socket(socket)
{
}

QString ClientWorker::nickname() const
{
    return m_nickname;
}

void ClientWorker::setNickname(const QString &nickname)
{
    m_nickname = nickname;
}

void ClientWorker::initialize()
{
    m_socket->setParent(this);

    connect(m_socket, &QTcpSocket::readyRead,
            this, &ClientWorker::readAvailableData);
    connect(m_socket, &QTcpSocket::disconnected,
            this, &ClientWorker::socketDisconnected);
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
    connect(m_socket, &QTcpSocket::errorOccurred, this, &ClientWorker::socketError);
#else
    connect(m_socket, QOverload<QAbstractSocket::SocketError>::of(&QTcpSocket::error),
            this, &ClientWorker::socketError);
#endif

    emit workerLog(QStringLiteral("连接工作线程已启动，thread=0x%1")
                       .arg(reinterpret_cast<quintptr>(QThread::currentThreadId()), 0, 16));
}

void ClientWorker::sendPayload(const QByteArray &payload)
{
    if (!m_socket || m_socket->state() != QAbstractSocket::ConnectedState)
        return;

    QByteArray frame = payload;
    if (!frame.endsWith('\n'))
        frame.append('\n');
    m_socket->write(frame);
}

void ClientWorker::closeConnection()
{
    if (!m_socket)
        return;
    m_socket->disconnectFromHost();
    if (m_socket->state() != QAbstractSocket::UnconnectedState)
        m_socket->waitForDisconnected(300);
}

void ClientWorker::readAvailableData()
{
    m_receiveBuffer.append(m_socket->readAll());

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
            QJsonObject reply;
            reply.insert(QStringLiteral("type"), QStringLiteral("error"));
            reply.insert(QStringLiteral("text"), QStringLiteral("JSON格式错误"));
            sendPayload(QJsonDocument(reply).toJson(QJsonDocument::Compact));
            emit workerLog(QStringLiteral("丢弃非法JSON：%1").arg(error.errorString()));
            continue;
        }

        emit jsonReceived(this, document.object());
    }

    if (m_receiveBuffer.size() > 64 * 1024) {
        emit workerLog(QStringLiteral("接收缓冲区超过64 KiB，主动断开"));
        closeConnection();
    }
}

void ClientWorker::socketDisconnected()
{
    if (m_closeReported)
        return;
    m_closeReported = true;
    emit connectionClosed(this, QStringLiteral("远端断开"));
}

void ClientWorker::socketError(QAbstractSocket::SocketError error)
{
    Q_UNUSED(error)
    if (!m_socket)
        return;
    emit workerLog(QStringLiteral("套接字异常：%1").arg(m_socket->errorString()));
}
