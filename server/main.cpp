#include "chatserver.h"
#include "serverwindow.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QTextStream>
#include <memory>

static int runHeadless(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QCommandLineParser parser;
    parser.addHelpOption();
    QCommandLineOption portOption(QStringList() << QStringLiteral("p") << QStringLiteral("port"),
                                  QStringLiteral("监听端口"), QStringLiteral("port"), QStringLiteral("45454"));
    parser.addOption(portOption);
    parser.process(app);

    bool ok = false;
    const uint portValue = parser.value(portOption).toUInt(&ok);
    if (!ok || portValue == 0 || portValue > 65535)
        return 2;

    ChatServer server;
    QObject::connect(&server, &ChatServer::logMessage, [](const QString &line) {
        QTextStream stream(stdout);
        stream << line << Qt::endl;
    });
    if (!server.start(static_cast<quint16>(portValue)))
        return 3;
    return app.exec();
}

int main(int argc, char *argv[])
{
    bool headless = false;
    for (int i = 1; i < argc; ++i) {
        if (QString::fromLocal8Bit(argv[i]) == QStringLiteral("--headless")) {
            headless = true;
            for (int j = i; j + 1 < argc; ++j)
                argv[j] = argv[j + 1];
            --argc;
            break;
        }
    }
    if (headless)
        return runHeadless(argc, argv);

    QApplication app(argc, argv);
    QCommandLineParser parser;
    parser.addHelpOption();
    QCommandLineOption autoStart(QStringLiteral("auto-start"), QStringLiteral("窗口显示后自动启动"));
    QCommandLineOption portOption(QStringList() << QStringLiteral("p") << QStringLiteral("port"),
                                  QStringLiteral("监听端口"), QStringLiteral("port"), QStringLiteral("45454"));
    parser.addOption(autoStart);
    parser.addOption(portOption);
    parser.process(app);

    ServerWindow window;
    window.show();
    if (parser.isSet(autoStart))
        window.startOnPort(parser.value(portOption).toUShort());
    return app.exec();
}

