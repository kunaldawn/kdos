/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   DonePage.qml — what was brought, and by name what was not
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami

import org.kdos.migrate

Kirigami.ScrollablePage {
    id: page

    signal quitRequested()

    title: Migrator.complete ? i18nc("@title", "Everything Was Copied") : i18nc("@title", "Finished, with Some Left Behind")

    footer: QQC2.ToolBar {
        position: QQC2.ToolBar.Footer
        contentItem: RowLayout {
            QQC2.Button {
                text: i18nc("@action:button", "Bring More")
                icon.name: "go-previous"
                onClicked: Migrator.startOver()
            }
            Item {
                Layout.fillWidth: true
            }
            QQC2.Button {
                text: i18nc("@action:button", "Close")
                icon.name: "window-close"
                onClicked: page.quitRequested()
            }
        }
    }

    ColumnLayout {
        spacing: Kirigami.Units.largeSpacing

        Repeater {
            model: Migrator.summary

            delegate: QQC2.Label {
                required property string modelData

                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: modelData
                textFormat: Text.PlainText
            }
        }

        Kirigami.Heading {
            Layout.fillWidth: true
            Layout.topMargin: Kirigami.Units.largeSpacing
            level: 3
            visible: Migrator.leftBehind.length > 0
            text: i18ncp("@title:group", "%1 item was not copied", "%1 items were not copied", Migrator.leftBehind.length)
        }

        /* A list of its own height and view: an online-only OneDrive is
         * thousands of names, and a Repeater would make them all at once. */
        QQC2.ScrollView {
            Layout.fillWidth: true
            Layout.preferredHeight: Kirigami.Units.gridUnit * 14
            visible: Migrator.leftBehind.length > 0

            QQC2.TextArea {
                readOnly: true
                wrapMode: Text.Wrap
                text: visible ? Migrator.leftBehind.join("\n") : ""
                textFormat: Text.PlainText
                Accessible.name: i18nc("@info", "Files that were not copied")
            }
        }
    }
}
