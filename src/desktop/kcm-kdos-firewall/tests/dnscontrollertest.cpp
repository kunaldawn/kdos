/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   dnscontrollertest — the Encrypted DNS page's logic against a fake daemon
 *
 * Run under dbus-run-session, like firewallcontrollertest.
 */

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusVirtualObject>
#include <QSignalSpy>
#include <QTest>

#include "dnscontroller.h"
#include "fakeservices.h"

using Kdos::DnsController;

struct Row {
    QString id;
    QString name;
    QString text;
};
Q_DECLARE_METATYPE(Row)

QDBusArgument &operator<<(QDBusArgument &a, const Row &r)
{
    a.beginStructure();
    a << r.id << r.name << r.text;
    a.endStructure();
    return a;
}

const QDBusArgument &operator>>(const QDBusArgument &a, Row &r)
{
    a.beginStructure();
    a >> r.id >> r.name >> r.text;
    a.endStructure();
    return a;
}

class FakeDns1 : public QDBusVirtualObject
{
    Q_OBJECT

public:
    using QDBusVirtualObject::QDBusVirtualObject;

    QString introspect(const QString &) const override
    {
        return QStringLiteral("<interface name=\"io.kdos.Dns1\"/>");
    }

    bool handleMessage(const QDBusMessage &m, const QDBusConnection &c) override
    {
        if (m.member() == QLatin1String("GetAll")) {
            c.send(m.createReply(QVariantMap{{QStringLiteral("Provider"), provider}, {QStringLiteral("Unavailable"), unavailable}}));
            return true;
        }
        if (m.member() == QLatin1String("ListProviders")) {
            QDBusArgument rows;
            rows.beginArray(qMetaTypeId<Row>());
            for (const QString &id : {QStringLiteral("quad9"), QStringLiteral("cloudflare")}) {
                rows << Row{id, id.toUpper(), QStringLiteral("about ") + id};
            }
            rows.endArray();
            c.send(m.createReply(QVariant::fromValue(rows)));
            return true;
        }
        if (m.member() == QLatin1String("SetProvider")) {
            asked = m.arguments().value(0).toString();
            interactive = m.arguments().value(1).toBool() && m.isInteractiveAuthorizationAllowed();
            calls++;
            if (!failure.isEmpty()) {
                c.send(m.createErrorReply(failure, QStringLiteral("the proxy did not start")));
                return true;
            }
            provider = asked;
            emitChanged(c);
            c.send(m.createReply());
            return true;
        }
        return false;
    }

    void emitChanged(const QDBusConnection &c)
    {
        QDBusMessage s = QDBusMessage::createSignal(QStringLiteral("/io/kdos/Dns1"),
                                                    QStringLiteral("org.freedesktop.DBus.Properties"),
                                                    QStringLiteral("PropertiesChanged"));
        s << QStringLiteral("io.kdos.Dns1") << QVariantMap{{QStringLiteral("Provider"), provider}} << QStringList();
        c.send(s);
    }

    QString provider;
    QString unavailable;
    QString failure;
    QString asked;
    bool interactive = false;
    int calls = 0;
};
class DnsControllerTest : public QObject
{
    Q_OBJECT

private:
    FakeBus *fakes = nullptr;
    FakeDns1 *dns = nullptr;

    void loadAndWait(DnsController &c)
    {
        c.load();
        QTRY_VERIFY(!c.loading() && (!c.available() || c.canChange() || !c.readOnlyReason().isEmpty()));
    }

private Q_SLOTS:
    void initTestCase()
    {
        qDBusRegisterMetaType<Row>();
    }

    void init()
    {
        fakes = new FakeBus;
        dns = new FakeDns1;
        QVERIFY(fakes->servePolkit());
        QVERIFY(fakes->connection.registerVirtualObject(QStringLiteral("/io/kdos/Dns1"), dns));
        QVERIFY(fakes->connection.registerService(QStringLiteral("io.kdos.Dns1")));
    }

    void cleanup()
    {
        fakes->connection.unregisterService(QStringLiteral("io.kdos.Dns1"));
        fakes->connection.unregisterObject(QStringLiteral("/io/kdos/Dns1"));
        delete fakes;
        delete dns;
    }

