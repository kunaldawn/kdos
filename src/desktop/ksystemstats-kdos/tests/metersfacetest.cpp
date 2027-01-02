/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   metersfacetest — when the KDOS Meters strip steps out of a panel, and
 *                    how often it redraws
 *
 * The face is loaded from its source by libksysguard's own controller, with
 * the configuration the KDOS desk's layout.js gives its network meter, and
 * its compact representation is put in a horizontal panel window. The strip
 * steps out while that window is narrower than stepOutBelow grid units and
 * comes back when it is wider, read from the window each time it is
 * resized: a face that read the screen instead would answer the same for
 * every width of one panel. The setting itself is read again from the
 * applet's configuration at each resize, so a value written after the face
 * loaded, as by a desk laid out in the running session, takes effect at the
 * next one.
 *
 * The redraw rate is counted on two panel windows, each with a strip of its
 * own controller as two applets have, while a stand-in ksystemstats sends new
 * values ten times a second: each window may redraw once a tick, and both must
 * do it in the same one.
 */

#include <faces/SensorFaceController.h>
#include <systemstats/DBusInterface.h>
#include <systemstats/SensorInfo.h>

#include <KConfigGroup>
#include <KSharedConfig>

#include <QDBusConnection>
#include <QDBusMetaType>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QMetaEnum>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

#include <cmath>
#include <memory>

/* ksystemstats as the face's sensors see it: the controller resolves its
 * sensor list against allSensors(), and send() gives every subscribed sensor
 * a new value. */
class FakeStats : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.ksystemstats1")

public:
    void send()
    {
        m_value = m_value >= 90 ? 10 : m_value + 1;
        Q_EMIT newSensorData(sensorData(m_subscribed));
    }

public Q_SLOTS:
    KSysGuard::SensorInfoMap allSensors()
    {
        return sensors({QStringLiteral("test/a/load"), QStringLiteral("test/b/download"), QStringLiteral("test/b/upload")});
    }
    KSysGuard::SensorInfoMap sensors(const QStringList &ids)
    {
        KSysGuard::SensorInfoMap map;
        for (const QString &id : ids) {
            KSysGuard::SensorInfo info;
            info.name = id;
            info.variantType = QVariant::Double;
            info.unit = KSysGuard::UnitPercent;
            info.max = 100;
            map.insert(id, info);
        }
        return map;
    }
    void subscribe(const QStringList &ids)
    {
        m_subscribed += ids;
        m_subscribed.removeDuplicates();
    }
    void unsubscribe(const QStringList &)
    {
    }
    KSysGuard::SensorDataList sensorData(const QStringList &ids)
    {
        KSysGuard::SensorDataList list;
        for (const QString &id : ids) {
            list.append(KSysGuard::SensorData(id, m_value));
        }
        return list;
    }

Q_SIGNALS:
    void newSensorData(const KSysGuard::SensorDataList &data);

private:
    QStringList m_subscribed;
    double m_value = 10;
};

/* The first item under `item` whose QML type declares the property `name`. */
static QQuickItem *itemWith(QQuickItem *item, const char *name)
{
    if (item->metaObject()->indexOfProperty(name) >= 0) {
        return item;
    }
    const QList<QQuickItem *> children = item->childItems();
    for (QQuickItem *child : children) {
        if (QQuickItem *found = itemWith(child, name)) {
            return found;
        }
    }
    return nullptr;
}

