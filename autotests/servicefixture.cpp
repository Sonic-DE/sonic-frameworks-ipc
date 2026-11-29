// SPDX-FileCopyrightText: 2026 SonicDE contributors
// SPDX-License-Identifier: GPL-2.0-or-later

// A service for ServiceTest: records each start in a file, listens as a service and
// answers every frame with its own payload; frame type 1 makes it quit.

#include "connection.h"
#include "server.h"

#include <QCoreApplication>
#include <QFile>

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    const QStringList arguments = app.arguments();
    if (arguments.size() < 3) {
        return 2;
    }
    QFile starts(arguments.at(2));
    if (starts.open(QIODevice::Append)) {
        starts.write(QByteArray::number(QCoreApplication::applicationPid()) + '\n');
        starts.close();
    }

    Sonic::Ipc::Server server;
    if (!server.listenService(arguments.at(1), Sonic::Ipc::Server::Access::User, 1)) {
        return 1;
    }
    QObject::connect(&server, &Sonic::Ipc::Server::newConnection, &app, [&app](Sonic::Ipc::Connection* connection) {
        QObject::connect(connection, &Sonic::Ipc::Connection::frameReceived, &app, [&app, connection](quint32 type, const QByteArray& payload) {
            connection->sendBlocking(type, payload, 1000);
            if (type == 1) {
                app.quit();
            }
        });
    });
    return app.exec();
}
