/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   kded-kdos — the decisions
 * ---------------------------------
 */

#include "logic.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>

namespace Kdos
{

QString accentFromScheme(const QString &scheme)
{
    static const QRegularExpression re(QStringLiteral("^KDOS([A-Z][a-z]+)$"));
    const QRegularExpressionMatch m = re.match(scheme);

    /* KDOSBox is the neutral title bar of a box with no accent, shipped
     * beside the accents but not one of them. */
    if (!m.hasMatch() || m.captured(1) == QLatin1String("Box")) {
        return QString();
    }
    return m.captured(1).toLower();
}

bool isShippedScheme(const QString &scheme, const QString &userDataDir,
                     const QStringList &dataDirs)
{
    if (scheme.isEmpty() || scheme.contains(QLatin1Char('/'))) {
        return false;
    }
    const QString user = QDir::cleanPath(userDataDir);

    for (const QString &dir : dataDirs) {
        if (QDir::cleanPath(dir) == user) {
            continue;
        }
        const QFileInfo file(dir + QStringLiteral("/color-schemes/") + scheme
                             + QStringLiteral(".colors"));

        if (file.isFile()) {
            return true;
        }
    }
    return false;
}

QString readAccent(const QString &path)
{
    QFile file(path);

    if (!file.open(QIODevice::ReadOnly)) {
        return QString();
    }
    /* A name and a newline; anything longer than this is not one. */
    const QString text = QString::fromUtf8(file.read(64));
    const QStringList words = text.split(QRegularExpression(QStringLiteral("\\s+")),
                                         Qt::SkipEmptyParts);

    return words.isEmpty() ? QString() : words.first();
}

QStringList ktarSets(const QString &dir, int max, int scanLimit)
{
    QStringList found;
    QDirIterator it(dir, QDir::AllEntries | QDir::NoDotAndDotDot | QDir::System);
    int seen = 0;

    while (it.hasNext() && seen < scanLimit) {
        it.next();
        ++seen;
        const QFileInfo info = it.fileInfo();

        /* A symlink on a stick can point anywhere on this machine, and an
         * offer to import it would be an offer to import that. */
        if (info.isSymLink() || !info.isFile() || !info.isReadable() || info.size() == 0) {
            continue;
        }
        if (!info.fileName().endsWith(QLatin1String(".ktar"))) {
            continue;
        }
        found.append(info.absoluteFilePath());
    }
    found.sort();
    if (found.size() > max) {
        found = found.mid(0, max);
    }
    return found;
}

bool startAllowed(QList<qint64> &starts, qint64 now, int max, qint64 windowMs)
{
    starts.removeIf([now, windowMs](qint64 t) {
        return now - t >= windowMs;
    });
    if (starts.size() >= max) {
        return false;
    }
    starts.append(now);
    return true;
}

QStringList limitDialogArgs(const QString &title, const QString &text, const QString &startLabel, const QString &closeLabel)
{
    return {QStringLiteral("--title"),
            title,
            QStringLiteral("--icon"),
            QStringLiteral("plasmashell"),
            QStringLiteral("--yes-label"),
            startLabel,
            QStringLiteral("--no-label"),
            closeLabel,
            QStringLiteral("--warningyesno"),
            text};
}

bool accountOnlyRun(const QString &markerPath, bool firstEvaluation, bool forced)
{
    return firstEvaluation && !forced && !QFileInfo::exists(markerPath);
}

QString systemVersion(const QString &releaseFile)
{
    QFile file(releaseFile);

    if (file.open(QIODevice::ReadOnly)) {
        const QStringList lines = QString::fromUtf8(file.read(4096)).split(QLatin1Char('\n'));

        for (const QString &line : lines) {
            if (line.startsWith(QLatin1String("VERSION="))) {
                const QString value = line.mid(8).remove(QLatin1Char('"')).trimmed();

                if (!value.isEmpty()) {
                    return value;
                }
            }
        }
    }
    return QSysInfo::productVersion();
}

bool homeFilesStale(const QString &markerPath, const QString &version)
{
    QFile file(markerPath);

    return !file.open(QIODevice::ReadOnly) || QString::fromUtf8(file.read(256)).trimmed() != version;
}

}
