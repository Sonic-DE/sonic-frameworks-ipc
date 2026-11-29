// SPDX-FileCopyrightText: 2026 SonicDE contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "service.h"
#include "server.h"

#include <Sonic/Logging/Log>

#include <QDateTime>
#include <QDeadlineTimer>
#include <QFile>
#include <QFileInfo>
#include <QLocalSocket>
#include <QLockFile>
#include <QProcess>
#include <QStandardPaths>
#include <QThread>

namespace Sonic::Ipc {
namespace {
    QString lockPath(const QString& name, const QString& suffix)
    {
        const QString socket = Service::socketPath(name);
        return socket.isEmpty() ? QString() : QFileInfo(socket).absolutePath() + QLatin1Char('/') + name + suffix;
    }

    // The program and arguments in the [Service] group's Exec= line.
    QStringList execCommand(const QString& file)
    {
        QFile service(file);
        if (!service.open(QIODevice::ReadOnly | QIODevice::Text)) {
            return {};
        }
        bool inServiceGroup = false;
        while (!service.atEnd()) {
            const QString line = QString::fromUtf8(service.readLine()).trimmed();
            if (line.startsWith(QLatin1Char('['))) {
                inServiceGroup = line == QLatin1String("[Service]");
            } else if (inServiceGroup && line.startsWith(QLatin1String("Exec="))) {
                return QProcess::splitCommand(line.mid(5));
            }
        }
        return {};
    }
}

QString Service::socketPath(const QString& name)
{
    return Server::userSocketPath(name + QStringLiteral(".sock"));
}

QString Service::serviceFile(const QString& name)
{
    return QStandardPaths::locate(QStandardPaths::GenericDataLocation, QStringLiteral("sonic-ipc/services/%1.service").arg(name));
}

bool Service::isRunning(const QString& name)
{
    QLocalSocket socket;
    socket.connectToServer(socketPath(name));
    const bool connected = socket.waitForConnected(200);
    socket.abort();
    return connected;
}

bool Service::start(const QString& name, QString* error)
{
    const auto fail = [error](const QString& text) {
        sonicWarning() << text;
        if (error) {
            *error = text;
        }
        return false;
    };

    // Only one client starts the service; the others find it starting or running.
    QLockFile startLock(lockPath(name, QStringLiteral(".start.lock")));
    if (!startLock.tryLock(0)) {
        return true;
    }
    if (isRunning(name)) {
        return true;
    }
    // Another client started it moments ago and it isn't listening yet; Server::listenService() removes the marker.
    const QString marker = lockPath(name, QStringLiteral(".starting"));
    const QFileInfo markerInfo(marker);
    if (markerInfo.exists() && markerInfo.lastModified().secsTo(QDateTime::currentDateTime()) < 10) {
        return true;
    }
    const QString file = serviceFile(name);
    if (file.isEmpty()) {
        return fail(QStringLiteral("no service file for %1").arg(name));
    }
    QStringList command = execCommand(file);
    if (command.isEmpty()) {
        return fail(QStringLiteral("%1 has no Exec= line in its [Service] group").arg(file));
    }
    const QString program = command.takeFirst();
    if (!QProcess::startDetached(program, command)) {
        return fail(QStringLiteral("cannot start %1 for %2").arg(program, name));
    }
    QFile markerFile(marker);
    if (markerFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        markerFile.close();
    }
    sonicInfo() << "started" << program << "for" << name;
    return true;
}

bool Service::ensureRunning(const QString& name, int timeoutMs, QString* error)
{
    if (isRunning(name)) {
        return true;
    }
    if (!start(name, error)) {
        return false;
    }
    const QDeadlineTimer deadline(timeoutMs);
    while (!deadline.hasExpired()) {
        if (isRunning(name)) {
            return true;
        }
        QThread::msleep(20);
    }
    const QString text = QStringLiteral("%1 did not start listening within %2 ms").arg(name).arg(timeoutMs);
    sonicWarning() << text;
    if (error) {
        *error = text;
    }
    return false;
}
}
