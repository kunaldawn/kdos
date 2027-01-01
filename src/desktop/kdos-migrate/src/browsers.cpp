/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   browsers — see browsers.h
 */

#include "browsers.h"

#include "windowstree.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSaveFile>

#include <fcntl.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

namespace Kdos
{

namespace
{

/* Chromium counts microseconds from 1601; the HTML form counts seconds from
 * 1970. */
qint64 unixTime(const QJsonValue &v)
{
    const qint64 us = v.toString().toLongLong();
    return us > 0 ? us / 1000000 - 11644473600LL : 0;
}

QByteArray escaped(const QString &s)
{
    return s.toHtmlEscaped().toUtf8();
}

void writeNode(const QJsonObject &n, int depth, QByteArray &out, int &count)
{
    const QByteArray pad(depth * 4, ' ');
    const QString type = n["type"_L1].toString();
    const qint64 added = qMax<qint64>(0, unixTime(n["date_added"_L1]));
    if (type == "url"_L1) {
        const QString url = n["url"_L1].toString();
        /* chrome://settings and the like name pages of that browser's own,
         * and a script in a bookmark is nobody's data. */
        static const QRegularExpression keep(u"^(https?|ftp|file|mailto):"_s, QRegularExpression::CaseInsensitiveOption);
        if (!keep.match(url).hasMatch()) {
            return;
        }
        const QString name = n["name"_L1].toString();
        out += pad + "<DT><A HREF=\"" + escaped(url) + "\" ADD_DATE=\"" + QByteArray::number(added) + "\">" + escaped(name.isEmpty() ? url : name) + "</A>\n";
        ++count;
        return;
    }
    if (type != "folder"_L1 || depth > 100) {
        return;
    }
    const QJsonArray children = n["children"_L1].toArray();
    if (children.isEmpty()) {
        return;
    }
    out += pad + "<DT><H3 ADD_DATE=\"" + QByteArray::number(added) + "\">" + escaped(n["name"_L1].toString()) + "</H3>\n" + pad + "<DL><p>\n";
    for (const QJsonValue &c : children) {
        writeNode(c.toObject(), depth + 1, out, count);
    }
    out += pad + "</DL><p>\n";
}

/* What of a profile is a person's and means the same on another system.
 * prefs.js is not here: it holds Windows paths, and settings of add-ons that
 * do not come; extensions.json records add-ons by Windows path. */
const QStringList &profileFiles()
{
    static const QStringList files{
        u"places.sqlite"_s, // bookmarks and history
        u"places.sqlite-wal"_s,
        u"favicons.sqlite"_s,
        u"favicons.sqlite-wal"_s,
        u"key4.db"_s, // the key logins.json is encrypted with
        u"logins.json"_s,
        u"cert9.db"_s,
        u"cookies.sqlite"_s,
        u"cookies.sqlite-wal"_s,
        u"formhistory.sqlite"_s,
        u"formhistory.sqlite-wal"_s,
        u"permissions.sqlite"_s,
        u"content-prefs.sqlite"_s,
        u"persdict.dat"_s,
        u"containers.json"_s,
    };
    return files;
}

}

QByteArray chromiumBookmarksHtml(const QByteArray &json, const QString &title, int *count)
{
    int n = 0;
    const QJsonObject roots = QJsonDocument::fromJson(json).object()["roots"_L1].toObject();
    QByteArray body;
    for (const auto root : {"bookmark_bar"_L1, "other"_L1, "synced"_L1}) {
        writeNode(roots[root].toObject(), 2, body, n);
    }
    if (count) {
        *count = n;
    }
    if (n == 0) {
        return {};
    }
    return QByteArrayLiteral("<!DOCTYPE NETSCAPE-Bookmark-file-1>\n"
                             "<META HTTP-EQUIV=\"Content-Type\" CONTENT=\"text/html; charset=UTF-8\">\n"
                             "<TITLE>Bookmarks</TITLE>\n<H1>Bookmarks</H1>\n<DL><p>\n    <DT><H3>")
        + escaped(title) + "</H3>\n    <DL><p>\n" + body + "    </DL><p>\n</DL><p>\n";
}

QString firefoxRoot(const QString &home, const QString &configHome)
{
    if (QFileInfo::exists(home + "/.mozilla/firefox"_L1)) {
        return home + "/.mozilla/firefox"_L1;
    }
    return configHome + "/mozilla/firefox"_L1;
}

bool firefoxRunning(const QString &root)
{
    const auto dirs = QDir(root).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &i : dirs) {
        const int fd = ::open(QFile::encodeName(i.absoluteFilePath() + "/.parentlock"_L1).constData(), O_RDWR | O_CLOEXEC | O_NOFOLLOW);
        if (fd < 0) {
            continue;
        }
        struct flock fl = {};
        fl.l_type = F_WRLCK;
        fl.l_whence = SEEK_SET;
        const bool held = ::fcntl(fd, F_GETLK, &fl) == 0 && fl.l_type != F_UNLCK;
        ::close(fd);
        if (held) {
            return true;
        }
    }
    return false;
}

