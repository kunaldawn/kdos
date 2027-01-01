/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   Entry.qml — a name over a line about it, filling its row
 */

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami

ColumnLayout {
    id: entry

    property alias title: titleLabel.text
    property alias subtitle: subtitleLabel.text

    Layout.fillWidth: true
    spacing: 0

    QQC2.Label {
        id: titleLabel
        Layout.fillWidth: true
        elide: Text.ElideRight
        textFormat: Text.PlainText
    }
    QQC2.Label {
        id: subtitleLabel
        Layout.fillWidth: true
        elide: Text.ElideRight
        font: Kirigami.Theme.smallFont
        textFormat: Text.PlainText
    }
}
