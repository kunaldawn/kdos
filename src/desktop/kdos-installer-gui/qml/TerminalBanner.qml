/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   TerminalBanner — the KDOS letters, as every source file of the tree opens
 *
 * The block-letter KDOS of the banner that heads every recipe and source
 * file, in the fixed-width font and the active text colour, the accent held
 * to the text floor; under it the banner's rule and, in the place of its tagline,
 * the release as `release` names it (Backend.releaseName: "KDOS 0.3 — Winter
 * edition"). The letters are the box-drawing and block characters the fixed
 * face carries, so they join only in that face: the art is never drawn in
 * the interface face.
 *
 * The art is a picture to a screen reader, which hears the release alone.
 * It needs about 33 columns beside the page's readout. `minimumWindowWidth`
 * is the installer window's own minimum width (Main.qml's, 40 grid units),
 * so the art shows at every size the window can be made; the window is
 * narrower only on a screen narrower than that minimum, which has no room
 * to spare for it, and there it is hidden and takes no space.
 */

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kdos.installer

ColumnLayout {
    id: banner

    property string release: Backend.releaseName
    property int minimumWindowWidth: Kirigami.Units.gridUnit * 40

    readonly property string art: "██╗  ██╗██████╗  ██████╗ ███████╗\n"
                                + "██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝\n"
                                + "█████╔╝ ██║  ██║██║   ██║███████╗\n"
                                + "██╔═██╗ ██║  ██║██║   ██║╚════██║\n"
                                + "██║  ██╗██████╔╝╚██████╔╝███████║\n"
                                + "╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝"

    visible: Window.width >= minimumWindowWidth
    spacing: 0
    Accessible.role: Accessible.StaticText
    Accessible.name: release.length > 0 ? release : "KDOS"

    QQC2.Label {
        text: banner.art
        textFormat: Text.PlainText
        font.family: Kirigami.Theme.fixedWidthFont.family
        color: Kirigami.Theme.activeTextColor
        Accessible.ignored: true
    }
    QQC2.Label {
        text: "-".repeat(33)
        textFormat: Text.PlainText
        font.family: Kirigami.Theme.fixedWidthFont.family
        color: Kirigami.Theme.disabledTextColor
        Accessible.ignored: true
    }
    QQC2.Label {
        visible: banner.release.length > 0
        text: "  " + banner.release
        textFormat: Text.PlainText
        font.family: Kirigami.Theme.fixedWidthFont.family
        color: Kirigami.Theme.textColor
        Accessible.ignored: true
    }
}
