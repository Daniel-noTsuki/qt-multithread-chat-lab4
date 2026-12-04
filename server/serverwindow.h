#ifndef SERVERWINDOW_H
#define SERVERWINDOW_H

#include <QMainWindow>

class ChatServer;
class QLabel;
class QLineEdit;
class QPushButton;
class QPlainTextEdit;

class ServerWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit ServerWindow(QWidget *parent = nullptr);
    bool startOnPort(quint16 port);

private slots:
    void toggleServer();
    void updateState(bool running, quint16 port);

private:
    ChatServer *m_server;
    QLineEdit *m_portEdit;
    QPushButton *m_toggleButton;
    QLabel *m_stateLabel;
    QLabel *m_countLabel;
    QPlainTextEdit *m_logView;
};

#endif

