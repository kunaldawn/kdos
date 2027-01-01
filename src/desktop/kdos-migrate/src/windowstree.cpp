/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   windowstree — see windowstree.h
 */

#include "windowstree.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <QXmlStreamReader>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Kdos
{

namespace
{

QString descend(QString dir, const QStringList &names)
{
    for (const QString &n : names) {
        dir = child(dir, n);
        if (dir.isEmpty()) {
            break;
        }
    }
    return dir;
}

QStringList subdirs(const QString &dir)
{
    QStringList out;
    /* QDir reads an empty name as the working directory. */
    if (dir.isEmpty()) {
        return out;
    }
    const auto entries = QDir(dir).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden | QDir::NoSymLinks, QDir::Name);
    for (const QFileInfo &i : entries) {
        out << i.absoluteFilePath();
    }
    return out;
}

bool holdsAnything(const QString &dir)
{
    QDirIterator it(dir, QDir::AllEntries | QDir::NoDotAndDotDot | QDir::NoSymLinks);
    while (it.hasNext()) {
        /* Windows writes desktop.ini into every one of these folders. */
        if (it.nextFileInfo().fileName().compare("desktop.ini"_L1, Qt::CaseInsensitive) != 0) {
            return true;
        }
    }
    return false;
}

QList<WinFolder> foldersOf(const QString &user)
{
    static const struct {
        const char *id;
        const char *name;
    } known[] = {
        {"documents", "Documents"},
        {"pictures", "Pictures"},
        {"music", "Music"},
        {"videos", "Videos"},
        {"desktop", "Desktop"},
        {"downloads", "Downloads"},
    };
    QStringList roots{user};
    const QStringList dirs = subdirs(user);
    for (const QString &d : dirs) {
        /* OneDrive, and "OneDrive - Company" for a work account. */
        if (QFileInfo(d).fileName().startsWith("OneDrive"_L1, Qt::CaseInsensitive)) {
            roots << d;
        }
    }
    QList<WinFolder> out;
    for (const auto &k : known) {
        WinFolder f;
        f.id = QString::fromLatin1(k.id);
        for (const QString &r : std::as_const(roots)) {
            const QString p = child(r, QString::fromLatin1(k.name));
            if (!p.isEmpty() && QFileInfo(p).isDir() && holdsAnything(p)) {
                f.sources << p;
            }
        }
        if (!f.sources.isEmpty()) {
            out << f;
        }
    }
    return out;
}

QList<WinBrowser> browsersOf(const QString &user)
{
    static const struct {
        const char *id;
        const char *name;
        const char *path; // under AppData, to its user data directory
    } known[] = {
        {"chrome", "Google Chrome", "Local/Google/Chrome/User Data"},
        {"edge", "Microsoft Edge", "Local/Microsoft/Edge/User Data"},
        {"brave", "Brave", "Local/BraveSoftware/Brave-Browser/User Data"},
        {"vivaldi", "Vivaldi", "Local/Vivaldi/User Data"},
        {"chromium", "Chromium", "Local/Chromium/User Data"},
        {"opera", "Opera", "Roaming/Opera Software/Opera Stable"},
    };
    QList<WinBrowser> out;
    for (const auto &k : known) {
        const QString data = descend(user, QStringList{u"AppData"_s} << QString::fromLatin1(k.path).split(u'/'));
        if (data.isEmpty()) {
            continue;
        }
        WinBrowser b;
        b.id = QString::fromLatin1(k.id);
        b.name = QString::fromLatin1(k.name);
        const QStringList profiles = QStringList{data} << subdirs(data);
        for (const QString &p : profiles) {
            const QString file = child(p, u"Bookmarks"_s);
            if (!file.isEmpty() && QFileInfo(file).isFile()) {
                b.bookmarks << file;
            }
        }
        if (!b.bookmarks.isEmpty()) {
            out << b;
        }
    }
    return out;
}

/* The profile Firefox opens: an [Install…] section's Default names it, else
 * the [Profile…] marked Default=1, else the only one there is. */
QString firefoxOf(const QString &user)
{
    const QString base = descend(user, {u"AppData"_s, u"Roaming"_s, u"Mozilla"_s, u"Firefox"_s});
    if (base.isEmpty()) {
        return {};
    }
    QFile ini(child(base, u"profiles.ini"_s));
    QString section;
    QString path;
    QString installed;
    QString marked;
    QStringList all;
    if (ini.fileName().isEmpty() || !ini.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {};
    }
    const QStringList lines = QString::fromUtf8(ini.read(1 << 20)).split(u'\n');
    for (const QString &raw : lines) {
        const QString l = raw.trimmed();
        if (l.startsWith(u'[')) {
            section = l;
            path.clear();
            continue;
        }
        const QString key = l.section(u'=', 0, 0);
        const QString value = l.section(u'=', 1);
        if (section.startsWith("[Install"_L1) && key == "Default"_L1 && installed.isEmpty()) {
            installed = value;
        } else if (section.startsWith("[Profile"_L1) && key == "Path"_L1) {
            path = value;
            all << value;
            if (marked == "?"_L1) {
                marked = value;
            }
        } else if (section.startsWith("[Profile"_L1) && key == "Default"_L1 && value == "1"_L1) {
            marked = path.isEmpty() ? u"?"_s : path;
        }
    }
    QStringList order{installed, marked};
    order << all;
    for (const QString &rel : std::as_const(order)) {
        /* An absolute path is on a drive letter this volume may not be. */
        if (rel.isEmpty() || rel == "?"_L1 || rel.contains(u':') || rel.contains(".."_L1)) {
            continue;
        }
        const QString dir = descend(base, rel.split(u'/', Qt::SkipEmptyParts));
        if (!dir.isEmpty() && !child(dir, u"places.sqlite"_s).isEmpty()) {
            return dir;
        }
    }
    return {};
}

QStringList networksOf(const QString &root)
{
    const QString base = descend(root, {u"ProgramData"_s, u"Microsoft"_s, u"Wlansvc"_s, u"Profiles"_s, u"Interfaces"_s});
    QStringList out;
    if (base.isEmpty()) {
        return out;
    }
    const QStringList cards = subdirs(base);
    for (const QString &card : cards) {
        const auto files = QDir(card).entryInfoList({u"*.xml"_s}, QDir::Files | QDir::Hidden | QDir::NoSymLinks);
        for (const QFileInfo &i : files) {
            QFile f(i.absoluteFilePath());
            if (i.size() > (1 << 20) || !f.open(QIODevice::ReadOnly)) {
                continue;
            }
            /* WLANProfile/SSIDConfig/SSID/name: the profile's own <name> can
             * be anything, and the SSID's is what a list of networks shows. */
            QXmlStreamReader x(&f);
            bool ssid = false;
            while (!x.atEnd()) {
                x.readNext();
                if (x.isStartElement() && x.name() == "SSID"_L1) {
                    ssid = true;
                } else if (ssid && x.isStartElement() && x.name() == "name"_L1) {
                    const QString n = x.readElementText();
                    if (!n.isEmpty() && !out.contains(n)) {
                        out << n;
                    }
                    break;
                }
            }
        }
    }
    out.sort(Qt::CaseInsensitive);
    return out;
}

/* Windows writes "hibr" (or "HIBR") at the start of hiberfil.sys when it
 * suspends to it, for a full hibernation and for fast startup alike, and
 * clears it on resume. */
bool hibernated(const QString &root)
{
    QFile f(child(root, u"hiberfil.sys"_s));
    return !f.fileName().isEmpty() && f.open(QIODevice::ReadOnly) && f.read(4).toLower() == "hibr";
}

}

