// SPDX-FileCopyrightText: 2026 SonicDE contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "sonicipc_export.h"

#include <QString>

namespace Sonic::Ipc {

/*!
 * \class Sonic::Ipc::Service
 * \inmodule SonicIpc
 * \inheaderfile Sonic/Ipc/Service
 *
 * \brief Starts servers on demand, once per user.
 *
 * A service is a server known by name. It installs a service file,
 * \c{sonic-ipc/services/<name>.service} in a data directory, whose
 * \c{[Service]} group names the program to start in \c{Exec=}. Clients use the
 * name only: Client::connectToService() and ensureRunning() start the program
 * when nobody listens, and the program listens with Server::listenService().
 *
 * Each service runs once per user. Clients starting it at the same time start
 * it once, and a second copy of the program finds the instance lock taken and
 * does not listen.
 */
class SONICIPC_EXPORT Service {
public:
    /*!
     * The socket the service \a name listens on.
     */
    static QString socketPath(const QString& name);
    /*!
     * The service file of \a name, or an empty string when none is installed.
     */
    static QString serviceFile(const QString& name);
    /*!
     * Whether a server listens for the service \a name.
     */
    static bool isRunning(const QString& name);
    /*!
     * Starts the service \a name unless it runs or another client is starting it,
     * without waiting for it to listen. Returns false and sets \a error, when it
     * isn't null, if the service can't be started.
     */
    static bool start(const QString& name, QString* error = nullptr);
    /*!
     * Starts the service \a name if needed and waits up to \a timeoutMs until it
     * listens. Blocks the calling thread; for threads without an event loop.
     * Returns false and sets \a error, when it isn't null, on failure.
     */
    static bool ensureRunning(const QString& name, int timeoutMs, QString* error = nullptr);
};
}
