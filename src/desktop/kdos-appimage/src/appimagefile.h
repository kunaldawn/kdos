/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   appimagefile — what kdos-appbox says about one AppImage
 *
 * The file is a stranger's. Nothing here opens it: `kdos-appbox appimage` reads
 * it in a sandbox, and these are its answers.
 */

#pragma once

#include <QByteArray>
#include <QImage>
#include <QString>

namespace Kdos
{

struct AppImageInfo {
    QString error; // why it cannot be installed; the rest is empty then
    QString box;
    QString name;
    QString comment;
    QString version;
    QString sha256;
    QString installedVersion;
    qint64 bytes = 0;
    bool inside = false; // its own entry could be read
    bool installed = false;
    bool same = false; // the installed one is this very file
    bool files = false; // an earlier one's home folder is kept
    bool runtime = false; // the parts every AppImage shares are here
    bool online = false;
};

/* kdos-appbox, from PATH, or where its package puts it. */
QString appboxProgram();

AppImageInfo parseInfo(const QByteArray &json);

/* A picture out of an AppImage: a PNG or an SVG, no larger than `edge` a side.
 * Null for anything else, and for a PNG whose own size is past 4096 a side. */
QImage decodeIcon(const QByteArray &data, int edge);

}
