/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   OverviewPage.qml — which release this is, and where the rest is kept
 *
 * The machine's own pages stay KDE's and KDOS's in System Settings; this one
 * points at them.
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami

import org.kdos.about

Kirigami.ScrollablePage {
    id: page

    title: i18nc("@title", "Overview")

    actions: [
        Kirigami.Action {
            text: i18nc("@action:button", "Copy Details")
            icon.name: "edit-copy"
            enabled: About.facts.length > 0
            onTriggered: About.copyDetails()
        }
    ]

    ColumnLayout {
        spacing: Kirigami.Units.largeSpacing

        Kirigami.Icon {
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: Kirigami.Units.largeSpacing
            implicitWidth: Kirigami.Units.iconSizes.enormous
            implicitHeight: Kirigami.Units.iconSizes.enormous
            source: "distributor-logo-kdos"
            fallback: "computer"
        }
        Kirigami.Heading {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            type: Kirigami.Heading.Primary
            textFormat: Text.PlainText
            text: About.title
        }

        GridLayout {
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: false
            Layout.maximumWidth: page.availableWidth - Kirigami.Units.gridUnit * 2
            columns: 2
            columnSpacing: Kirigami.Units.largeSpacing
            rowSpacing: Kirigami.Units.smallSpacing

            Repeater {
                model: About.facts

                delegate: QQC2.Label {
                    required property var modelData
                    required property int index

                    Layout.row: index
                    Layout.column: 0
                    Layout.alignment: Qt.AlignRight | Qt.AlignTop
                    textFormat: Text.PlainText
                    text: i18nc("@label %1 names the value beside it", "%1:", modelData.label)
                }
            }
            Repeater {
                model: About.facts

                delegate: Kirigami.SelectableLabel {
                    required property var modelData
                    required property int index

                    Layout.row: index
                    Layout.column: 1
                    Layout.fillWidth: true
                    textFormat: TextEdit.PlainText
                    text: modelData.value
                    Accessible.name: i18nc("@info:whatsthis %1 is a label, %2 its value", "%1: %2", modelData.label, modelData.value)
                }
            }
        }

        Kirigami.Separator {
            Layout.fillWidth: true
            Layout.topMargin: Kirigami.Units.largeSpacing
        }

        Flow {
            Layout.fillWidth: true
            spacing: Kirigami.Units.smallSpacing

            QQC2.Button {
                text: i18nc("@action:button a page of System Settings", "About this System")
                icon.name: "computer"
                onClicked: About.open("system")
            }
            QQC2.Button {
                text: i18nc("@action:button a page of System Settings", "Health")
                icon.name: "preflight-verifier"
                onClicked: About.open("health")
            }
            QQC2.Button {
                text: i18nc("@action:button a page of System Settings", "System Versions")
                icon.name: "drive-multipartition"
                onClicked: About.open("versions")
            }
            QQC2.Button {
                text: i18nc("@action:button", "Release Notes")
                icon.name: "documentinfo"
                onClicked: About.open("notes")
            }
            QQC2.Button {
                text: i18nc("@action:button", "The KDOS Book")
                icon.name: "help-contents"
                onClicked: About.open("book")
            }
        }
        Flow {
            Layout.fillWidth: true
            spacing: Kirigami.Units.largeSpacing

            Repeater {
                model: About.links

                delegate: Kirigami.UrlButton {
                    required property var modelData

                    text: modelData.text
                    url: modelData.url
                }
            }
        }
    }
}
