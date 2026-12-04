#ifndef CLIENTWORKER_H
#define CLIENTWORKER_H

#include <QByteArray>
#include <QJsonObject>
#include <QObject>
#include <QTcpSocket>

class ClientWorker : public QObject
{
    Q_OBJECT
public:
    explicit ClientWorker(QTcpSocket *socket, QObject *parent = nullptr);
    QString nickname() const;
    void setNickname(const QString &nickname);

public slots:
    void initialize();
    void sendPayload(const QByteArray &payload);
    void closeConnection();

signals:
    void jsonReceived(ClientWorker *worker, const QJsonObject &object);
    void connectionClosed(ClientWorker *worker, const QString &reason);
    void workerLog(const QString &message);

private slots:
    void readAvailableData();
    void socketDisconnected();
    void socketError(QAbstractSocket::SocketError error);

private:
    QTcpSocket *m_socket;
    QByteArray m_receiveBuffer;
    QString m_nickname;
    bool m_closeReported = false;
};

#endif