class MetersFaceTest : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dir;
    QQmlEngine *m_engine = nullptr;
    KSysGuard::SensorFaceController *m_controller = nullptr;
    std::unique_ptr<QQuickWindow> m_window;
    QQuickItem *m_face = nullptr;
    FakeStats m_stats;
    int m_narrow = 0;
    int m_wide = 0;

    void resizePanel(int width)
    {
        m_window->resize(width, 44);
        QTRY_COMPARE(m_window->width(), width);
    }

    /* An applet of its own in the configuration, its face a horizontal
     * panel strip over `sensors`. */
    KSysGuard::SensorFaceController *makeStrip(const QString &id, const QByteArray &sensors, QQuickItem **face)
    {
        auto config = KSharedConfig::openConfig(m_dir.filePath(QStringLiteral("appletsrc")), KConfig::SimpleConfig);
        KConfigGroup applet = config->group(QStringLiteral("Applets")).group(id);
        applet.group(QStringLiteral("Appearance")).writeEntry("chartFace", QStringLiteral("org.kdos.meters"));
        applet.group(QStringLiteral("Sensors")).writeEntry("highPrioritySensorIds", sensors);
        auto *controller = new KSysGuard::SensorFaceController(applet, m_engine, new QQmlEngine(this));
        *face = controller->compactRepresentation();
        if (*face) {
            const QMetaObject *meta = (*face)->metaObject();
            const QMetaProperty formFactor = meta->property(meta->indexOfProperty("formFactor"));
            (*face)->setProperty("formFactor", formFactor.enumerator().keyToValue("Horizontal"));
        }
        return controller;
    }

