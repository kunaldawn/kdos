/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   Program.qml — a double-clicked Windows program, and what to use instead
 */

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami

import org.kdos.windowsprogram

Kirigami.ApplicationWindow {
    id: window

    title: i18nc("@title:window", "Windows Program")
    width: Kirigami.Units.gridUnit * 30
    height: Kirigami.Units.gridUnit * 20
    minimumWidth: Kirigami.Units.gridUnit * 18
    minimumHeight: Kirigami.Units.gridUnit * 14

    pageStack.globalToolBar.style: Kirigami.ApplicationHeaderStyle.None

    Connections {
        target: Advisor
        function onFinished(): void {
            window.close();
        }
    }

    pageStack.initialPage: Kirigami.ScrollablePage {
        ColumnLayout {
            spacing: Kirigami.Units.largeSpacing

            Kirigami.InlineMessage {
                Layout.fillWidth: true
                type: Kirigami.MessageType.Error
                visible: text.length > 0
                text: Advisor.problem
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: Kirigami.Units.largeSpacing

                Kirigami.Icon {
                    Layout.alignment: Qt.AlignTop
                    source: "application-x-ms-dos-executable"
                    implicitWidth: Kirigami.Units.iconSizes.large
                    implicitHeight: Kirigami.Units.iconSizes.large
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: Kirigami.Units.smallSpacing

                    Kirigami.Heading {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: Advisor.heading
                        textFormat: Text.PlainText
                    }
                    QQC2.Label {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: Advisor.text
                        textFormat: Text.PlainText
                    }
                    QQC2.Label {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        visible: text.length > 0
                        text: Advisor.note
                        textFormat: Text.PlainText
                    }
                }
            }

            QQC2.Button {
                Layout.alignment: Qt.AlignRight
                visible: text.length > 0
                text: Advisor.actionText
                icon.name: Advisor.actionIcon
                highlighted: true
                onClicked: Advisor.act()
            }

            Kirigami.Separator {
                Layout.fillWidth: true
            }

            QQC2.Label {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: Advisor.wine
                    ? i18nc("@info", "Wine can run this file. Some programs work well in it and some not at all. Run it only if you trust where it came from: it can read and change your files.")
                    : i18nc("@info", "Wine runs some Windows programs on KDOS. It is not installed. Once it is, double-clicking a file like this one runs it.")
            }
            QQC2.Button {
                Layout.alignment: Qt.AlignRight
                text: Advisor.wine ? i18nc("@action:button", "Run with Wine") : i18nc("@action:button", "Find Wine in Discover")
                icon.name: Advisor.wine ? "system-run" : "plasmadiscover"
                onClicked: Advisor.useWine()
            }
        }
    }
}