FirefoxResult importFirefoxProfile(const QString &from, const QString &root, const QString &wanted)
{
    FirefoxResult r;
    if (!QDir().mkpath(root)) {
        r.error = root;
        return r;
    }
    if (firefoxRunning(root)) {
        r.error = u"running"_s;
        return r;
    }

    QString ini;
    QFile old(root + "/profiles.ini"_L1);
    if (old.exists()) {
        if (!old.open(QIODevice::ReadOnly)) {
            r.error = old.fileName();
            return r;
        }
        ini = QString::fromUtf8(old.readAll());
    }
    int next = 0;
    QStringList names;
    static const QRegularExpression section(u"^\\[Profile(\\d+)\\]"_s, QRegularExpression::MultilineOption);
    for (auto it = section.globalMatch(ini); it.hasNext();) {
        next = qMax(next, it.next().captured(1).toInt() + 1);
    }
    static const QRegularExpression nameLine(u"^Name=(.*)$"_s, QRegularExpression::MultilineOption);
    for (auto it = nameLine.globalMatch(ini); it.hasNext();) {
        names << it.next().captured(1).trimmed();
    }
    r.name = wanted;
    for (int i = 2; names.contains(r.name); ++i) {
        r.name = wanted + u' ' + QString::number(i);
    }

    /* Firefox's own form: eight characters and the name. */
    QString salt;
    for (int i = 0; i < 8; ++i) {
        salt += QLatin1Char("abcdefghijklmnopqrstuvwxyz0123456789"[QRandomGenerator::system()->bounded(36)]);
    }
    const QString leaf = salt + ".from-windows"_L1;
    const QString dir = root + u'/' + leaf;
    if (!QDir().mkdir(dir)) {
        r.error = dir;
        return r;
    }
    QFile::setPermissions(dir, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    for (const QString &f : profileFiles()) {
        const QString src = child(from, f);
        if (src.isEmpty()) {
            continue;
        }
        const QString dst = dir + u'/' + f;
        QFile in(src);
        if (!in.copy(dst)) {
            r.error = src + ": "_L1 + in.errorString();
            QDir(dir).removeRecursively();
            return r;
        }
        QFile::setPermissions(dst, QFile::ReadOwner | QFile::WriteOwner);
    }

    /* Firefox takes a default profile for its own only when the profile's
     * compatibility.ini names no other installation, and with no such file it
     * makes itself an empty profile instead. The one from Windows names a
     * Windows directory, so a bare one is written. */
    QFile compat(dir + "/compatibility.ini"_L1);
    if (!compat.open(QIODevice::WriteOnly) || compat.write("[Compatibility]\n") < 0) {
        r.error = compat.fileName();
        QDir(dir).removeRecursively();
        return r;
    }
    compat.close();

    r.isDefault = next == 0;
    if (ini.isEmpty()) {
        ini = u"[General]\nStartWithLastProfile=1\nVersion=2\n"_s;
    }
    if (!ini.endsWith(u'\n')) {
        ini += u'\n';
    }
    ini += "\n[Profile"_L1 + QString::number(next) + "]\nName="_L1 + r.name + "\nIsRelative=1\nPath="_L1 + leaf + u'\n';
    if (r.isDefault) {
        ini += "Default=1\n"_L1;
    }
    QSaveFile out(root + "/profiles.ini"_L1);
    if (!out.open(QIODevice::WriteOnly) || out.write(ini.toUtf8()) < 0 || !out.commit()) {
        r.error = out.fileName();
        QDir(dir).removeRecursively();
        return r;
    }
    /* The copy above is only in memory until this, and the volume it came
     * from may be erased next. */
    const int fd = ::open(QFile::encodeName(dir).constData(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (fd >= 0) {
        ::syncfs(fd);
        ::close(fd);
    }
    r.ok = true;
    return r;
}

}
