/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   migrator — see migrator.h
 */

#include "migrator.h"

#include "browsers.h"

#include <KFormat>
#include <KLocalizedString>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStandardPaths>
#include <QtConcurrentRun>

using namespace Qt::StringLiterals;

namespace Kdos
{

namespace
{

/* The live medium's root is an overlay in memory, which an installed root
 * never is. */
bool liveRoot()
{
    QFile f(u"/proc/self/mounts"_s);
    bool live = false;
    if (f.open(QIODevice::ReadOnly)) {
        const QList<QByteArray> lines = f.readAll().split('\n');
        for (const QByteArray &l : lines) {
            const QList<QByteArray> w = l.split(' ');
            if (w.size() > 2 && w[1] == "/") {
                live = w[2] == "overlay";
            }
        }
    }
    return live;
}

QString bytes(qint64 n)
{
    return KFormat().formatByteSize(double(n));
}

/* `data` as `stem`.html in `dir`, beside a different file of that name. */
QString writeBeside(const QString &dir, const QString &stem, const QByteArray &data)
{
    if (!QDir().mkpath(dir)) {
        return {};
    }
    for (int i = 1; i < 1000; ++i) {
        const QString path = dir + u'/' + stem + (i > 1 ? u' ' + QString::number(i) : QString()) + ".html"_L1;
        QFile have(path);
        if (have.exists()) {
            if (have.size() == data.size() && have.open(QIODevice::ReadOnly) && have.readAll() == data) {
                return path;
            }
            continue;
        }
        QSaveFile f(path);
        if (f.open(QIODevice::WriteOnly) && f.write(data) == data.size() && f.commit()) {
            return path;
        }
        return {};
    }
    return {};
}

}

Migrator::Migrator(QObject *parent)
    : QObject(parent)
    , m_list{u"udevadm"_s, u"info"_s, u"--export-db"_s}
{
    connect(&m_session, &VolumeSession::ready, this, &Migrator::onReady);
    connect(&m_session, &VolumeSession::failed, this, &Migrator::onFailed);
    connect(&m_session, &VolumeSession::lost, this, [this] {
        /* During a copy the copy itself says what could not be read. */
        if (m_phase == ChooseItems) {
            startOver();
            setProblem(i18nc("@info", "The Windows volume was closed. Open it again to go on."));
        }
    });
    connect(&m_reader, &QFutureWatcher<WinTree>::finished, this, [this] {
        m_tree = m_reader.result();
        Q_EMIT busyChanged();
        if (m_tree.users.isEmpty()) {
            m_session.close();
            Q_EMIT treeChanged();
            setProblem(i18nc("@info", "This volume has no Windows user folders with files in them."));
            return;
        }
        m_person = -1;
        Q_EMIT treeChanged();
        setPerson(0);
        setPhase(ChooseItems);
    });
    connect(&m_counterWatch, &QFutureWatcher<QList<CopyTotals>>::finished, this, [this] {
        if (m_recount) {
            m_recount = false;
            count();
            return;
        }
        const QList<CopyTotals> t = m_counterWatch.result();
        for (qsizetype i = 0; i < m_items.size() && i < t.size(); ++i) {
            m_items[i].totals = t[i];
        }
        Q_EMIT itemsChanged();
    });
    connect(&m_copier, &Copier::progress, this, [this](qint64 files, qint64 b, const QString &name) {
        m_doneFiles = files;
        m_doneBytes = b;
        m_doneName = name;
        Q_EMIT progressChanged();
    });
    connect(&m_mover, &QFutureWatcher<MoveResult>::finished, this, [this] {
        m_result = m_mover.result();
        m_session.close();
        setPhase(Done);
    });
}

Migrator::~Migrator()
{
    m_counter.cancel();
    m_copier.cancel();
    m_reader.waitForFinished();
    m_counterWatch.waitForFinished();
    m_mover.waitForFinished();
}

void Migrator::setHome(const QString &home, const QString &configHome)
{
    m_home = home;
    m_configHome = configHome;
    m_ownHome = false;
}

void Migrator::setCommands(const QStringList &list, const QString &sysBlock, const QStringList &helper)
{
    m_list = list;
    m_sysBlock = sysBlock;
    m_session.setCommand(helper);
}

QString Migrator::destination(const QString &id) const
{
    static const QHash<QString, QStandardPaths::StandardLocation> where{
        {u"documents"_s, QStandardPaths::DocumentsLocation},
        {u"pictures"_s, QStandardPaths::PicturesLocation},
        {u"music"_s, QStandardPaths::MusicLocation},
        {u"videos"_s, QStandardPaths::MoviesLocation},
        {u"desktop"_s, QStandardPaths::DesktopLocation},
        {u"downloads"_s, QStandardPaths::DownloadLocation},
    };
    if (!m_ownHome) {
        QString n = id;
        n[0] = n[0].toUpper();
        return m_home + u'/' + n;
    }
    return QStandardPaths::writableLocation(where.value(id, QStandardPaths::HomeLocation));
}

Migrator::Phase Migrator::phase() const
{
    return m_phase;
}

void Migrator::setPhase(Phase p)
{
    m_phase = p;
    Q_EMIT phaseChanged();
}

QVariantList Migrator::volumes() const
{
    QVariantList out;
    for (const WinVolume &v : m_volumes) {
        const QString what = v.label.isEmpty() ? i18nc("@item a Windows disk volume with no name", "Windows volume") : v.label;
        QString detail = i18nc("@info size of a disk volume, the disk's model, the kernel's device name", "%1 on %2 (%3)", bytes(v.size), v.model, v.device);
        if (v.model.isEmpty()) {
            detail = i18nc("@info size of a disk volume, the kernel's device name", "%1 (%2)", bytes(v.size), v.device);
        }
        out << QVariantMap{{u"device"_s, v.device}, {u"name"_s, what}, {u"detail"_s, detail}, {u"locked"_s, v.bitlocker}};
    }
    return out;
}

bool Migrator::busy() const
{
    return m_session.busy() || m_reader.isRunning() || m_probe;
}

QString Migrator::problem() const
{
    return m_problem;
}

void Migrator::setProblem(const QString &t)
{
    if (t != m_problem) {
        m_problem = t;
        Q_EMIT problemChanged();
    }
}

QString Migrator::keyDevice() const
{
    return m_keyDevice;
}

void Migrator::setKeyDevice(const QString &d)
{
    if (d != m_keyDevice) {
        m_keyDevice = d;
        Q_EMIT keyDeviceChanged();
    }
}

void Migrator::forgetKey()
{
    setKeyDevice(QString());
    setProblem(QString());
}

void Migrator::refresh()
{
    if (m_probe) {
        return;
    }
    m_probe = new QProcess(this);
    const auto done = [this](const QByteArray &db) {
        m_probe->deleteLater();
        m_probe = nullptr;
        QFile mounts(u"/proc/self/mounts"_s);
        m_volumes = parseVolumes(db, mounts.open(QIODevice::ReadOnly) ? mounts.readAll() : QByteArray(), m_sysBlock);
        Q_EMIT volumesChanged();
        Q_EMIT busyChanged();
    };
    connect(m_probe, &QProcess::finished, this, [this, done] {
        done(m_probe->readAllStandardOutput());
    });
    connect(m_probe, &QProcess::errorOccurred, this, [this, done](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) {
            setProblem(m_probe->errorString());
            done(QByteArray());
        }
    });
    m_probe->start(m_list.value(0), m_list.mid(1), QIODevice::ReadOnly);
    Q_EMIT busyChanged();
}

