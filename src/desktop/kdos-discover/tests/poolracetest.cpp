/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kdos-discover — a search asked before the AppStream pool has loaded
 *
 * Discover opened on a search (plasma-discover --search, KRunner) asks the
 * backend once, before its AppStream pool has loaded, and never asks again.
 * A catalogue of thousands of components makes the pool load after the
 * first refresh has landed, as Debian's whole archive does on the image; the
 * tools the refresh runs are scripts that print nothing, and kdos-packd's
 * socket is not there, which the first refresh must land through as well.
 *
 * A process of its own: a pool of this size, loaded beside backendtest's,
 * leaves AppStream state that crashes later cases of that suite.
 * ---------------------------------
 */

#include "KdosBackend.h"
#include "KdosResource.h"

#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QPointer>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using namespace Kdos;

using Filters = AbstractResourcesBackend::Filters;

class PoolRaceTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void initTestCase();
    void searchBeforePool();

private:
    QTemporaryDir m_dir;
};

void PoolRaceTest::initTestCase()
{
    QVERIFY(m_dir.isValid());
    const QString fixtures = QFileInfo(QFINDTESTDATA("fixtures/swcatalog/yaml/debian-trixie-main.yml")).absolutePath();
    QVERIFY(!fixtures.isEmpty());
    const QString swcatalog = QFileInfo(fixtures).absolutePath();

    QVERIFY(QDir().mkpath(m_dir.filePath(u"bin"_s)));
    for (const QString &tool : {u"kdos-appbox"_s, u"kdos-box"_s, u"kpkg"_s, u"kdos"_s, u"kdos-pack"_s, u"pkexec"_s}) {
        QFile f(m_dir.filePath(u"bin/"_s + tool));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("#!/bin/sh\nexit 0\n");
        f.close();
        QVERIFY(f.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    }

    const QString bulk = m_dir.filePath(u"bulk"_s);
    QVERIFY(QDir().mkpath(bulk + u"/yaml"_s));
    QFile y(bulk + u"/yaml/debian-bulk.yml"_s);
    QVERIFY(y.open(QIODevice::WriteOnly));
    y.write("---\nFile: DEP-11\nVersion: '1.0'\nOrigin: debian-bulk\n");
    for (int i = 0; i < 20000; ++i)
        y.write(QStringLiteral("---\nType: desktop-application\nID: org.example.Filler%1\nPackage: filler%1\n"
                               "Name:\n  C: Filler %1\nSummary:\n  C: Stands in for the archive\n")
                    .arg(i)
                    .toUtf8());
    y.close();

    {
        QFile mounts(m_dir.filePath(u"mounts"_s));
        QVERIFY(mounts.open(QIODevice::WriteOnly));
        mounts.write("/dev/vda2 / ext4 rw,relatime 0 0\nproc /proc proc rw 0 0\n");
    }
    qputenv("PATH", (m_dir.filePath(u"bin"_s) + u':' + qEnvironmentVariable("PATH")).toUtf8());
    qputenv("KDOS_SWCATALOG", (swcatalog + u':' + bulk).toUtf8());
    qputenv("KDOS_CATALOGUE", m_dir.filePath(u"catalogue"_s).toUtf8());
    qputenv("KDOS_PACKD_SOCKET", m_dir.filePath(u"packd.sock"_s).toUtf8());
    qputenv("KDOS_PACK_MEDIUM", m_dir.filePath(u"medium"_s).toUtf8());
    qputenv("KDOS_PACK_STORE", m_dir.filePath(u"store"_s).toUtf8());
    qputenv("KDOS_APPS_PENDING", m_dir.filePath(u"apps-pending"_s).toUtf8());
    qputenv("KDOS_BINHOST_CACHE", m_dir.filePath(u"binhost"_s).toUtf8());
    qputenv("KDOS_DEBIAN_EXCLUDE", m_dir.filePath(u"debian-exclude"_s).toUtf8());
    qputenv("KDOS_GROUPS", m_dir.filePath(u"groups"_s).toUtf8());
    qputenv("KDOS_UPDATE_CONF", m_dir.filePath(u"update.conf"_s).toUtf8());
    qputenv("KDOS_MOUNTS", m_dir.filePath(u"mounts"_s).toUtf8());
    qputenv("HOME", m_dir.filePath(u"home"_s).toUtf8());
    qputenv("XDG_CACHE_HOME", m_dir.filePath(u"home/.cache"_s).toUtf8());
    qputenv("XDG_DATA_HOME", m_dir.filePath(u"home/.local/share"_s).toUtf8());
}

void PoolRaceTest::searchBeforePool()
{
    auto *backend = new KdosBackend(this);
    backend->setName(u"kdos-backend"_s);
    QVERIFY(backend->isValid());
    Filters f;
    f.search = u"swell"_s;
    QPointer<ResultsStream> st = backend->search(f);
    QStringList got;
    connect(st, &ResultsStream::resourcesFound, this, [&got](const QVector<StreamResult> &found) {
        for (const StreamResult &r : found)
            got << qobject_cast<KdosResource *>(r.resource)->key();
    });
    QTRY_VERIFY_WITH_TIMEOUT(st.isNull(), 60000);
    QVERIFY2(got.contains(u"debian/swell-foop"_s), qPrintable(got.join(u' ')));
}

int main(int argc, char **argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);
    PoolRaceTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "poolracetest.moc"
