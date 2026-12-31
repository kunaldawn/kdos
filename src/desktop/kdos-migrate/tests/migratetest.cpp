/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   migratetest — a synthetic Windows volume, brought across
 */

#include "advisor.h"
#include "browsers.h"
#include "copier.h"
#include "migrator.h"
#include "programs.h"
#include "volumes.h"
#include "windowstree.h"

#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QJsonDocument>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <fcntl.h>
#include <sys/stat.h>
#include <csignal>
#include <unistd.h>

using namespace Qt::StringLiterals;
using namespace Kdos;

namespace
{

void put(const QString &path, const QByteArray &data)
{
    QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
    QFile f(path);
    QVERIFY2(f.open(QIODevice::WriteOnly), qPrintable(path));
    f.write(data);
}

QByteArray get(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("<absent>");
}

/* Every path under `dir` with its bytes and time, so that any change to the
 * volume shows. */
QByteArray fingerprint(const QString &dir)
{
    QStringList lines;
    QDirIterator it(dir, QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QFileInfo i = it.nextFileInfo();
        lines << i.filePath() + u' ' + i.lastModified().toString(Qt::ISODateWithMs) + u' ' + (i.isFile() ? QString::fromLatin1(get(i.filePath()).toHex()) : QString());
    }
    lines.sort();
    return QCryptographicHash::hash(lines.join(u'\n').toUtf8(), QCryptographicHash::Sha256).toHex();
}

const QByteArray chromeJson = "{\"roots\":{\"bookmark_bar\":{\"type\":\"folder\",\"name\":\"Bookmarks bar\",\"children\":["
" {\"type\":\"url\",\"name\":\"A <b> & \\\"c\\\"\",\"url\":\"https://a.example/?x=1&y=2\",\"date_added\":\"13350000000000000\"},"
" {\"type\":\"folder\",\"name\":\"In\",\"children\":[{\"type\":\"url\",\"name\":\"\",\"url\":\"http://b.example/\"}]},"
" {\"type\":\"url\",\"name\":\"Settings\",\"url\":\"chrome://settings/\"},"
" {\"type\":\"url\",\"name\":\"js\",\"url\":\"javascript:alert(1)\"}]},"
" \"other\":{\"type\":\"folder\",\"name\":\"Other\",\"children\":[]}},\"version\":1}";

}

class MigrateTest : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> m_tmp;
    QString vol;
    QString home;

