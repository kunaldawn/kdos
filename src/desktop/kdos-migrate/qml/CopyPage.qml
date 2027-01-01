/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   CopyPage.qml — the copy, while it runs
 */

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami

import org.kdos.migrate

Kirigami.Page {
    id: page

    signal stopRequested()

    title: i18nc("@title", "Copying")

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width, Kirigami.Units.gridUnit * 28)
        spacing: Kirigami.Units.largeSpacing

        QQC2.ProgressBar {
            Layout.fillWidth: true
            value: Migrator.progress
            Accessible.name: i18nc("@info:progress", "Copying from Windows")
        }
        QQC2.Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: Migrator.progressText
        }
        QQC2.Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideMiddle
            font: Kirigami.Theme.smallFont
            text: Migrator.progressName
            textFormat: Text.PlainText
        }
        QQC2.Button {
            Layout.alignment: Qt.AlignHCenter
            text: i18nc("@action:button", "Stop…")
            icon.name: "process-stop"
            onClicked: page.stopRequested()
        }
    }
}