QString child(const QString &dir, const QString &name)
{
    if (dir.isEmpty()) {
        return {};
    }
    const QFileInfo exact(dir + u'/' + name);
    if (exact.exists() && !exact.isSymLink()) {
        return exact.filePath();
    }
    QDirIterator it(dir, QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System);
    while (it.hasNext()) {
        const QFileInfo i = it.nextFileInfo();
        if (!i.isSymLink() && i.fileName().compare(name, Qt::CaseInsensitive) == 0) {
            return i.filePath();
        }
    }
    return {};
}

WinTree readTree(const QString &root)
{
    /* Windows' own accounts, and the template a new one is copied from. */
    static const QSet<QString> notPeople{u"default"_s, u"default user"_s, u"all users"_s, u"defaultapppool"_s, u"defaultaccount"_s, u"wdagutilityaccount"_s};
    WinTree t;
    const QStringList dirs = subdirs(child(root, u"Users"_s));
    for (const QString &d : dirs) {
        WinUser u;
        u.name = QFileInfo(d).fileName();
        u.path = d;
        if (notPeople.contains(u.name.toLower())) {
            continue;
        }
        u.folders = foldersOf(d);
        u.browsers = browsersOf(d);
        u.firefoxProfile = firefoxOf(d);
        if (!u.folders.isEmpty() || !u.browsers.isEmpty() || !u.firefoxProfile.isEmpty()) {
            t.users << u;
        }
    }
    /* Public is everybody's, so it comes after the people. */
    std::stable_partition(t.users.begin(), t.users.end(), [](const WinUser &u) {
        return u.name.compare("Public"_L1, Qt::CaseInsensitive) != 0;
    });
    t.networks = networksOf(root);
    t.hibernated = hibernated(root);
    return t;
}

}
