/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   appimagetest — the dialog's calls and the picture's limits, over a fake kdos-appbox
 */

#include "appimagefile.h"
#include "installer.h"
#include "thumbnailer.h"

#include <KIO/ThumbnailCreator>

#include <QBuffer>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;
using namespace Kdos;

namespace
{

const QString digest = QString(64, u'a');

QJsonObject answer()
{
    return {{u"path"_s, u"/x"_s},
            {u"box"_s, u"appimage.org.example.tidy"_s},
            {u"name"_s, u"Tidy"_s},
            {u"version"_s, u"2.5.1"_s},
            {u"sha256"_s, digest},
            {u"bytes"_s, 1048576},
            {u"inside"_s, true},
            {u"runtime"_s, true},
            {u"online"_s, true}};
}

QByteArray png(const QSize &size)
{
    QImage image(size, QImage::Format_ARGB32);
    image.fill(Qt::transparent);
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "PNG");
    return bytes;
}

}

class AppImageTest : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> m_dir;
    /* A name a shell would split, expand and run. */
    const QString m_file = u"/home/x/it's \"a\" $(touch y);.AppImage"_s;

    void put(const QString &name, const QByteArray &data)
    {
        QFile f(m_dir->filePath(name));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(data);
    }

    QList<QStringList> calls()
    {
        QFile f(m_dir->filePath(u"log"_s));
        QList<QStringList> out;
        if (f.open(QIODevice::ReadOnly)) {
            QStringList one;
            for (const QString &l : QString::fromUtf8(f.readAll()).split(u'\n', Qt::SkipEmptyParts)) {
                if (l == "--"_L1) {
                    out << one;
                    one.clear();
                } else {
                    one << l;
                }
            }
        }
        return out;
    }

    std::unique_ptr<Installer> opened(const QJsonObject &info)
    {
        put(u"info"_s, QJsonDocument(info).toJson(QJsonDocument::Compact));
        auto i = std::make_unique<Installer>();
        i->setFile(m_file);
        [&] {
            QTRY_VERIFY(i->state() != Installer::Reading);
        }();
        return i;
    }

