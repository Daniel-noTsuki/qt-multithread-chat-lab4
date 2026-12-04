#ifndef CLIENTWINDOW_H
#define CLIENTWINDOW_H

#include <QMainWindow>

class ChatClient;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QTextBrowser;

class ClientWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit ClientWindow(QWidget *parent = nullptr);
    void setConnectionDefaults(const QString &host, quint16 port, const QString &nickname);
    void connectNow();

private slots:
    void toggleConnection();
    void sendCurrentMessage();
    void handleJson(const QJsonObject &object);
    void updateConnectionState(const QString &text, bool connected);

private:
    void appendNotice(const QString &text);
    void appendMessage(const QString &sender, const QString &text, const QString &time, bool isPrivate);
    QString htmlEscaped(const QString &text) const;

    ChatClient *m_client;
    QLineEdit *m_hostEdit;
    QLineEdit *m_portEdit;
    QLineEdit *m_nameEdit;
    QPushButton *m_connectButton;
    QLabel *m_stateLabel;
    QTextBrowser *m_chatView;
    QListWidget *m_userList;
    QComboBox *m_targetBox;
    QLineEdit *m_messageEdit;
    QPushButton *m_sendButton;
};

#endif

