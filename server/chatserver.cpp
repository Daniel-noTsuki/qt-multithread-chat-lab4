#include "chatserver.h"
#include "clientworker.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QThread>

namespace {
const int MaxConcurrentConnections = 3;
}

ChatServer::ChatServer(QObject *parent)
    : QObject(parent),
      m_connectionSlots(MaxConcurrentConnections)
{
    connect(&m_tcpServer, &QTcpServer::newConnection,
            this, &ChatServer::acceptConnection);
}

bool ChatServer::start(quint16 port)
{
    if (m_tcpServer.isListening())
        return true;
    if (!m_tcpServer.listen(QHostAddress::AnyIPv4, port)) {
        writeLog(QStringLiteral("服务器启动失败：%1").arg(m_tcpServer.errorString()));
        return false;
    }
    writeLog(QStringLiteral("服务器已启动，监听端口 %1").arg(m_tcpServer.serverPort()));
    emit stateChanged(true, m_tcpServer.serverPort());
    return true;
}

void ChatServer::stop()
{
    if (!m_tcpServer.isListening() && m_threads.isEmpty())
        return;

    m_tcpServer.close();
    const QList<ClientWorker *> clients = m_threads.keys();
    for (ClientWorker *worker : clients)
        emit closeClient(worker);
    writeLog(QStringLiteral("服务器已停止，正在关闭 %1 个连接").arg(clients.size()));
    emit stateChanged(false, 0);
}

bool ChatServer::isListening() const
{
    return m_tcpServer.isListening();
}

quint16 ChatServer::serverPort() const
{
    return m_tcpServer.serverPort();
}

int ChatServer::onlineCount() const
{
    return m_users.size();
}

void ChatServer::acceptConnection()
{
    while (m_tcpServer.hasPendingConnections()) {
        QTcpSocket *pending = m_tcpServer.nextPendingConnection();
        const qintptr descriptor = pending->socketDescriptor();
        if (!m_connectionSlots.tryAcquire()) {
            writeLog(QStringLiteral("连接数已达上限（%1），拒绝socketDescriptor=%2")
                         .arg(MaxConcurrentConnections).arg(descriptor));
            pending->disconnectFromHost();
            pending->deleteLater();
            continue;
        }
        pending->setParent(nullptr);

        QThread *thread = new QThread(this);
        ClientWorker *worker = new ClientWorker(pending);
        pending->moveToThread(thread);
        worker->moveToThread(thread);
        m_threads.insert(worker, thread);

        connect(thread, &QThread::started, worker, &ClientWorker::initialize);
        connect(worker, &ClientWorker::jsonReceived,
                this, &ChatServer::processJson, Qt::QueuedConnection);
        connect(worker, &ClientWorker::connectionClosed,
                this, &ChatServer::removeClient, Qt::QueuedConnection);
        connect(worker, &ClientWorker::workerLog,
                this, &ChatServer::writeLog, Qt::QueuedConnection);
        connect(this, &ChatServer::deliver, worker,
                [worker](ClientWorker *target, const QByteArray &payload) {
                    if (target == worker)
                        worker->sendPayload(payload);
                }, Qt::QueuedConnection);
        connect(this, &ChatServer::closeClient, worker,
                [worker](ClientWorker *target) {
                    if (target == worker)
                        worker->closeConnection();
                }, Qt::QueuedConnection);
        connect(thread, &QThread::finished, worker, &QObject::deleteLater);
        connect(thread, &QThread::finished, this, [this, descriptor]() {
            writeLog(QStringLiteral("连接工作线程已退出，socketDescriptor=%1").arg(descriptor));
        });
        connect(thread, &QThread::finished, thread, &QObject::deleteLater);

        thread->start();
        writeLog(QStringLiteral("接受新连接，socketDescriptor=%1").arg(descriptor));
    }
}