private Q_SLOTS:
    void init()
    {
        m_dir = std::make_unique<QTemporaryDir>();
        QDir(m_dir->path()).mkdir(u"bin"_s);
        QVERIFY(QFile::link(QStringLiteral(FAKE_APPBOX), m_dir->filePath(u"bin/kdos-appbox"_s)));
        qputenv("FAKE_DIR", m_dir->path().toUtf8());
        const QByteArray path = m_dir->filePath(u"bin"_s).toUtf8() + ":/usr/bin:/bin";
        qputenv("PATH", path);
    }

    void answerIsChecked()
    {
        QCOMPARE(parseInfo(QJsonDocument(answer()).toJson()).error, QString());
        QCOMPARE(parseInfo("{\"error\":\"no\"}").error, u"No"_s);
        QVERIFY(!parseInfo("").error.isEmpty());
        QVERIFY(!parseInfo("[1]").error.isEmpty());
        QJsonObject bad = answer();
        bad[u"sha256"_s] = u"--home=shared"_s;
        QVERIFY(!parseInfo(QJsonDocument(bad).toJson()).error.isEmpty());
        bad = answer();
        bad[u"box"_s] = u"app.firefox"_s;
        QVERIFY(!parseInfo(QJsonDocument(bad).toJson()).error.isEmpty());
    }

    void pictureIsBounded()
    {
        QCOMPARE(decodeIcon(png({512, 256}), 128).size(), QSize(128, 64));
        QCOMPARE(decodeIcon(png({32, 32}), 128).size(), QSize(32, 32));
        QVERIFY(decodeIcon(png({5000, 2}), 128).isNull());
        QVERIFY(decodeIcon("P6 1 1 255\nabc", 128).isNull());
        QVERIFY(decodeIcon("\x89PNG\r\n\x1a\n", 128).isNull());
        QVERIFY(decodeIcon({}, 128).isNull());
        const QImage svg = decodeIcon("<svg xmlns='http://www.w3.org/2000/svg' width='90000' height='90000'><rect width='9' height='9'/></svg>", 64);
        QVERIFY(svg.width() <= 64 && svg.height() <= 64);
    }

    void refusesWithTheReason()
    {
        auto i = opened({{u"error"_s, u"the file is cut short"_s}});
        QCOMPARE(i->state(), Installer::Refused);
        QCOMPARE(i->problem(), u"The file is cut short"_s);
        i->install();
        i->tryOnce();
        QCOMPARE(i->state(), Installer::Refused);
    }

    void installsTheFileItShowed()
    {
        put(u"work"_s, "==> building kdos/appimage.org.example.tidy\n==> appimage:org.example.tidy installed\n");
        auto i = opened(answer());
        QCOMPARE(i->name(), u"Tidy"_s);
        QVERIFY(!i->useFiles());
        i->install();
        QCOMPARE(i->state(), Installer::Installing);
        QTRY_COMPARE(i->state(), Installer::Installed);
        QVERIFY(calls().contains(QStringList{u"install"_s, u"--sha256="_s + digest, u"--home=private"_s, u"appimage:"_s + m_file}));
    }

    void filesOnlyWhenAsked()
    {
        auto i = opened(answer());
        i->setUseFiles(true);
        QVERIFY(i->installArguments().contains(u"--home=shared"_s));
        /* The box that stands keeps what it was given. */
        QJsonObject old = answer();
        old[u"installed"_s] = true;
        old[u"installedVersion"_s] = u"2.4"_s;
        i = opened(old);
        i->setUseFiles(true);
        QVERIFY(i->installArguments().filter(u"--home"_s).isEmpty());
        QVERIFY(i->notes().contains(u"2.4"_s));
    }

    void failureIsTold()
    {
        put(u"why"_s, "kdos-appbox: no space left on device\n");
        auto i = opened(answer());
        i->install();
        QTRY_COMPARE(i->state(), Installer::Asking);
        QVERIFY(i->problem().contains(u"no space left on device"_s));
        QVERIFY(!i->problem().contains(u"kdos-appbox"_s));
        QCOMPARE(i->problemHtml(), i->problem());
    }

    void reasonIsNoHtml()
    {
        put(u"why"_s, "  <img src=\"http://127.0.0.1:9/x\">: did not build\n");
        auto i = opened(answer());
        QVERIFY(i->problemHtml().isEmpty());
        i->install();
        QTRY_COMPARE(i->state(), Installer::Asking);
        QVERIFY(i->problem().contains(u"<img"_s));
        QVERIFY(!i->problemHtml().contains(u"<img"_s));
        QVERIFY(i->problemHtml().contains(u"&lt;img"_s));
    }

    /* What a tried application prints is nobody's to keep, and no line of it
     * is kdos-appbox's. */
    void runningOutputIsDropped()
    {
        put(u"work"_s, "==> opening Tidy\n==> building kdos/appimage.x\n" + QByteArray(1 << 20, 'x'));
        put(u"hold"_s, {});
        auto i = opened(answer());
        QSignalSpy done(i.get(), &Installer::finished);
        i->tryOnce();
        QTRY_COMPARE(i->state(), Installer::Running);
        QTRY_VERIFY(QFile::exists(m_dir->filePath(u"printed"_s)));
        QTest::qWait(200);
        QCOMPARE(i->unread(), 0);
        QVERIFY(i->progress().isEmpty());
        QFile::remove(m_dir->filePath(u"hold"_s));
        QTRY_COMPARE(done.count(), 1);
    }

    /* A tried program that reads its input finds the end of it. */
    void inputEnds()
    {
        put(u"reads"_s, {});
        put(u"work"_s, "==> opening Tidy\n");
        auto i = opened(answer());
        QSignalSpy done(i.get(), &Installer::finished);
        i->tryOnce();
        QTRY_COMPARE(done.count(), 1);
    }

    void offlineWithoutTheRuntime()
    {
        QJsonObject off = answer();
        off[u"runtime"_s] = false;
        off[u"online"_s] = false;
        auto i = opened(off);
        QVERIFY(!i->canBuild());
        i->install();
        QCOMPARE(i->state(), Installer::Asking);
        QVERIFY(i->notes().contains(u"not online"_s));
    }

    void triesOnce()
    {
        put(u"work"_s, "==> building kdos/appimage.org.example.tidy.tw9\n==> opening Tidy\n");
        auto i = opened(answer());
        QSignalSpy done(i.get(), &Installer::finished);
        QList<Installer::State> seen;
        connect(i.get(), &Installer::changed, this, [&] {
            seen << i->state();
        });
        i->tryOnce();
        QTRY_COMPARE(done.count(), 1);
        QVERIFY(seen.contains(Installer::Running));
        QVERIFY(calls().contains(QStringList{u"throwaway"_s, u"--sha256="_s + digest, m_file}));
    }

    void thumbnail()
    {
        AppImageCreator creator(nullptr);
        const auto make = [&](const QUrl &url) {
            return creator.create(KIO::ThumbnailRequest(url, QSize(64, 64), u"application/vnd.appimage"_s, 1, 0));
        };
        QVERIFY(!make(QUrl::fromLocalFile(m_file)).isValid());
        put(u"icon"_s, png({256, 256}));
        const auto made = make(QUrl::fromLocalFile(m_file));
        QVERIFY(made.isValid());
        QCOMPARE(made.image().size(), QSize(64, 64));
        QVERIFY(calls().contains(QStringList{u"appimage"_s, u"icon"_s, m_file}));
        QVERIFY(!make(QUrl(u"sftp://h/a.AppImage"_s)).isValid());
    }
};

QTEST_MAIN(AppImageTest)

#include "appimagetest.moc"