void Migrator::openVolume(const QString &device, const QString &key)
{
    if (busy() || m_phase != ChooseVolume) {
        return;
    }
    setProblem(QString());
    m_opening = device;
    for (const WinVolume &v : std::as_const(m_volumes)) {
        if (v.device != device) {
            continue;
        }
        if (!v.mountPoint.isEmpty()) {
            onReady(v.mountPoint);
            return;
        }
        if (v.bitlocker && key.trimmed().isEmpty()) {
            setKeyDevice(device);
            return;
        }
    }
    m_session.open(device, key.trimmed());
    Q_EMIT busyChanged();
}

void Migrator::onReady(const QString &path)
{
    setKeyDevice(QString());
    m_root = path;
    m_reader.setFuture(QtConcurrent::run([path] {
        return readTree(path);
    }));
    Q_EMIT busyChanged();
}

void Migrator::onFailed(VolumeSession::Problem p, const QString &detail)
{
    Q_EMIT busyChanged();
    switch (p) {
    case VolumeSession::Locked:
        setKeyDevice(m_opening);
        return;
    case VolumeSession::WrongKey:
        setKeyDevice(m_opening);
        setProblem(i18nc("@info", "That key does not open this volume. Check that its key ID is the one Microsoft shows beside the key."));
        return;
    case VolumeSession::Busy:
        setProblem(i18nc("@info", "Another program has this volume. Eject it in the file manager, then try again."));
        return;
    case VolumeSession::NotWindows:
        setProblem(i18nc("@info", "This is not a Windows volume."));
        return;
    case VolumeSession::Refused:
        setProblem(i18nc("@info", "The volume was not opened, because an administrator did not approve it."));
        return;
    case VolumeSession::NoProblem:
    case VolumeSession::Failed:
    case VolumeSession::Usage:
        break;
    }
    setProblem(detail.isEmpty() ? i18nc("@info", "The volume could not be opened.")
                                : i18nc("@info %1 is a reason, in English", "The volume could not be opened: %1", detail));
}

