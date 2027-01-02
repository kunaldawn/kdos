/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   appimagefile — what kdos-appbox says about one AppImage
 */

#include "appimagefile.h"

#include <QBuffer>
#include <QImageReader>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

namespace Kdos
{

QString appboxProgram()
{
    const QString found = QStandardPaths::findExecutable(u"kdos-appbox"_s);
    return found.isEmpty() ? u"/usr/local/bin/kdos-appbox"_s : found;
}

AppImageInfo parseInfo(const QByteArray &json)
{
    AppImageInfo i;
    const QJsonObject o = QJsonDocument::fromJson(json).object();
    i.error = o["error"_L1].toString();
    if (!i.error.isEmpty()) {
        /* kdos-appbox words the reason to follow "<file>: "; here it stands alone. */
        i.error[0] = i.error[0].toUpper();
        return i;
    }
    i.box = o["box"_L1].toString();
    i.name = o["name"_L1].toString();
    i.comment = o["comment"_L1].toString();
    i.version = o["version"_L1].toString();
    i.sha256 = o["sha256"_L1].toString();
    i.installedVersion = o["installedVersion"_L1].toString();
    i.bytes = qint64(o["bytes"_L1].toDouble());
    i.inside = o["inside"_L1].toBool();
    i.installed = o["installed"_L1].toBool();
    i.same = o["same"_L1].toBool();
    i.files = o["files"_L1].toBool();
    i.runtime = o["runtime"_L1].toBool();
    i.online = o["online"_L1].toBool();
    /* The digest and the box go back to kdos-appbox as arguments; an answer
     * without them is no answer. */
    static const QRegularExpression digest(u"^[0-9a-f]{64}$"_s);
    if (!digest.match(i.sha256).hasMatch() || !i.box.startsWith("appimage."_L1) || i.name.isEmpty()) {
        i = {};
        i.error = u"kdos-appbox gave no answer"_s;
    }
    return i;
}

QImage decodeIcon(const QByteArray &data, int edge)
{
    constexpr int largest = 4096;

    QByteArray bytes = data;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::ReadOnly);
    QImageReader reader(&buffer);
    const QByteArray format = reader.format();
    if (format != "png" && format != "svg") {
        return {};
    }
    const QSize size = reader.size();
    if (size.isEmpty() || (format == "png" && (size.width() > largest || size.height() > largest))) {
        return {};
    }
    if (format == "svg" || size.width() > edge || size.height() > edge) {
        reader.setScaledSize(size.scaled(edge, edge, Qt::KeepAspectRatio).expandedTo({1, 1}));
    }
    return reader.read();
}

}