    void offersOffAndAutomaticBeforeTheServices()
    {
        DnsController c(QDBusConnection::sessionBus());
        loadAndWait(c);
        QVERIFY(c.available());
        QStringList ids;
        for (const QVariant &v : c.choices()) {
            ids << v.toMap().value(QStringLiteral("id")).toString();
        }
        QCOMPARE(ids, (QStringList{QString(), QStringLiteral("automatic"), QStringLiteral("quad9"), QStringLiteral("cloudflare")}));
        QCOMPARE(c.provider(), QString());
        QVERIFY(!c.isDirty());
        QVERIFY(c.representsDefaults());
        QCOMPARE(fakes->polkit.actions.value(0), QStringLiteral("io.kdos.dns.set"));
        QVERIFY(c.canChange());
    }

    void appliesTheChoiceWithAPrompt()
    {
        DnsController c(QDBusConnection::sessionBus());
        loadAndWait(c);
        c.setProvider(QStringLiteral("quad9"));
        QVERIFY(c.isDirty());
        QCOMPARE(dns->calls, 0);
        QSignalSpy done(&c, &DnsController::applied);
        c.apply();
        QVERIFY(done.wait());
        QCOMPARE(done.at(0).at(0).toBool(), true);
        QCOMPARE(dns->asked, QStringLiteral("quad9"));
        QVERIFY(dns->interactive);
        QCOMPARE(dns->calls, 1);
        QVERIFY(!c.isDirty());
        QCOMPARE(c.provider(), QStringLiteral("quad9"));
        QVERIFY(!c.representsDefaults());
    }

    void aFailedChangeShowsWhatTheMachineDoes()
    {
        dns->provider = QStringLiteral("cloudflare");
        DnsController c(QDBusConnection::sessionBus());
        loadAndWait(c);
        dns->failure = QStringLiteral("org.freedesktop.DBus.Error.Failed");
        c.setProvider(QStringLiteral("quad9"));
        QSignalSpy done(&c, &DnsController::applied);
        c.apply();
        QVERIFY(done.wait());
        QCOMPARE(done.at(0).at(0).toBool(), false);
        QCOMPARE(c.errorMessage(), QStringLiteral("the proxy did not start"));
        QCOMPARE(c.provider(), QStringLiteral("cloudflare"));
        QVERIFY(!c.isDirty());
    }

    void readOnlyWhenPolkitSaysNo()
    {
        fakes->polkit.challenge = false;
        DnsController c(QDBusConnection::sessionBus());
        loadAndWait(c);
        QVERIFY(!c.canChange());
        QVERIFY(c.readOnlyReason().contains(QStringLiteral("administrator")));
    }

    void unavailableSaysWhyUnlessItIsOn()
    {
        dns->unavailable = QStringLiteral("networkmanager");
        DnsController c(QDBusConnection::sessionBus());
        loadAndWait(c);
        QVERIFY(!c.available());
        QVERIFY(c.unavailableReason().contains(QStringLiteral("NetworkManager")));
        dns->provider = QStringLiteral("quad9");
        loadAndWait(c);
        QVERIFY(c.available());
    }

    void aChangeElsewhereKeepsAnUnappliedChoice()
    {
        DnsController c(QDBusConnection::sessionBus());
        loadAndWait(c);
        dns->provider = QStringLiteral("quad9");
        dns->emitChanged(fakes->connection);
        QTRY_COMPARE(c.provider(), QStringLiteral("quad9"));
        c.setProvider(QStringLiteral("cloudflare"));
        dns->provider = QString();
        dns->emitChanged(fakes->connection);
        QTest::qWait(300);
        QCOMPARE(c.provider(), QStringLiteral("cloudflare"));
        QVERIFY(c.isDirty());
    }

    void noDaemonIsUnavailable()
    {
        fakes->connection.unregisterService(QStringLiteral("io.kdos.Dns1"));
        DnsController c(QDBusConnection::sessionBus());
        loadAndWait(c);
        QVERIFY(!c.available());
        QVERIFY(c.unavailableReason().contains(QStringLiteral("settingsd")));
    }
};

QTEST_GUILESS_MAIN(DnsControllerTest)

#include "dnscontrollertest.moc"
