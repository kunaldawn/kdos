/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   thumbnailer — an AppImage's own picture, in Dolphin
 *
 * kdos-appbox reads the picture out of the file in its sandbox; this decodes it,
 * in KIO's thumbnail process, which is the one a bad picture would stop.
 */

#include "thumbnailer.h"

#include "appimagefile.h"

#include <KPluginFactory>

#include <QProcess>

#include <algorithm>

using namespace Qt::StringLiterals;

using Kdos::AppImageCreator;

K_PLUGIN_CLASS_WITH_JSON(AppImageCreator, "thumbnailer.json")

namespace Kdos
{

AppImageCreator::AppImageCreator(QObject *parent, const QVariantList &args)
    : KIO::ThumbnailCreator(parent, args)
{
}

KIO::ThumbnailResult AppImageCreator::create(const KIO::ThumbnailRequest &request)
{
    /* Longer than kdos-appbox gives its own readers, so that its limits are
     * the ones met; this is for one that hangs. */
    constexpr int patienceMs = 30000;
    constexpr int largestEdge = 1024;

    if (!request.url().isLocalFile()) {
        return KIO::ThumbnailResult::fail();
    }
    QProcess appbox;
    appbox.setStandardErrorFile(QProcess::nullDevice());
    appbox.start(appboxProgram(), {u"appimage"_s, u"icon"_s, request.url().toLocalFile()});
    if (!appbox.waitForFinished(patienceMs)) {
        appbox.kill();
        appbox.waitForFinished(1000);
        return KIO::ThumbnailResult::fail();
    }
    if (appbox.exitStatus() != QProcess::NormalExit || appbox.exitCode() != 0) {
        return KIO::ThumbnailResult::fail();
    }
    const QSize want = request.targetSize();
    const QImage image = decodeIcon(appbox.readAllStandardOutput(), std::clamp(std::max(want.width(), want.height()), 16, largestEdge));
    return image.isNull() ? KIO::ThumbnailResult::fail() : KIO::ThumbnailResult::pass(image);
}

}

#include "moc_thumbnailer.cpp"
#include "thumbnailer.moc"