QStringList Migrator::people() const
{
    QStringList out;
    for (const WinUser &u : m_tree.users) {
        out << u.name;
    }
    return out;
}

int Migrator::person() const
{
    return m_person;
}

void Migrator::setPerson(int index)
{
    if (index == m_person || index < 0 || index >= m_tree.users.size()) {
        return;
    }
    m_person = index;
    Q_EMIT personChanged();
    buildItems();
    count();
}

void Migrator::buildItems()
{
    static const QHash<QString, QString> icons{
        {u"documents"_s, u"folder-documents"_s},
        {u"pictures"_s, u"folder-pictures"_s},
        {u"music"_s, u"folder-music"_s},
        {u"videos"_s, u"folder-videos"_s},
        {u"desktop"_s, u"user-desktop"_s},
        {u"downloads"_s, u"folder-download"_s},
    };
    const QHash<QString, QString> names{
        {u"documents"_s, i18nc("@option:check a folder", "Documents")},
        {u"pictures"_s, i18nc("@option:check a folder", "Pictures")},
        {u"music"_s, i18nc("@option:check a folder", "Music")},
        {u"videos"_s, i18nc("@option:check a folder", "Videos")},
        {u"desktop"_s, i18nc("@option:check a folder", "Desktop")},
        {u"downloads"_s, i18nc("@option:check a folder", "Downloads")},
    };
    const WinUser &u = m_tree.users.at(m_person);
    m_items.clear();
    for (const WinFolder &f : u.folders) {
        Item i;
        i.id = f.id;
        i.name = names.value(f.id, f.id);
        i.icon = icons.value(f.id);
        i.sources = f.sources;
        /* Mostly installers nobody needs twice, and often the largest. */
        i.checked = f.id != "downloads"_L1;
        m_items << i;
    }
    for (const WinBrowser &b : u.browsers) {
        Item i;
        i.id = "browser:"_L1 + b.id;
        i.name = i18nc("@option:check %1 is a web browser", "%1 bookmarks", b.name);
        i.detail = i18nc("@info", "Saved as a file any browser imports. Passwords stay behind: Windows encrypts them.");
        i.icon = u"bookmarks"_s;
        m_items << i;
    }
    if (!u.firefoxProfile.isEmpty()) {
        Item i;
        i.id = u"firefox"_s;
        i.name = i18nc("@option:check", "Firefox profile");
        i.detail = i18nc("@info", "Bookmarks, history, passwords and cookies. Add-ons are installed again from Firefox.");
        i.icon = u"firefox-esr"_s;
        m_items << i;
    }
}

void Migrator::count()
{
    if (m_counterWatch.isRunning()) {
        m_recount = true;
        m_counter.cancel();
        Q_EMIT itemsChanged();
        return;
    }
    m_counter.reset();
    QList<QList<CopyItem>> work;
    for (const Item &i : std::as_const(m_items)) {
        QList<CopyItem> one;
        for (const QString &s : i.sources) {
            one << CopyItem{QFile::encodeName(s), QByteArray()};
        }
        work << one;
    }
    m_counterWatch.setFuture(QtConcurrent::run([this, work] {
        QList<CopyTotals> out;
        for (const QList<CopyItem> &w : work) {
            out << m_counter.totals(w);
        }
        return out;
    }));
    Q_EMIT itemsChanged();
}

QVariantList Migrator::items() const
{
    QVariantList out;
    for (const Item &i : m_items) {
        QString detail = i.detail;
        if (!i.sources.isEmpty()) {
            detail = counting() ? i18nc("@info", "Adding up…")
                                : i18ncp("@info %2 is a size", "%1 file, %2", "%1 files, %2", i.totals.files, bytes(i.totals.bytes));
        }
        out << QVariantMap{{u"id"_s, i.id}, {u"name"_s, i.name}, {u"detail"_s, detail}, {u"icon"_s, i.icon}, {u"checked"_s, i.checked}};
    }
    return out;
}

