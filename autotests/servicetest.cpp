// SPDX-FileCopyrightText: 2026 SonicDE contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "service.h"
#include "client.h"

#include <QDir>
#include <QFile>
#include <QProcess>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QtConcurrentRun>

using namespace Sonic::Ipc;

class ServiceTest : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void cleanup();
    void testStartsOnDemand();
    void testConcurrentClientsStartOnce();
    void testSecondCopyExits();
    void testMissingService();
    void testServiceThatNeverListens();
    void testConnectToService();

private:
    int starts() const;
    void writeService(const QString& name, const QString& exec);

    QTemporaryDir m_root;
    QString m_startsFile;
};

void ServiceTest::initTestCase()
{
    QVERIFY(m_root.isValid());
    const QString runtime = m_root.filePath(QStringLiteral("runtime"));
    QVERIFY(QDir().mkpath(runtime));
    QVERIFY(QFile::setPermissions(runtime, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner));
    qputenv("XDG_RUNTIME_DIR", QFile::encodeName(runtime));
    qputenv("XDG_DATA_HOME", QFile::encodeName(m_root.filePath(QStringLiteral("data"))));
    qputenv("XDG_DATA_DIRS", QFile::encodeName(m_root.filePath(QStringLiteral("nodata"))));

    m_startsFile = m_root.filePath(QStringLiteral("starts"));
    writeService(QStringLiteral("fixture"), QStringLiteral("%1 fixture %2").arg(QStringLiteral(SERVICE_FIXTURE), m_startsFile));
    writeService(QStringLiteral("silent"), QStringLiteral("/bin/true"));
}

void ServiceTest::writeService(const QString& name, const QString& exec)
{
    const QString directory = m_root.filePath(QStringLiteral("data/sonic-ipc/services"));
    QVERIFY(QDir().mkpath(directory));
    QFile file(directory + QLatin1Char('/') + name + QStringLiteral(".service"));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(QStringLiteral("[Service]\nName=%1\nExec=%2\n").arg(name, exec).toUtf8());
}

int ServiceTest::starts() const
{
    QFile file(m_startsFile);
    if (!file.open(QIODevice::ReadOnly)) {
        return 0;
    }
    return int(file.readAll().count('\n'));
}

void ServiceTest::cleanup()
{
    if (Service::isRunning(QStringLiteral("fixture"))) {
        QString error;
        QVERIFY2(Client::request(Service::socketPath(QStringLiteral("fixture")), 1, "quit", 1, 2000, &error), qPrintable(error));
        QTRY_VERIFY(!Service::isRunning(QStringLiteral("fixture")));
    }
    QFile::remove(m_startsFile);
}

void ServiceTest::testStartsOnDemand()
{
    QVERIFY(!Service::isRunning(QStringLiteral("fixture")));
    QString error;
    QVERIFY2(Service::ensureRunning(QStringLiteral("fixture"), 5000, &error), qPrintable(error));
    QVERIFY(Service::isRunning(QStringLiteral("fixture")));
    QCOMPARE(starts(), 1);

    const std::optional<Frame> reply = Client::request(Service::socketPath(QStringLiteral("fixture")), 7, "hello", 1, 2000, &error);
    QVERIFY2(reply, qPrintable(error));
    QCOMPARE(reply->payload, QByteArray("hello"));
}

void ServiceTest::testConcurrentClientsStartOnce()
{
    QList<QFuture<bool>> clients;
    for (int i = 0; i < 6; ++i) {
        clients.append(QtConcurrent::run([] {
            return Service::ensureRunning(QStringLiteral("fixture"), 5000);
        }));
    }
    for (QFuture<bool>& client : clients) {
        QVERIFY(client.result());
    }
    QCOMPARE(starts(), 1);
}

void ServiceTest::testSecondCopyExits()
{
    QVERIFY(Service::ensureRunning(QStringLiteral("fixture"), 5000));
    QProcess second;
    second.start(QStringLiteral(SERVICE_FIXTURE), {QStringLiteral("fixture"), m_startsFile});
    QVERIFY(second.waitForFinished(5000));
    QCOMPARE(second.exitCode(), 1);
    QVERIFY(Service::isRunning(QStringLiteral("fixture")));
}

void ServiceTest::testMissingService()
{
    QString error;
    QVERIFY(!Service::ensureRunning(QStringLiteral("missing"), 1000, &error));
    QVERIFY2(error.contains(QLatin1String("no service file")), qPrintable(error));
}

void ServiceTest::testServiceThatNeverListens()
{
    QString error;
    QVERIFY(!Service::ensureRunning(QStringLiteral("silent"), 500, &error));
    QVERIFY2(error.contains(QLatin1String("did not start listening")), qPrintable(error));
}

void ServiceTest::testConnectToService()
{
    Client client(1);
    QSignalSpy connected(&client, &Client::connected);
    client.connectToService(QStringLiteral("fixture"));
    QVERIFY(connected.wait(5000));
    QCOMPARE(starts(), 1);
    client.disconnectFromServer();
}

QTEST_GUILESS_MAIN(ServiceTest)

#include "servicetest.moc"
