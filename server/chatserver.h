#ifndef CHATSERVER_H
#define CHATSERVER_H

#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QSemaphore>
#include <QTcpServer>

class ClientWorker;
class QThread;

class ChatServer : public QObject
{
    Q_OBJECT
public:
    explicit ChatServer(QObject *parent = nullptr);
    bool start(quint16 port);
    void stop();
    bool isListening() const;
    quint16 serverPort() const;
    int onlineCount() const;

signals:
    void logMessage(const QString &message);
    void stateChanged(bool running, quint16 port);
    void onlineCountChanged(int count);
    void deliver(ClientWorker *target, const QByteArray &payload);
    void closeClient(ClientWorker *target);

private slots:
    void acceptConnection();
    void processJson(ClientWorker *worker, const QJsonObject &object);
    void removeClient(ClientWorker *worker, const QString &reason);

private:
    QByteArray encode(const QJsonObject &object) const;
    void broadcastObject(const QJsonObject &object, ClientWorker *except = nullptr);
    void sendUserList();
    void sendError(ClientWorker *worker, const QString &message);
    QString uniqueNickname(const QString &requested) const;
    void writeLog(const QString &message);

    QTcpServer m_tcpServer;
    QSemaphore m_connectionSlots;
    QHash<ClientWorker *, QThread *> m_threads;
    QHash<ClientWorker *, QString> m_users;
};

#endif