private Q_SLOTS:
    void init()
    {
        m_tmp = std::make_unique<QTemporaryDir>();
        vol = m_tmp->filePath(u"vol"_s);
        home = m_tmp->filePath(u"home"_s);
        const QString anna = vol + "/Users/Anna"_L1;
        put(anna + "/Documents/letter.docx"_L1, "the letter");
        put(anna + "/Documents/desktop.ini"_L1, "[.ShellClassInfo]");
        put(anna + "/Documents/Work/plan.txt"_L1, "plan");
        put(anna + "/OneDrive - Acme/Documents/letter.docx"_L1, "a newer letter");
        put(anna + "/OneDrive - Acme/Documents/online.xlsx"_L1, QByteArray(100, '\0'));
        put(anna + "/pictures/summer.jpg"_L1, "jpg");
        put(anna + "/Downloads/setup.exe"_L1, "MZ");
        put(anna + "/Music/desktop.ini"_L1, "x");
        QVERIFY(QFile::link(anna, anna + "/Documents/My Documents"_L1));
        put(anna + "/AppData/Local/Google/Chrome/User Data/Default/Bookmarks"_L1, chromeJson);
        put(anna + "/AppData/Local/Microsoft/Edge/User Data/Default/Bookmarks"_L1, chromeJson);
        const QString ff = anna + "/AppData/Roaming/Mozilla/Firefox"_L1;
        put(ff + "/profiles.ini"_L1,
            "[Install308046B0AF4A39CB]\r\nDefault=Profiles/live.default-release\r\nLocked=1\r\n\r\n"
            "[Profile1]\r\nName=default\r\nIsRelative=1\r\nPath=Profiles/old.default\r\nDefault=1\r\n");
        put(ff + "/Profiles/old.default/places.sqlite"_L1, "old");
        put(ff + "/Profiles/live.default-release/places.sqlite"_L1, "live places");
        put(ff + "/Profiles/live.default-release/logins.json"_L1, "{}");
        put(ff + "/Profiles/live.default-release/key4.db"_L1, "key");
        put(ff + "/Profiles/live.default-release/prefs.js"_L1, "C:\\Users");
        put(vol + "/Users/Default/Documents/x.txt"_L1, "x");
        put(vol + "/Users/Public/Documents/shared.txt"_L1, "shared");
        put(vol + "/ProgramData/Microsoft/Wlansvc/Profiles/Interfaces/{G}/{P}.xml"_L1,
            "<?xml version=\"1.0\"?><WLANProfile xmlns=\"http://www.microsoft.com/networking/WLAN/profile/v1\"><name>Other</name>"
            "<SSIDConfig><SSID><hex>41</hex><name>Caf\xc3\xa9 &amp; Bar</name></SSID></SSIDConfig></WLANProfile>");
        put(vol + "/hiberfil.sys"_L1, "HIBR....");
        QVERIFY(QDir().mkpath(home));
        qputenv("FAKE_VOLUME", QFile::encodeName(vol));
        qputenv("FAKE_KEY", "235818-357951-253979-013365-241120-245575-342914-591910");
        qputenv("FAKE_LOG", QFile::encodeName(m_tmp->filePath(u"log"_s)));
    }

    void volumesFromUdev()
    {
        const QString sys = m_tmp->filePath(u"sys"_s);
        const auto dev = [&](const char *name, const char *type, const char *part, int sectors, const char *more) -> QByteArray {
            put(sys + u'/' + QString::fromLatin1(name) + "/size"_L1, QByteArray::number(sectors) + '\n');
            return QByteArray("P: /devices/x/") + name + "\nN: " + name + "\nE: DEVNAME=/dev/" + name + "\nE: SUBSYSTEM=block\nE: ID_FS_TYPE=" + type
                + "\nE: ID_PART_ENTRY_TYPE=" + part + "\n" + more + "\n";
        };
        const char *data = "ebd0a0a2-b9e5-4433-87c0-68b6b72699c7";
        const QByteArray db = "P: /devices/pci\nE: SUBSYSTEM=pci\nE: ID_FS_TYPE=ntfs\n\n" + dev("sda1", "vfat", data, 100, "")
            + dev("sda2", "ntfs", data, 200, "E: ID_FS_LABEL_ENC=My\\x20Caf\\xc3\\xa9\n") + dev("sda3", "BitLocker", data, 300, "E: ID_MODEL_ENC=Fast\\x20Disk\\x20\\x20\n")
            + dev("sda4", "ntfs", "DE94BBA4-06D1-4D40-A16A-BFD50179D6AC", 900, "") + dev("sda5", "ntfs", data, 900, "E: ID_FS_LABEL_ENC=Recovery\n")
            + dev("sda6", "BitLocker", data, 400, "") + dev("dm-0", "ntfs", "", 390, "E: DM_NAME=bitlk-1\n");
        QVERIFY(QDir().mkpath(sys + "/sda6/holders/dm-0"_L1));
        /* What a closing helper still has is not a second Windows; an image
         * somebody attached is a volume like any other. */
        const QByteArray ours = dev("dm-1", "ntfs", "", 950, "E: DM_NAME=kdos-migrate-77\n") + dev("loop0", "ntfs", "", 950, "");
        put(sys + "/loop0/loop/backing_file"_L1, "/dev/sda3\n");
        QVERIFY(parseVolumes(ours, QByteArray(), sys).isEmpty());
        put(sys + "/loop0/loop/backing_file"_L1, "/home/k/windows.img\n");
        QCOMPARE(parseVolumes(ours, QByteArray(), sys).size(), 1);
        const auto v = parseVolumes(db, "/dev/sda2 /run/media/k/My\\040Files ntfs3 ro 0 0\n/dev/mapper/bitlk-1 /mnt ntfs3 ro 0 0\n", sys);
        QCOMPARE(v.size(), 3);
        QCOMPARE(v[0].device, u"dm-0"_s);
        QCOMPARE(v[0].mountPoint, u"/mnt"_s);
        QCOMPARE(v[1].device, u"sda3"_s);
        QVERIFY(v[1].bitlocker);
        QVERIFY(v[1].mountPoint.isEmpty());
        QCOMPARE(v[1].size, 300 * 512);
        QCOMPARE(v[1].model, u"Fast Disk"_s);
        QCOMPARE(v[2].label, u"My Caf\u00e9"_s);
        QCOMPARE(v[2].mountPoint, u"/run/media/k/My Files"_s);
        QVERIFY(parseVolumes("\n\nnot a database", QByteArray(), sys).isEmpty());
    }

    void recoveryKeyForms()
    {
        const QString want = u"235818-357951-253979-013365-241120-245575-342914-591910"_s;
        QCOMPARE(bitlockerKey(u"235818357951253979013365241120245575342914591910"_s), want);
        QCOMPARE(bitlockerKey(u" 235818 357951 253979 013365 241120\u2013245575 342914 591910\n"_s), want);
        QCOMPARE(bitlockerKey(u"my pass-word 1"_s), u"my pass-word 1"_s);
    }

    void treeOfAWindowsVolume()
    {
        const WinTree t = readTree(vol);
        QCOMPARE(t.users.size(), 2);
        QCOMPARE(t.users[0].name, u"Anna"_s);
        QCOMPARE(t.users[1].name, u"Public"_s);
        const WinUser &u = t.users[0];
        QStringList ids;
        for (const WinFolder &f : u.folders) {
            ids << f.id;
        }
        /* Music holds nothing but Windows' own file; pictures is found in
         * its own case. */
        QCOMPARE(ids, (QStringList{u"documents"_s, u"pictures"_s, u"downloads"_s}));
        QCOMPARE(u.folders[0].sources.size(), 2);
        QCOMPARE(u.browsers.size(), 2);
        QVERIFY(u.firefoxProfile.endsWith("live.default-release"_L1));
        QCOMPARE(t.networks, QStringList{u"Caf\u00e9 & Bar"_s});
        QVERIFY(t.hibernated);
        QVERIFY(readTree(home).users.isEmpty());
    }

    void bookmarksBecomeHtml()
    {
        int n = 0;
        const QByteArray h = chromiumBookmarksHtml(chromeJson, u"Google Chrome"_s, &n);
        QCOMPARE(n, 2);
        QVERIFY(h.startsWith("<!DOCTYPE NETSCAPE-Bookmark-file-1>"));
        QVERIFY(h.contains("HREF=\"https://a.example/?x=1&amp;y=2\" ADD_DATE=\"1705526400\">A &lt;b&gt; &amp; &quot;c&quot;</A>"));
        QVERIFY(h.contains(">http://b.example/</A>"));
        QVERIFY(!h.contains("chrome://"));
        QVERIFY(!h.contains("javascript:"));
        QVERIFY(chromiumBookmarksHtml("{", QString(), &n).isEmpty());
        QCOMPARE(n, 0);
    }

    void copyKeepsWhatIsThere()
    {
        const QByteArray before = fingerprint(vol);
        put(home + "/Documents/letter.docx"_L1, "mine, not Anna's");
        const QByteArray to = QFile::encodeName(home + "/Documents"_L1);
        const QByteArray one = QFile::encodeName(vol + "/Users/Anna/Documents"_L1);
        const QByteArray two = QFile::encodeName(vol + "/Users/Anna/OneDrive - Acme/Documents"_L1);
        Copier c;
        c.setAttributeReader([](const QByteArray &p) -> quint32 {
            return p.endsWith("online.xlsx") ? 0x401620 : p.endsWith("plan.txt") ? 0x20 : 0;
        });
        const CopyTotals t = c.totals({{one, to}, {two, to}});
        QCOMPARE(t.files, 3);
        CopyReport r = c.run({{one, to}, {two, to}});
        QCOMPARE(r.copied, 3);
        QCOMPARE(r.renamed, 2);
        QCOMPARE(r.online.size(), 1);
        QVERIFY2(r.failed.isEmpty(), qPrintable(r.failed.join(u';')));
        QVERIFY(!r.complete());
        QCOMPARE(get(home + "/Documents/letter.docx"_L1), "mine, not Anna's");
        QCOMPARE(get(home + "/Documents/letter (from Windows).docx"_L1), "the letter");
        QCOMPARE(get(home + "/Documents/letter (from Windows 2).docx"_L1), "a newer letter");
        QCOMPARE(get(home + "/Documents/Work/plan.txt"_L1), "plan");
        QVERIFY(!QFileInfo::exists(home + "/Documents/desktop.ini"_L1));
        QVERIFY(!QFileInfo::exists(home + "/Documents/online.xlsx"_L1));
        QVERIFY(!QFileInfo(home + "/Documents/My Documents"_L1).exists());
        QCOMPARE(QFileInfo(home + "/Documents/Work/plan.txt"_L1).lastModified(), QFileInfo(vol + "/Users/Anna/Documents/Work/plan.txt"_L1).lastModified());
        struct stat st;
        QCOMPARE(::stat(QFile::encodeName(home + "/Documents/Work/plan.txt"_L1).constData(), &st), 0);
        QCOMPARE(st.st_mode & 0111, 0u);
        QVERIFY(QDir(home + "/Documents"_L1).entryList({u".kdos-migrate-*"_s}, QDir::Files | QDir::Hidden).isEmpty());

        /* Again: everything is here, and nothing is made twice. */
        const QByteArray mine = fingerprint(home);
        r = c.run({{one, to}, {two, to}});
        QCOMPARE(r.copied, 0);
        QCOMPARE(r.already, 3);
        QCOMPARE(fingerprint(home), mine);
        QCOMPARE(fingerprint(vol), before);
    }

    void partlyOnlineFolder()
    {
        /* OneDrive marks the folder when anything in it is online only. */
        put(vol + "/f/Trip/here.jpg"_L1, "jpg");
        put(vol + "/f/Trip/there.jpg"_L1, QByteArray(10, '\0'));
        Copier c;
        c.setAttributeReader([](const QByteArray &p) -> quint32 {
            return p.endsWith("/Trip") ? 0x400410 : p.endsWith("there.jpg") ? 0x401620 : 0;
        });
        const QList<CopyItem> items{{QFile::encodeName(vol + "/f"_L1), QFile::encodeName(home)}};
        QCOMPARE(c.totals(items).files, 1);
        const CopyReport r = c.run(items);
        QCOMPARE(r.copied, 1);
        QCOMPARE(get(home + "/Trip/here.jpg"_L1), "jpg");
        QVERIFY(!QFileInfo::exists(home + "/Trip/there.jpg"_L1));
        QCOMPARE(r.online.size(), 2);
    }

    void copyStopsAndSaysWhy()
    {
        const QByteArray from = QFile::encodeName(vol + "/Users/Anna/Documents"_L1);
        const QByteArray to = QFile::encodeName(home + "/Documents"_L1);
        Copier c;
        c.cancel();
        CopyReport r = c.run({{from, to}});
        QVERIFY(r.cancelled);
        QCOMPARE(r.copied, 0);
        c.reset();
        if (::geteuid() != 0) {
            QVERIFY(QFile::setPermissions(vol + "/Users/Anna/Documents/letter.docx"_L1, {}));
            r = c.run({{from, to}});
            QCOMPARE(r.copied, 1);
            QCOMPARE(r.failed.size(), 1);
        }
        /* EFS: the bytes read are not the file. */
        c.setAttributeReader([](const QByteArray &p) -> quint32 {
            return p.endsWith(".txt") ? 0x4000 : 0;
        });
        r = c.run({{from, to}});
        QCOMPARE(r.encrypted.size(), 1);
        /* /dev/full gives no directory; a file where the folder goes does. */
        put(m_tmp->filePath(u"file"_s), "x");
        r = c.run({{from, QFile::encodeName(m_tmp->filePath(u"file/sub"_s))}});
        QCOMPARE(r.copied, 0);
        QCOMPARE(r.failed.size(), 1);
    }

    void longNamesStillFit()
    {
        const QString name = QString(83, QChar(0x20ac)) + ".txt"_L1; // 253 bytes
        put(vol + "/f/"_L1 + name, "one");
        put(home + u'/' + name, "two");
        Copier c;
        const CopyReport r = c.run({{QFile::encodeName(vol + "/f"_L1), QFile::encodeName(home)}});
        QVERIFY2(r.failed.isEmpty(), qPrintable(r.failed.join(u';')));
        QCOMPARE(r.renamed, 1);
        const QStringList got = QDir(home).entryList({u"*(from Windows).txt"_s});
        QCOMPARE(got.size(), 1);
        QVERIFY(!got[0].contains(QChar(0xfffd)));
    }

    void firefoxProfileIsNew()
    {
        const QString root = firefoxRoot(home, home + "/.config"_L1);
        QCOMPARE(root, home + "/.config/mozilla/firefox"_L1);
        const QString from = vol + "/Users/Anna/AppData/Roaming/Mozilla/Firefox/Profiles/live.default-release"_L1;
        FirefoxResult r = importFirefoxProfile(from, root, u"From Windows"_s);
        QVERIFY2(r.ok, qPrintable(r.error));
        QVERIFY(r.isDefault);
        const QStringList dirs = QDir(root).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        QCOMPARE(dirs.size(), 1);
        const QString made = root + u'/' + dirs[0];
        QCOMPARE(get(made + "/places.sqlite"_L1), "live places");
        QCOMPARE(get(made + "/key4.db"_L1), "key");
        QVERIFY(!QFileInfo::exists(made + "/prefs.js"_L1));
        QVERIFY(QFileInfo::exists(made + "/compatibility.ini"_L1));
        QVERIFY(get(root + "/profiles.ini"_L1).contains(QByteArray("Path=" + dirs[0].toUtf8() + "\nDefault=1\n")));

        /* A second beside it, and what was there is left as it was. */
        const QByteArray first = get(root + "/profiles.ini"_L1);
        r = importFirefoxProfile(from, root, u"From Windows"_s);
        QVERIFY(r.ok);
        QVERIFY(!r.isDefault);
        QCOMPARE(r.name, u"From Windows 2"_s);
        QVERIFY(get(root + "/profiles.ini"_L1).startsWith(first));
        QVERIFY(get(root + "/profiles.ini"_L1).contains("[Profile1]\n"));

        /* Legacy ~/.mozilla/firefox wins when it exists. */
        QVERIFY(QDir().mkpath(home + "/.mozilla/firefox"_L1));
        QCOMPARE(firefoxRoot(home, home + "/.config"_L1), home + "/.mozilla/firefox"_L1);
    }

    void runningFirefoxIsLeftAlone()
    {
        const QString root = home + "/ff"_L1;
        put(root + "/a.default/.parentlock"_L1, "");
        QVERIFY(!firefoxRunning(root));
        /* fcntl locks are a process's own, so another one has to hold it. */
        int p[2];
        QCOMPARE(::pipe(p), 0);
        const pid_t pid = ::fork();
        if (pid == 0) {
            const int fd = ::open(QFile::encodeName(root + "/a.default/.parentlock"_L1).constData(), O_RDWR);
            struct flock fl = {};
            fl.l_type = F_WRLCK;
            fl.l_whence = SEEK_SET;
            const char c = ::fcntl(fd, F_SETLK, &fl) == 0 ? 'y' : 'n';
            (void)!::write(p[1], &c, 1);
            ::pause();
            ::_exit(0);
        }
        char c = 0;
        QCOMPARE(::read(p[0], &c, 1), 1);
        QCOMPARE(c, 'y');
        const bool running = firefoxRunning(root);
        const FirefoxResult r = importFirefoxProfile(vol, root, u"x"_s);
        ::kill(pid, SIGKILL);
        QVERIFY(running);
        QVERIFY(!r.ok);
        QCOMPARE(r.error, u"running"_s);
        QVERIFY(!QFileInfo::exists(root + "/profiles.ini"_L1));
    }

    void sessionStates()
    {
        VolumeSession s;
        s.setCommand({QStringLiteral(FAKE_HELPER)});
        QSignalSpy ready(&s, &VolumeSession::ready);
        QSignalSpy failed(&s, &VolumeSession::failed);
        const auto fails = [&](const QString &dev, const QString &key) {
            failed.clear();
            s.open(dev, key);
            return failed.wait() ? failed[0][0].value<VolumeSession::Problem>() : VolumeSession::NoProblem;
        };
        QCOMPARE(fails(u"sda4"_s, QString()), VolumeSession::Locked);
        QCOMPARE(fails(u"sda4"_s, u"wrong"_s), VolumeSession::WrongKey);
        QCOMPARE(fails(u"sdz"_s, QString()), VolumeSession::Refused);
        s.open(u"sda4"_s, u"235818 357951 253979 013365 241120 245575 342914 591910"_s);
        QVERIFY(ready.wait());
        QCOMPARE(s.path(), vol);
        QCOMPARE(get(m_tmp->filePath(u"log"_s)), "<absent>");
        s.close();
        QTRY_COMPARE(get(m_tmp->filePath(u"log"_s)), "closed\n");
        s.setCommand({u"/nonexistent/pkexec"_s});
        QCOMPARE(fails(u"sda3"_s, QString()), VolumeSession::Failed);
    }

    void wholeAssistant()
    {
        const QByteArray before = fingerprint(vol);
        const QString db = m_tmp->filePath(u"udev.db"_s);
        put(db,
            "E: DEVNAME=/dev/sda3\nE: SUBSYSTEM=block\nE: ID_FS_TYPE=ntfs\nE: ID_FS_LABEL_ENC=Windows\n\n"
            "E: DEVNAME=/dev/sda4\nE: SUBSYSTEM=block\nE: ID_FS_TYPE=BitLocker\n\n");
        Migrator m;
        m.setHome(home, home + "/.config"_L1);
        m.setCommands({u"cat"_s, db}, m_tmp->path(), {QStringLiteral(FAKE_HELPER)});
        m.refresh();
        QTRY_COMPARE(m.volumes().size(), 2);
        m.openVolume(u"sda4"_s);
        QCOMPARE(m.keyDevice(), u"sda4"_s);
        m.openVolume(u"sda4"_s, u"nope"_s);
        QTRY_VERIFY(!m.problem().isEmpty());
        QCOMPARE(m.keyDevice(), u"sda4"_s);
        m.forgetKey();
        m.openVolume(u"sda3"_s);
        QTRY_COMPARE(m.phase(), Migrator::ChooseItems);
        QCOMPARE(m.people(), (QStringList{u"Anna"_s, u"Public"_s}));
        QTRY_VERIFY(!m.counting());
        QCOMPARE(m.items().size(), 6);
        QVERIFY(m.fits());
        for (const QVariant &v : m.items()) {
            QCOMPARE(v.toMap()[u"checked"_s].toBool(), v.toMap()[u"id"_s] != u"downloads"_s);
        }
        m.start();
        QTRY_COMPARE(m.phase(), Migrator::Done);
        QCOMPARE(get(home + "/Pictures/summer.jpg"_L1), "jpg");
        QVERIFY(!QFileInfo::exists(home + "/Downloads"_L1));
        QVERIFY(get(home + "/Documents/Bookmarks from Google Chrome on Windows.html"_L1).contains("a.example"));
        QVERIFY(QFileInfo::exists(home + "/.config/mozilla/firefox/profiles.ini"_L1));
        QVERIFY(m.complete());
        /* Each file made is named. */
        const QString said = m.summary().join(u'\n');
        QVERIFY2(said.contains("Bookmarks from Google Chrome on Windows.html"_L1) && said.contains("Bookmarks from Microsoft Edge on Windows.html"_L1), qPrintable(said));
        QTRY_COMPARE(get(m_tmp->filePath(u"log"_s)), "closed\n");
        QCOMPARE(fingerprint(vol), before);
        m.startOver();
        QCOMPARE(m.phase(), Migrator::ChooseVolume);
        QTRY_VERIFY(!m.busy());

        /* What stays behind is named from the volume's root. */
        if (::geteuid() != 0) {
            const QString shut = vol + "/Users/Anna/Documents/shut.txt"_L1;
            put(shut, "x");
            QVERIFY(QFile::setPermissions(shut, {}));
            m.openVolume(u"sda3"_s);
            QTRY_COMPARE(m.phase(), Migrator::ChooseItems);
            QTRY_VERIFY(!m.counting());
            m.start();
            QTRY_COMPARE(m.phase(), Migrator::Done);
            QCOMPARE(m.leftBehind().size(), 1);
            QVERIFY2(m.leftBehind()[0].startsWith("Users/Anna/Documents/shut.txt"_L1), qPrintable(m.leftBehind()[0]));
            m.startOver();
        }
        QCOMPARE(m.phase(), Migrator::ChooseVolume);
        QVERIFY(m.items().isEmpty());
        QTRY_VERIFY(!m.busy());
    }

    void programNames()
    {
        const auto rows = parsePrograms(get(QStringLiteral(DATA_DIR "/windows-programs.tsv")));
        QVERIFY(rows.size() > 60);
        const auto of = [&](const char *n) {
            return programFor(rows, QString::fromLatin1(n)).target;
        };
        QCOMPARE(of("/home/k/Downloads/ChromeSetup.exe"), u"app.google-chrome"_s);
        QCOMPARE(of("Firefox Setup 145.0.exe"), u"firefox-esr"_s);
        QCOMPARE(of("7z2501-x64.exe"), u"ark"_s);
        QCOMPARE(of("npp.8.8.1.Installer.x64.exe"), u"kate"_s);
        QCOMPARE(of("Teams_windows_x64.msi"), u"Microsoft Teams"_s);
        QCOMPARE(of("VLC-3.0.21-win64.exe"), u"vlc"_s);
        QCOMPARE(of("OBS-Studio-31.0.exe"), u"obs-studio"_s);
        QCOMPARE(programFor(rows, u"566.36-desktop-win10-nvidia-whql.exe"_s).lane, ProgramRow::None);
        QCOMPARE(programFor(rows, u"VC_redist.x64.exe"_s).lane, ProgramRow::None);
        QCOMPARE(programFor(rows, u"tax2026.exe"_s).lane, ProgramRow::Unknown);
    }

    void advice()
    {
        Advisor a;
        a.setRows(parsePrograms(get(QStringLiteral(DATA_DIR "/windows-programs.tsv"))));
        a.setFile(u"/x/ChromeSetup.exe"_s);
        QCOMPARE(a.command(), (QStringList{u"plasma-discover"_s, u"--search"_s, u"Google Chrome"_s}));
        QCOMPARE(a.file(), u"ChromeSetup.exe"_s);
        a.setFile(u"/x/WhatsAppSetup.exe"_s);
        QCOMPARE(a.command(), (QStringList{u"kdos-webapps"_s, u"--add"_s, u"WhatsApp"_s}));
        a.setFile(u"/x/VC_redist.x64.exe"_s);
        QVERIFY(a.command().isEmpty());
        QVERIFY(a.actionText().isEmpty());
        a.setFile(u"/x/tax2026.exe"_s);
        QCOMPARE(a.command(), QStringList{u"plasma-discover"_s});
    }
};

QTEST_GUILESS_MAIN(MigrateTest)

#include "migratetest.moc"