private Q_SLOTS:
    void initTestCase()
    {
        /* On a connection of its own: a call to a service of the caller's
         * own connection never leaves the process as a message. */
        qDBusRegisterMetaType<KSysGuard::SensorInfo>();
        qDBusRegisterMetaType<KSysGuard::SensorInfoMap>();
        qDBusRegisterMetaType<KSysGuard::SensorData>();
        qDBusRegisterMetaType<KSysGuard::SensorDataList>();
        QDBusConnection bus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("fakestats"));
        QVERIFY(bus.registerObject(KSysGuard::SystemStats::ObjectPath, &m_stats, QDBusConnection::ExportAllContents));
        QVERIFY2(bus.registerService(KSysGuard::SystemStats::ServiceName), "another ksystemstats owns the name on this bus");

        QVERIFY(m_dir.isValid());
        /* The face is found the way Plasma finds an installed one: under
         * ksysguard/sensorfaces of a data directory, and in no other. */
        const QString data = m_dir.filePath(QStringLiteral("share"));
        QVERIFY(QDir().mkpath(data + QStringLiteral("/ksysguard/sensorfaces")));
        QVERIFY(QFile::link(QStringLiteral(METERS_FACE_DIR), data + QStringLiteral("/ksysguard/sensorfaces/org.kdos.meters")));
        qputenv("XDG_DATA_HOME", m_dir.filePath(QStringLiteral("home")).toUtf8());
        qputenv("XDG_DATA_DIRS", data.toUtf8());

        auto config = KSharedConfig::openConfig(m_dir.filePath(QStringLiteral("appletsrc")), KConfig::SimpleConfig);
        KConfigGroup applet = config->group(QStringLiteral("Applets")).group(QStringLiteral("1"));
        applet.group(QStringLiteral("Appearance")).writeEntry("chartFace", QStringLiteral("org.kdos.meters"));
        applet.group(QStringLiteral("org.kdos.meters")).group(QStringLiteral("General")).writeEntry("stepOutBelow", 82);

        m_engine = new QQmlEngine(this);
        m_controller = new KSysGuard::SensorFaceController(applet, m_engine, new QQmlEngine(this));
        QCOMPARE(m_controller->faceId(), QStringLiteral("org.kdos.meters"));

        /* The two widths sit a grid unit either side of the threshold, so
         * the test holds whatever font the platform gives Kirigami. */
        QQmlComponent units(m_engine);
        units.setData("import QtQuick\nimport org.kde.kirigami as Kirigami\n"
                      "QtObject { readonly property real gridUnit: Kirigami.Units.gridUnit }",
                      QUrl());
        std::unique_ptr<QObject> unitsObject(units.create());
        QVERIFY2(unitsObject, qPrintable(units.errorString()));
        const qreal gridUnit = unitsObject->property("gridUnit").toReal();
        QVERIFY(gridUnit > 0);
        const qreal threshold = gridUnit * 82;
        m_narrow = int(std::floor(threshold - gridUnit));
        m_wide = int(std::ceil(threshold + gridUnit));

        m_face = m_controller->compactRepresentation();
        QVERIFY(m_face);
        const QMetaObject *meta = m_face->metaObject();
        const QMetaProperty formFactor = meta->property(meta->indexOfProperty("formFactor"));
        QVERIFY(formFactor.isValid() && formFactor.isEnumType());
        bool ok = false;
        const int horizontal = formFactor.enumerator().keyToValue("Horizontal", &ok);
        QVERIFY(ok);
        QVERIFY(m_face->setProperty("formFactor", horizontal));
        QCOMPARE(m_face->property("horizontalFormFactor").toBool(), true);
        QCOMPARE(m_face->property("stepOutBelow").toInt(), 82);

        m_window = std::make_unique<QQuickWindow>();
        resizePanel(m_narrow);
        m_face->setParentItem(m_window->contentItem());
        m_window->show();
    }

    void stepsOutOfANarrowPanel()
    {
        resizePanel(m_narrow);
        QTRY_COMPARE(m_face->property("stepsOut").toBool(), true);
    }

    void staysInAWidePanel()
    {
        resizePanel(m_wide);
        QTRY_COMPARE(m_face->property("stepsOut").toBool(), false);
    }

    /* The same panel narrowed again, with no change of screen. */
    void stepsOutAgainWhenThePanelNarrows()
    {
        resizePanel(m_wide);
        QTRY_COMPARE(m_face->property("stepsOut").toBool(), false);
        resizePanel(m_narrow);
        QTRY_COMPARE(m_face->property("stepsOut").toBool(), true);
    }

    /* A desk laid out in the running session: the face is loaded from
     * chartFace alone and stepOutBelow reaches the applet's configuration
     * afterwards. The next resize reads it. */
    void readsASettingWrittenAfterTheFaceLoaded()
    {
        auto config = KSharedConfig::openConfig(m_dir.filePath(QStringLiteral("appletsrc")), KConfig::SimpleConfig);
        KConfigGroup applet = config->group(QStringLiteral("Applets")).group(QStringLiteral("2"));
        applet.group(QStringLiteral("Appearance")).writeEntry("chartFace", QStringLiteral("org.kdos.meters"));

        auto *controller = new KSysGuard::SensorFaceController(applet, m_engine, new QQmlEngine(this));
        QCOMPARE(controller->faceId(), QStringLiteral("org.kdos.meters"));
        QQuickItem *face = controller->compactRepresentation();
        QVERIFY(face);
        const QMetaObject *meta = face->metaObject();
        const QMetaProperty formFactor = meta->property(meta->indexOfProperty("formFactor"));
        bool ok = false;
        const int horizontal = formFactor.enumerator().keyToValue("Horizontal", &ok);
        QVERIFY(ok);
        QVERIFY(face->setProperty("formFactor", horizontal));
        QCOMPARE(face->property("stepOutBelow").toInt(), 0);

        QQuickWindow window;
        window.resize(m_wide, 44);
        face->setParentItem(window.contentItem());
        window.show();
        QTRY_COMPARE(window.width(), m_wide);
        QCOMPARE(face->property("stepsOut").toBool(), false);

        applet.group(QStringLiteral("org.kdos.meters")).group(QStringLiteral("General")).writeEntry("stepOutBelow", 82);

        window.resize(m_narrow, 44);
        QTRY_COMPARE(window.width(), m_narrow);
        QTRY_COMPARE(face->property("stepsOut").toBool(), true);
        window.resize(m_wide, 44);
        QTRY_COMPARE(window.width(), m_wide);
        QTRY_COMPARE(face->property("stepsOut").toBool(), false);

        face->setParentItem(nullptr);
    }

    void redrawsOnceATickWithEveryOtherStrip()
    {
        QQuickItem *faces[2] = {};
        KSysGuard::SensorFaceController *controllers[2] = {
            makeStrip(QStringLiteral("3"), "[\"test/a/load\"]", &faces[0]),
            makeStrip(QStringLiteral("4"), "[\"test/b/download\",\"test/b/upload\"]", &faces[1]),
        };
        QElapsedTimer clock;
        clock.start();
        QQuickWindow windows[2];
        QList<qint64> frames[2];
        QList<qint64> figures;
        QQuickItem *meters[2] = {};
        for (int i = 0; i < 2; ++i) {
            QVERIFY(faces[i]);
            windows[i].resize(600, 44);
            faces[i]->setParentItem(windows[i].contentItem());
            faces[i]->setSize(QSizeF(600, 44));
            windows[i].show();
            QTRY_VERIFY((meters[i] = itemWith(faces[i], "figure")));
            QTRY_VERIFY(!meters[i]->property("figure").toString().isEmpty());
            /* One redraw is every frame of 100 ms. A chart calls update() as
             * it is polished, which asks for one frame more with nothing in
             * it; the threaded render loop drops that frame, and the one the
             * offscreen platform runs does not. */
            connect(&windows[i], &QQuickWindow::frameSwapped, this, [&, i] {
                const qint64 now = clock.elapsed();
                if (frames[i].isEmpty() || now - frames[i].last() > 100) {
                    frames[i].append(now);
                }
            });
        }

        QTimer daemon;
        connect(&daemon, &QTimer::timeout, this, [this] {
            m_stats.send();
        });
        daemon.start(100);
        QTest::qWait(2500);
        frames[0].clear();
        frames[1].clear();
        QString last = meters[0]->property("figure").toString();
        const qint64 end = clock.elapsed() + 8000;
        while (clock.elapsed() < end) {
            QTest::qWait(20);
            const QString now = meters[0]->property("figure").toString();
            if (now != last) {
                figures.append(clock.elapsed());
                last = now;
            }
        }
        qInfo() << "frames" << frames[0] << frames[1] << "figure changes" << figures;
        for (int i = 0; i < 2; ++i) {
            QVERIFY(frames[i].size() >= 3);
            QVERIFY(frames[i].size() <= 5);
        }
        QVERIFY(figures.size() >= 3);
        QVERIFY(figures.size() <= 5);
        QCOMPARE(frames[0].size(), frames[1].size());
        for (qsizetype n = 0; n < frames[0].size(); ++n) {
            QVERIFY2(qAbs(frames[0][n] - frames[1][n]) < 100, "the two strips tick apart");
        }

        /* A sensor that does not move keeps its line moving: the next tick
         * redraws the strip with no new value. */
        daemon.stop();
        QTest::qWait(2500);
        frames[0].clear();
        QTest::qWait(4500);
        QVERIFY(frames[0].size() >= 2);

        /* The face's own limit is the period when one is set. */
        QQuickItem *list = itemWith(faces[0], "period");
        QVERIFY(list);
        QCOMPARE(list->property("period").toInt(), 2000);
        controllers[0]->setUpdateRateLimit(700);
        QCOMPARE(list->property("period").toInt(), 700);

        /* Out of a panel the face follows the daemon. */
        QQuickItem *full = controllers[1]->fullRepresentation();
        QVERIFY(full);
        QQuickItem *fullList = itemWith(full, "period");
        QVERIFY(fullList);
        QCOMPARE(fullList->property("period").toInt(), 500);

        faces[0]->setParentItem(nullptr);
        faces[1]->setParentItem(nullptr);
    }

    void cleanupTestCase()
    {
        if (m_face) {
            m_face->setParentItem(nullptr);
        }
        m_window.reset();
    }
};

QTEST_MAIN(MetersFaceTest)

#include "metersfacetest.moc"
