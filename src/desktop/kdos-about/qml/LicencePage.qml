/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   LicencePage.qml — one package's licence and its texts
 *
 * Everything here is somebody else's text, so it is drawn as plain text: a
 * label left to guess would draw a file's markup, and fetch its images.
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami

import org.kdos.about

Kirigami.Page {
    id: page

    property string packageName: ""
    property string version: ""
    property string license: ""
    property string homepage: ""

    readonly property list<string> files: About.licenceFiles(packageName)

    Kirigami.ColumnView.fillWidth: true

    onPackageNameChanged: {
        file.currentIndex = 0;
        scroll.QQC2.ScrollBar.vertical.position = 0;
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: Kirigami.Units.largeSpacing

        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: Kirigami.Units.largeSpacing

            QQC2.Label {
                Layout.alignment: Qt.AlignRight | Qt.AlignTop
                text: i18nc("@label", "Licence:")
            }
            Kirigami.SelectableLabel {
                Layout.fillWidth: true
                textFormat: TextEdit.PlainText
                text: page.license.length > 0 ? page.license : i18nc("@info", "Not recorded")
                Accessible.name: i18nc("@info:whatsthis", "Licence: %1", text)
            }
            QQC2.Label {
                Layout.alignment: Qt.AlignRight
                text: i18nc("@label a web address", "Homepage:")
                visible: link.visible
            }
            QQC2.Button {
                id: link

                flat: true
                icon.name: "internet-services"
                text: page.homepage.replace(/&/g, "&&")
                visible: page.homepage.length > 0
                Accessible.name: i18nc("@action:button %1 is a web address", "Open %1", page.homepage)
                onClicked: About.openLink(page.homepage)
            }
            QQC2.Label {
                Layout.alignment: Qt.AlignRight
                text: i18nc("@label:listbox", "Text:")
                visible: file.visible
            }
            QQC2.ComboBox {
                id: file

                Layout.fillWidth: true
                Layout.maximumWidth: Kirigami.Units.gridUnit * 24
                visible: page.files.length > 1
                model: page.files
                Accessible.name: i18nc("@label:listbox", "Licence text")
            }
        }

        QQC2.ScrollView {
            id: scroll

            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: page.files.length > 0

            QQC2.TextArea {
                readOnly: true
                textFormat: TextEdit.PlainText
                wrapMode: TextEdit.Wrap
                font: Kirigami.Theme.fixedWidthFont
                text: page.files.length > 0 ? About.licenceText(page.packageName, page.files[Math.max(0, file.currentIndex)] ?? "") : ""
                Accessible.name: i18nc("@info:whatsthis %1 is a package", "Licence text of %1", page.title)
            }
        }
        Kirigami.PlaceholderMessage {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: page.files.length === 0
            icon.name: "license"
            text: i18nc("@info:placeholder", "No licence text")
            explanation: i18nc("@info", "The package ships none. The licence above is the one its recipe records.")
        }
    }
}