void Migrator::setChecked(const QString &id, bool checked)
{
    for (Item &i : m_items) {
        if (i.id == id && i.checked != checked) {
            i.checked = checked;
            Q_EMIT itemsChanged();
        }
    }
}

CopyTotals Migrator::chosen() const
{
    CopyTotals t;
    for (const Item &i : m_items) {
        if (i.checked) {
            t.files += i.totals.files;
            t.bytes += i.totals.bytes;
        }
    }
    return t;
}

QString Migrator::onVolume(QString text) const
{
    return m_root.isEmpty() ? text : text.replace(m_root + u'/', QString());
}

QStringList Migrator::networks() const
{
    return m_tree.networks;
}

bool Migrator::hibernated() const
{
    return m_tree.hibernated;
}

bool Migrator::counting() const
{
    return m_counterWatch.isRunning();
}

bool Migrator::fits() const
{
    /* A little left over: a home filled to the last byte cannot log in. */
    constexpr qint64 Spare = 512LL << 20;
    const qint64 room = freeBytes(QFile::encodeName(m_ownHome ? QDir::homePath() : m_home));
    return room < 0 || chosen().bytes + Spare <= room;
}

bool Migrator::anyChecked() const
{
    return std::any_of(m_items.begin(), m_items.end(), [](const Item &i) {
        return i.checked;
    });
}

QString Migrator::sizeText() const
{
    if (counting()) {
        return i18nc("@info", "Adding up the sizes…");
    }
    const qint64 room = freeBytes(QFile::encodeName(m_ownHome ? QDir::homePath() : m_home));
    return i18nc("@info %1 and %2 are sizes", "%1 to copy, %2 free here", bytes(chosen().bytes), bytes(room));
}

bool Migrator::live() const
{
    static const bool live = liveRoot();
    return live;
}

void Migrator::start()
{
    if (m_phase != ChooseItems || counting() || !anyChecked() || m_mover.isRunning()) {
        return;
    }
    const WinUser u = m_tree.users.at(m_person);
    QList<CopyItem> files;
    QList<WinBrowser> browsers;
    QString firefox;
    for (const Item &i : std::as_const(m_items)) {
        if (!i.checked) {
            continue;
        }
        for (const QString &s : i.sources) {
            files << CopyItem{QFile::encodeName(s), QFile::encodeName(destination(i.id))};
        }
        for (const WinBrowser &b : u.browsers) {
            if (i.id == "browser:"_L1 + b.id) {
                browsers << b;
            }
        }
        if (i.id == "firefox"_L1) {
            firefox = u.firefoxProfile;
        }
    }
    m_goal = chosen();
    m_doneFiles = m_doneBytes = 0;
    m_doneName.clear();
    m_copier.reset();
    const QString documents = destination(u"documents"_s);
    const QString root = firefoxRoot(m_ownHome ? QDir::homePath() : m_home,
                                     m_ownHome ? QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) : m_configHome);
    const QString profileName = i18nc("the name of a Firefox profile", "From Windows");
    /* The browsers first: they are small, and a disk that fills up on the
     * films has still brought the bookmarks. */
    m_mover.setFuture(QtConcurrent::run([this, files, browsers, firefox, documents, root, profileName] {
        MoveResult r;
        for (const WinBrowser &b : browsers) {
            int k = 0;
            for (const QString &path : b.bookmarks) {
                QFile f(path);
                int n = 0;
                if (!f.open(QIODevice::ReadOnly)) {
                    r.files.failed << path + ": "_L1 + f.errorString();
                    continue;
                }
                const QByteArray html = chromiumBookmarksHtml(f.readAll(), b.name, &n);
                if (n == 0) {
                    continue;
                }
                const QString stem = i18nc("a file name, %1 is a web browser", "Bookmarks from %1 on Windows", b.name) + (k++ ? u' ' + QString::number(k) : QString());
                const QString out = writeBeside(documents, stem, html);
                if (out.isEmpty()) {
                    r.files.failed << stem;
                    continue;
                }
                r.bookmarkFiles << out;
                r.bookmarks += n;
            }
        }
        if (!firefox.isEmpty()) {
            const FirefoxResult f = importFirefoxProfile(firefox, root, profileName);
            r.firefoxAsked = true;
            r.firefoxOk = f.ok;
            r.firefoxDefault = f.isDefault;
            r.firefoxName = f.name;
            r.firefoxError = f.error;
        }
        const QStringList early = r.files.failed;
        r.files = m_copier.run(files);
        r.files.failed = early + r.files.failed;
        return r;
    }));
    setPhase(Copying);
    Q_EMIT progressChanged();
}

