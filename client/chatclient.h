#ifndef CHATCLIENT_H
#define CHATCLIENT_H

#include <QAbstractSocket>
#include <QByteArray>
#include <QJsonObject>
#include <QObject>
#include <QTcpSocket>

class ChatClient : public QObject
{
    Q_OBJECT
public:
    explicit ChatClient(QObject *parent = nullptr);
    void connectToServer(const QString &host, quint16 port, const QString &nickname);
    void disconnectFromServer();
    void sendMessage(const QString &text, const QString &target);
    bool isConnected() const;

signals:
    void stateTextChanged(const QString &text, bool connected);
    void jsonArrived(const QJsonObject &object);
    void clientLog(const QString &text);

private slots:
    void connected();
    void disconnected();
    void readAvailableData();
    void socketError(QAbstractSocket::SocketError error);

private:
    void sendObject(const QJsonObject &object);
    QTcpSocket m_socket;
    QByteArray m_receiveBuffer;
    QString m_nickname;
    bool m_loggedIn = false;
    bool m_hadSocketError = false;
};

#endif
