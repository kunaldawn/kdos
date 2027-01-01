/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   healthtest — the Health page's logic against a fake `kdos doctor`
 *
 * The reports are written in the shape kdos.c's doctor_record() emits:
 * {"checks": [{"section", "level", "message"}...], "warnings": N}.
 */

#include <QClipboard>
#include <QFile>
#include <QGuiApplication>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include "doctormodel.h"
#include "healthcontroller.h"

using Kdos::DoctorModel;
using Kdos::HealthController;

namespace
{
const QByteArray Report = R"({
  "checks": [
    {"section": "Kernel", "level": "ok", "message": "Landlock ABI 6"},
    {"section": "Hardware", "level": "skip", "message": "no Wi-Fi adapter — regulatory domain not checked"},
    {"section": "Session", "level": "ok", "message": "kwin_wayland running"},
    {"section": "Session", "level": "warn", "message": "plasmashell not running — no panel or launcher"},
    {"section": "Containers", "level": "warn", "message": "podman info fails — no store"}
  ],
  "warnings": 2
}
)";
}

class HealthTest : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir *dir = nullptr;

    void fixture(const QByteArray &body, int exitCode, const QByteArray &err = QByteArray())
    {
        const QString path = dir->filePath(QStringLiteral("report.json"));
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write(body);
        f.close();
        qputenv("FAKE_DOCTOR_FILE", path.toLocal8Bit());
        qputenv("FAKE_DOCTOR_EXIT", QByteArray::number(exitCode));
        if (err.isEmpty()) {
            qunsetenv("FAKE_DOCTOR_ERR");
        } else {
            qputenv("FAKE_DOCTOR_ERR", err);
        }
    }

    /* The report is what `kdos hardware --json` prints: hardware.c. */
    void hardware(const QByteArray &body)
    {
        const QString path = dir->filePath(QStringLiteral("hardware.json"));
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
        f.write(body);
        f.close();
        qputenv("FAKE_HARDWARE_FILE", path.toLocal8Bit());
    }

    void runAndWait(HealthController &c)
    {
        c.refresh();
        QTRY_VERIFY_WITH_TIMEOUT(c.ready(), 10000);
    }

    QStringList runs()
    {
        QFile f(dir->filePath(QStringLiteral("argv.log")));
        if (!f.open(QIODevice::ReadOnly)) {
            return {};
        }
        return QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    }

