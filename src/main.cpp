#include "core/clipboard_manager.h"
#include "core/database.h"
#include "core/settings.h"
#include "platform/global_hotkey.h"
#include "ui/app_icon.h"
#include "ui/main_window.h"

#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QDebug>
#include <QLocalServer>
#include <QLocalSocket>
#include <QMessageBox>
#include <csignal>
#include <unistd.h>

int main(int argc, char *argv[])
{
    std::signal(SIGPIPE, SIG_IGN);
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling, true);
    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps, true);

    QApplication app(argc, argv);
    app.setApplicationName("qclip");
    app.setOrganizationName("qclip");
    app.setApplicationVersion(QCLIP_VERSION);
    app.setQuitOnLastWindowClosed(false);
    app.setWindowIcon(qclip::createAppIcon(64));

    QCommandLineParser parser;
    parser.setApplicationDescription("QClip - Lightweight Clipboard Manager for Linux / UOS");
    parser.addHelpOption();
    parser.addVersionOption();
    QCommandLineOption minimizedOpt(QStringList() << "m" << "minimized", "Start minimized in system tray.");
    QCommandLineOption toggleOpt(QStringList() << "t" << "toggle", "Toggle popup window if already running.");
    parser.addOption(minimizedOpt);
    parser.addOption(toggleOpt);
    parser.process(app);

    // Single-instance IPC guard
    const QString serverName = QString("qclip_ipc_%1").arg(static_cast<qulonglong>(::getuid()));
    {
        QLocalSocket probe;
        probe.connectToServer(serverName);
        if (probe.waitForConnected(250)) {
            probe.write(parser.isSet(toggleOpt) ? "TOGGLE\n" : "SHOW\n");
            probe.flush();
            probe.waitForBytesWritten(250);
            probe.disconnectFromServer();
            return 0;
        }
    }

    QLocalServer::removeServer(serverName);
    QLocalServer ipcServer;
    if (!ipcServer.listen(serverName)) {
        qWarning() << "Failed to start single-instance IPC server:" << ipcServer.errorString();
    }

    qclip::Settings settings;
    qclip::Database db;
    if (!db.init()) {
        QMessageBox::critical(nullptr, "QClip", QStringLiteral("无法初始化本地 SQLite 数据库，请检查存储目录权限。"));
        return 1;
    }

    qclip::ClipboardManager clipboard(&db, &settings);
    qclip::GlobalHotkey hotkey;
    qclip::MainWindow window(&db, &settings, &clipboard, &hotkey);

    QObject::connect(&ipcServer, &QLocalServer::newConnection, &window, [&ipcServer, &window]() {
        while (QLocalSocket *sock = ipcServer.nextPendingConnection()) {
            QObject::connect(sock, &QLocalSocket::readyRead, &window, [sock, &window]() {
                const QByteArray msg = sock->readAll();
                if (msg.contains("TOGGLE")) {
                    window.togglePopup();
                } else if (msg.contains("SHOW")) {
                    window.showPopup();
                }
                sock->disconnectFromServer();
            });
            QObject::connect(sock, &QLocalSocket::disconnected, sock, &QObject::deleteLater);
        }
    });

    clipboard.start();

    if (!parser.isSet(minimizedOpt)) {
        window.showPopup();
    }

    return app.exec();
}
