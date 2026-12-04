#include "clientwindow.h"

#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QTimer>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCommandLineParser parser;
    parser.addHelpOption();
    QCommandLineOption hostOption(QStringLiteral("host"), QStringLiteral("服务器地址"), QStringLiteral("host"), QStringLiteral("127.0.0.1"));
    QCommandLineOption portOption(QStringLiteral("port"), QStringLiteral("服务器端口"), QStringLiteral("port"), QStringLiteral("45454"));
    QCommandLineOption nameOption(QStringLiteral("name"), QStringLiteral("昵称"), QStringLiteral("name"));
    QCommandLineOption autoConnect(QStringLiteral("auto-connect"), QStringLiteral("窗口显示后自动连接"));
    parser.addOption(hostOption);
    parser.addOption(portOption);
    parser.addOption(nameOption);
    parser.addOption(autoConnect);
    parser.process(app);

    ClientWindow window;
    window.setConnectionDefaults(parser.value(hostOption), parser.value(portOption).toUShort(), parser.value(nameOption));
    window.show();
    if (parser.isSet(autoConnect))
        QTimer::singleShot(200, &window, &ClientWindow::connectNow);
    return app.exec();
}