private Q_SLOTS:
    void init()
    {
        dir = new QTemporaryDir;
        QVERIFY(dir->isValid());
        qputenv("FAKE_DOCTOR_LOG", dir->filePath(QStringLiteral("argv.log")).toLocal8Bit());
        qunsetenv("FAKE_DOCTOR_SLEEP");
        qunsetenv("FAKE_HARDWARE_FILE");
        qunsetenv("FAKE_HARDWARE_ERR");
        qunsetenv("FAKE_HARDWARE_EXIT");
    }

    void cleanup()
    {
        delete dir;
        dir = nullptr;
    }

    void aReportWithWarningsIsAReport()
    {
        fixture(Report, 1);
        HealthController c(QStringLiteral(KDOS_FAKE_DOCTOR));
        runAndWait(c);
        QVERIFY2(c.error().isEmpty(), qPrintable(c.error()));
        QCOMPARE(c.total(), 5);
        QCOMPARE(c.warnings(), 2);
        QCOMPARE(c.passed(), 2);
        QCOMPARE(c.skipped(), 1);
        QAbstractItemModel *m = c.checks();
        QCOMPARE(m->rowCount(), 5);
        QCOMPARE(m->data(m->index(0, 0), DoctorModel::SectionRole).toString(), QStringLiteral("Kernel"));
        QCOMPARE(m->data(m->index(1, 0), DoctorModel::LevelRole).toString(), QStringLiteral("skip"));
        QCOMPARE(m->data(m->index(3, 0), DoctorModel::LevelRole).toString(), QStringLiteral("warn"));
        QCOMPARE(m->data(m->index(3, 0), DoctorModel::MessageRole).toString(), QStringLiteral("plasmashell not running — no panel or launcher"));
        QCOMPARE(runs(), (QStringList{QStringLiteral("doctor --json"), QStringLiteral("hardware --json")}));
    }

    void theDevicesFollowTheChecks()
    {
        fixture(Report, 1);
        hardware(R"({"devices":[
            {"kind":"wifi","label":"Wi-Fi","name":"Marvell 88W8897","verdict":"firmware","level":"warn","detail":"Its firmware is not installed.","port":"firmware-misc"},
            {"kind":"bluetooth","label":"Bluetooth","name":"Intel AX211","verdict":"off","level":"note","detail":"It is switched off.","port":null},
            {"kind":"camera","label":"Camera","name":"IPU6","verdict":"unchecked","level":"skip","detail":"Open the camera.","port":null},
            {"kind":"ethernet","label":"Ethernet","name":"Realtek 8168","verdict":"works","level":"ok","detail":"eth0 is there.","port":null}],
            "kernel_log":false,"network":false,"advice":"Connect a phone by its USB cable."})");
        HealthController c(QStringLiteral(KDOS_FAKE_DOCTOR));
        runAndWait(c);
        QVERIFY(c.error().isEmpty());
        QCOMPARE(c.total(), 9);
        QCOMPARE(c.warnings(), 3);
        QCOMPARE(c.passed(), 3);
        QCOMPARE(c.skipped(), 2);
        QCOMPARE(c.advice(), QStringLiteral("Connect a phone by its USB cable."));
        QAbstractItemModel *m = c.checks();
        QCOMPARE(m->data(m->index(5, 0), DoctorModel::SectionRole).toString(), QStringLiteral("Devices"));
        QCOMPARE(m->data(m->index(5, 0), DoctorModel::MessageRole).toString(), QStringLiteral("Wi-Fi: Marvell 88W8897. Its firmware is not installed."));
        QCOMPARE(m->data(m->index(6, 0), DoctorModel::LevelRole).toString(), QStringLiteral("note"));
        QVERIFY(c.text().endsWith(QStringLiteral("  [note] Bluetooth: Intel AX211. It is switched off.\n"
                                                 "  [skip] Camera: IPU6. Open the camera.\n"
                                                 "  [ ok ] Ethernet: Realtek 8168. eth0 is there.\n")));
        // A run with no devices after it leaves neither rows nor advice.
        qunsetenv("FAKE_HARDWARE_FILE");
        runAndWait(c);
        QCOMPARE(c.total(), 5);
        QVERIFY(c.advice().isEmpty());
    }

    void unreadDevicesNeverHideTheChecks()
    {
        fixture(Report, 1);
        qputenv("FAKE_HARDWARE_ERR", "kdos: unknown command 'hardware'");
        qputenv("FAKE_HARDWARE_EXIT", "1");
        HealthController c(QStringLiteral(KDOS_FAKE_DOCTOR));
        runAndWait(c);
        QVERIFY(c.error().isEmpty());
        QCOMPARE(c.total(), 6);
        QCOMPARE(c.warnings(), 2);
        QVERIFY(c.text().contains(QStringLiteral("[skip] The devices could not be read: kdos: unknown command 'hardware'")));
        qunsetenv("FAKE_HARDWARE_ERR");
        qunsetenv("FAKE_HARDWARE_EXIT");
        hardware("KDOS hardware\n");
        runAndWait(c);
        QCOMPARE(c.total(), 6);
        QCOMPARE(c.skipped(), 2);
    }

    void aCleanReport()
    {
        fixture(R"({"checks": [{"section": "Kernel", "level": "ok", "message": "Landlock ABI 6"}], "warnings": 0})", 0);
        HealthController c(QStringLiteral(KDOS_FAKE_DOCTOR));
        runAndWait(c);
        QVERIFY(c.error().isEmpty());
        QCOMPARE(c.total(), 1);
        QCOMPARE(c.warnings(), 0);
    }

    void anUnknownLevelIsShownAsAWarning()
    {
        fixture(R"({"checks": [{"section": "Boxes", "level": "fatal", "message": "the store is gone"}, {"section": "Boxes", "level": "ok", "message": ""}]})", 1);
        HealthController c(QStringLiteral(KDOS_FAKE_DOCTOR));
        runAndWait(c);
        QCOMPARE(c.total(), 1);
        QCOMPARE(c.warnings(), 1);
    }

    void aFailedDoctorIsAnErrorWithItsReason()
    {
        fixture(QByteArray(), 2, "usage: kdos doctor [--json] [--cve]");
        HealthController c(QStringLiteral(KDOS_FAKE_DOCTOR));
        runAndWait(c);
        QVERIFY(c.error().contains(QStringLiteral("exit status 2")));
        QCOMPARE(c.explanation(), QStringLiteral("usage: kdos doctor [--json] [--cve]"));
        QCOMPARE(c.total(), 0);
        QVERIFY(c.text().isEmpty());
    }

    void outputThatIsNotAReportIsAnError()
    {
        fixture("KDOS doctor\n\nKernel\n  [ ok ] Landlock ABI 6\n", 0);
        HealthController c(QStringLiteral(KDOS_FAKE_DOCTOR));
        runAndWait(c);
        QVERIFY(c.error().contains(QStringLiteral("no report")));
        QCOMPARE(c.total(), 0);
    }

    void aMissingProgramIsSaid()
    {
        HealthController c(dir->filePath(QStringLiteral("no-such-kdos")));
        runAndWait(c);
        QVERIFY(c.error().contains(QStringLiteral("could not be run")));
        QVERIFY(!c.explanation().isEmpty());
    }

    void theFilterMatchesMessagesAndSections()
    {
        fixture(Report, 1);
        HealthController c(QStringLiteral(KDOS_FAKE_DOCTOR));
        runAndWait(c);
        c.setFilter(QStringLiteral("PODMAN"));
        QCOMPARE(c.checks()->rowCount(), 1);
        c.setFilter(QStringLiteral("session"));
        QCOMPARE(c.checks()->rowCount(), 2);
        c.setFilter(QString());
        QCOMPARE(c.checks()->rowCount(), 5);
        QCOMPARE(c.total(), 5);
    }

    void theTextIsDoctorsOwn()
    {
        fixture(Report, 1);
        HealthController c(QStringLiteral(KDOS_FAKE_DOCTOR));
        runAndWait(c);
        const QString want = QStringLiteral(
            "KDOS doctor\n"
            "\nKernel\n"
            "  [ ok ] Landlock ABI 6\n"
            "\nHardware\n"
            "  [skip] no Wi-Fi adapter — regulatory domain not checked\n"
            "\nSession\n"
            "  [ ok ] kwin_wayland running\n"
            "  [warn] plasmashell not running — no panel or launcher\n"
            "\nContainers\n"
            "  [warn] podman info fails — no store\n");
        QCOMPARE(c.text(), want);
        c.copyToClipboard();
        QCOMPARE(QGuiApplication::clipboard()->text(), want);
    }

    void aRefreshWhileRunningRunsOnceMoreAfter()
    {
        fixture(Report, 1);
        qputenv("FAKE_DOCTOR_SLEEP", "0.3");
        HealthController c(QStringLiteral(KDOS_FAKE_DOCTOR));
        QSignalSpy result(&c, &HealthController::resultChanged);
        c.refresh();
        c.refresh();
        c.refresh();
        const auto doctors = [this] {
            return runs().count(QStringLiteral("doctor --json"));
        };
        QTRY_COMPARE_WITH_TIMEOUT(doctors(), 2, 10000);
        QTRY_VERIFY_WITH_TIMEOUT(c.ready(), 10000);
        QTest::qWait(500);
        QCOMPARE(doctors(), 2);
    }

    void aSavedReportIsTheLineItPrinted()
    {
        qputenv("FAKE_REPORT_OUT", "/home/someone/kdos-report-20261201-101010.txt");
        qputenv("FAKE_REPORT_ERR", "kdos report: read it before you attach it to an issue");
        qunsetenv("FAKE_REPORT_EXIT");
        HealthController c(QStringLiteral(KDOS_FAKE_DOCTOR));
        QSignalSpy changed(&c, &HealthController::reportChanged);
        c.saveReport();
        QVERIFY(c.reporting());
        // A second press while one runs starts nothing.
        c.saveReport();
        QTRY_VERIFY_WITH_TIMEOUT(!c.reporting(), 10000);
        QCOMPARE(c.reportPath(), QStringLiteral("/home/someone/kdos-report-20261201-101010.txt"));
        QVERIFY(c.reportError().isEmpty());
        QCOMPARE(runs(), QStringList{QStringLiteral("report")});
        QVERIFY(changed.size() >= 2);
    }

    void aFailedReportSaysWhy()
    {
        qunsetenv("FAKE_REPORT_OUT");
        qputenv("FAKE_REPORT_ERR", "kdos report: cannot write /home/x/r.txt: Permission denied");
        qputenv("FAKE_REPORT_EXIT", "1");
        HealthController c(QStringLiteral(KDOS_FAKE_DOCTOR));
        c.saveReport();
        QTRY_VERIFY_WITH_TIMEOUT(!c.reporting(), 10000);
        QVERIFY(c.reportPath().isEmpty());
        QCOMPARE(c.reportError(), QStringLiteral("kdos report: cannot write /home/x/r.txt: Permission denied"));
    }

    void aReportThatNamesNoPathIsAFailure()
    {
        qputenv("FAKE_REPORT_OUT", "kdos-report.txt");
        qunsetenv("FAKE_REPORT_ERR");
        qunsetenv("FAKE_REPORT_EXIT");
        HealthController c(QStringLiteral(KDOS_FAKE_DOCTOR));
        c.saveReport();
        QTRY_VERIFY_WITH_TIMEOUT(!c.reporting(), 10000);
        QVERIFY(c.reportPath().isEmpty());
        QVERIFY(c.reportError().contains(QStringLiteral("named no file")));
    }

    void aMissingProgramCannotReport()
    {
        HealthController c(dir->filePath(QStringLiteral("no-such-kdos")));
        c.saveReport();
        QTRY_VERIFY_WITH_TIMEOUT(!c.reporting(), 10000);
        QVERIFY(!c.reportError().isEmpty());
        QVERIFY(c.reportPath().isEmpty());
    }
};

QTEST_MAIN(HealthTest)

#include "healthtest.moc"