void Migrator::cancel()
{
    m_copier.cancel();
}

double Migrator::progress() const
{
    if (m_goal.bytes <= 0) {
        return m_goal.files > 0 ? double(m_doneFiles) / double(m_goal.files) : 0;
    }
    return qBound(0.0, double(m_doneBytes) / double(m_goal.bytes), 1.0);
}

QString Migrator::progressText() const
{
    return i18nc("@info:progress %1 and %2 are sizes", "%1 of %2", bytes(m_doneBytes), bytes(m_goal.bytes));
}

QString Migrator::progressName() const
{
    return m_doneName;
}

bool Migrator::complete() const
{
    return m_result.files.complete() && (!m_result.firefoxAsked || m_result.firefoxOk);
}

QStringList Migrator::summary() const
{
    QStringList out;
    const CopyReport &f = m_result.files;
    if (f.cancelled) {
        out << i18nc("@info", "You stopped the copy. Run this again to bring the rest: what is here already is not copied twice.");
    }
    if (f.full) {
        out << i18nc("@info", "This disk filled up. Make room and run this again to bring the rest.");
    }
    if (f.copied > 0) {
        out << i18ncp("@info", "%1 file was copied into your folders.", "%1 files were copied into your folders.", f.copied);
    }
    if (f.already > 0) {
        out << i18ncp("@info", "%1 file was here already.", "%1 files were here already.", f.already);
    }
    if (f.renamed > 0) {
        out << i18ncp("@info",
                      "%1 file has the name of a different one of yours, and is beside it with “(from Windows)” in its name.",
                      "%1 files have the names of different ones of yours, and are beside them with “(from Windows)” in their names.",
                      f.renamed);
    }
    if (m_result.bookmarks > 0) {
        QStringList names;
        for (const QString &p : m_result.bookmarkFiles) {
            names << i18nc("@info %1 is a file name", "“%1”", QFileInfo(p).fileName());
        }
        out << i18ncp("@info",
                      "%1 bookmark is in %2, in Documents. In Firefox, press Ctrl+Shift+O and choose Import and Backup, then Import Bookmarks from HTML.",
                      "%1 bookmarks are in %2, in Documents. In Firefox, press Ctrl+Shift+O and choose Import and Backup, then Import Bookmarks from HTML.",
                      m_result.bookmarks,
                      names.join(", "_L1));
    }
    if (m_result.firefoxOk && m_result.firefoxDefault) {
        out << i18nc("@info", "Firefox opens with your Windows bookmarks, history and passwords.");
    } else if (m_result.firefoxOk) {
        out << i18nc("@info %1 is a profile's name", "Your Windows Firefox is the profile “%1”. Type about:profiles in Firefox's address bar to open it.", m_result.firefoxName);
    } else if (m_result.firefoxAsked && m_result.firefoxError == "running"_L1) {
        out << i18nc("@info", "The Firefox profile was not copied, because Firefox is open. Close it and run this again.");
    } else if (m_result.firefoxAsked) {
        out << i18nc("@info %1 is a file or a reason", "The Firefox profile was not copied: %1", onVolume(m_result.firefoxError));
    }
    if (out.isEmpty()) {
        out << i18nc("@info", "There was nothing to copy.");
    }
    return out;
}

QStringList Migrator::leftBehind() const
{
    QStringList out;
    for (const QString &p : m_result.files.online) {
        out << i18nc("@item %1 is a file", "%1: kept online only by OneDrive; download it in Windows or from onedrive.com", onVolume(p));
    }
    for (const QString &p : m_result.files.encrypted) {
        out << i18nc("@item %1 is a file", "%1: encrypted by Windows; decrypt it there", onVolume(p));
    }
    for (const QString &p : m_result.files.failed) {
        out << onVolume(p);
    }
    return out;
}

void Migrator::startOver()
{
    if (m_phase == Copying) {
        return;
    }
    m_counter.cancel();
    m_session.close();
    m_tree = WinTree();
    m_items.clear();
    m_person = -1;
    m_result = MoveResult();
    forgetKey();
    Q_EMIT treeChanged();
    Q_EMIT itemsChanged();
    setPhase(ChooseVolume);
    refresh();
}

}