void ChatServer::processJson(ClientWorker *worker, const QJsonObject &object)
{
    const QString type = object.value(QStringLiteral("type")).toString();

    if (type == QStringLiteral("login")) {
        if (m_users.contains(worker)) {
            sendError(worker, QStringLiteral("请勿重复登录"));
            return;
        }
        const QString requested = object.value(QStringLiteral("name")).toString().trimmed();
        if (requested.isEmpty() || requested.size() > 20) {
            sendError(worker, QStringLiteral("昵称长度应为1到20个字符"));
            return;
        }
        const QString nickname = uniqueNickname(requested);
        worker->setNickname(nickname);
        m_users.insert(worker, nickname);
        writeLog(QStringLiteral("用户加入：%1，在线人数=%2").arg(nickname).arg(m_users.size()));

        QJsonObject ack;
        ack.insert(QStringLiteral("type"), QStringLiteral("login_ack"));
        ack.insert(QStringLiteral("name"), nickname);
        emit deliver(worker, encode(ack));

        QJsonObject notice;
        notice.insert(QStringLiteral("type"), QStringLiteral("system"));
        notice.insert(QStringLiteral("text"), QStringLiteral("%1 加入聊天室").arg(nickname));
        broadcastObject(notice);
        sendUserList();
        emit onlineCountChanged(m_users.size());
        return;
    }

    if (!m_users.contains(worker)) {
        sendError(worker, QStringLiteral("请先登录"));
        return;
    }

    if (type == QStringLiteral("message")) {
        const QString text = object.value(QStringLiteral("text")).toString().trimmed();
        const QString target = object.value(QStringLiteral("target")).toString();
        if (text.isEmpty() || text.size() > 1000) {
            sendError(worker, QStringLiteral("消息长度应为1到1000个字符"));
            return;
        }

        QJsonObject message;
        message.insert(QStringLiteral("type"), QStringLiteral("message"));
        message.insert(QStringLiteral("sender"), m_users.value(worker));
        message.insert(QStringLiteral("text"), text);
        message.insert(QStringLiteral("time"), QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss")));

        if (!target.isEmpty() && target != QStringLiteral("所有人")) {
            ClientWorker *recipient = m_users.key(target, nullptr);
            if (!recipient) {
                sendError(worker, QStringLiteral("私聊对象已离线"));
                return;
            }
            message.insert(QStringLiteral("private"), true);
            message.insert(QStringLiteral("target"), target);
            emit deliver(recipient, encode(message));
            if (recipient != worker)
                emit deliver(worker, encode(message));
            writeLog(QStringLiteral("私聊：%1 -> %2，%3 字符")
                         .arg(m_users.value(worker), target).arg(text.size()));
        } else {
            message.insert(QStringLiteral("private"), false);
            broadcastObject(message);
            writeLog(QStringLiteral("广播：%1，%2 字符，接收者=%3")
                         .arg(m_users.value(worker)).arg(text.size()).arg(m_users.size()));
        }
        return;
    }

    if (type == QStringLiteral("logout")) {
        emit closeClient(worker);
        return;
    }

    sendError(worker, QStringLiteral("未知消息类型：%1").arg(type));
}

void ChatServer::removeClient(ClientWorker *worker, const QString &reason)
{
    if (!m_threads.contains(worker))
        return;

    const QString nickname = m_users.take(worker);
    QThread *thread = m_threads.take(worker);
    disconnect(this, nullptr, worker, nullptr);
    m_connectionSlots.release();
    thread->quit();

    if (!nickname.isEmpty()) {
        writeLog(QStringLiteral("用户离开：%1（%2），在线人数=%3")
                     .arg(nickname, reason).arg(m_users.size()));
        QJsonObject notice;
        notice.insert(QStringLiteral("type"), QStringLiteral("system"));
        notice.insert(QStringLiteral("text"), QStringLiteral("%1 离开聊天室").arg(nickname));
        broadcastObject(notice);
        sendUserList();
        emit onlineCountChanged(m_users.size());
    } else {
        writeLog(QStringLiteral("未登录连接关闭：%1").arg(reason));
    }
}

QByteArray ChatServer::encode(const QJsonObject &object) const
{
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}

void ChatServer::broadcastObject(const QJsonObject &object, ClientWorker *except)
{
    const QByteArray payload = encode(object);
    for (ClientWorker *worker : m_users.keys()) {
        if (worker != except)
            emit deliver(worker, payload);
    }
}

void ChatServer::sendUserList()
{
    QStringList names = m_users.values();
    names.sort(Qt::CaseInsensitive);
    QJsonArray array;
    for (const QString &name : names)
        array.append(name);

    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("userlist"));
    object.insert(QStringLiteral("users"), array);
    broadcastObject(object);
}

void ChatServer::sendError(ClientWorker *worker, const QString &message)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("error"));
    object.insert(QStringLiteral("text"), message);
    emit deliver(worker, encode(object));
}

QString ChatServer::uniqueNickname(const QString &requested) const
{
    if (!m_users.values().contains(requested))
        return requested;
    int suffix = 2;
    QString candidate;
    do {
        candidate = QStringLiteral("%1_%2").arg(requested).arg(suffix++);
    } while (m_users.values().contains(candidate));
    return candidate;
}

void ChatServer::writeLog(const QString &message)
{
    const QString line = QStringLiteral("[%1] %2")
                             .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz")), message);
    emit logMessage(line);
}
