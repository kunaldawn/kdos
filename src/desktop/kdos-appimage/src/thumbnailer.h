/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   thumbnailer — an AppImage's own picture, in Dolphin
 */

#pragma once

#include <KIO/ThumbnailCreator>

namespace Kdos
{

class AppImageCreator : public KIO::ThumbnailCreator
{
    Q_OBJECT

public:
    explicit AppImageCreator(QObject *parent, const QVariantList &args = {});

    KIO::ThumbnailResult create(const KIO::ThumbnailRequest &request) override;
};

}
