/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   ItemsPage.qml — whose files, and which of them
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami

import org.kdos.migrate

Kirigami.ScrollablePage {
    id: page

    title: i18nc("@title", "Choose What to Bring")

    footer: QQC2.ToolBar {
        position: QQC2.ToolBar.Footer
        contentItem: RowLayout {
            spacing: Kirigami.Units.largeSpacing

            QQC2.Label {
                Layout.fillWidth: true
                Layout.leftMargin: Kirigami.Units.largeSpacing
                elide: Text.ElideRight
                text: Migrator.sizeText
            }
            QQC2.Button {
                text: i18nc("@action:button", "Back")
                icon.name: "go-previous"
                onClicked: Migrator.startOver()
            }
            QQC2.Button {
                text: i18nc("@action:button", "Copy")
                icon.name: "edit-copy"
                enabled: !Migrator.counting && Migrator.fits && Migrator.anyChecked
                onClicked: Migrator.start()
            }
        }
    }

    ColumnLayout {
        spacing: Kirigami.Units.largeSpacing

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            type: Kirigami.MessageType.Warning
            visible: !Migrator.counting && !Migrator.fits
            text: i18nc("@info", "There is not enough room on this computer for all of this. Leave something out.")
        }
        Kirigami.InlineMessage {
            Layout.fillWidth: true
            type: Kirigami.MessageType.Warning
            visible: Migrator.live
            text: i18nc("@info", "KDOS is running from its installation medium. Unless its changes are kept, what you copy is gone when you shut down.")
        }
        Kirigami.InlineMessage {
            Layout.fillWidth: true
            type: Kirigami.MessageType.Information
            visible: Migrator.hibernated
            text: i18nc("@info", "Windows was suspended to disk, not shut down. A file that was open in it may be older here than what you last saw. To be sure, restart Windows once and choose Shut down while holding Shift.")
        }

        RowLayout {
            Layout.fillWidth: true
            visible: Migrator.people.length > 1

            QQC2.Label {
                text: i18nc("@label:listbox a person's Windows account", "Files of:")
            }
            QQC2.ComboBox {
                Layout.fillWidth: true
                model: Migrator.people
                currentIndex: Migrator.person
                Accessible.name: i18nc("@label:listbox", "Windows account")
                onActivated: index => Migrator.person = index
            }
        }

        Repeater {
            model: Migrator.items

            delegate: QQC2.CheckDelegate {
                id: row

                required property var modelData

                Layout.fillWidth: true
                icon.name: modelData.icon
                text: modelData.name
                checked: modelData.checked
                onToggled: Migrator.setChecked(modelData.id, checked)
                Accessible.description: modelData.detail

                contentItem: RowLayout {
                    spacing: Kirigami.Units.largeSpacing

                    Kirigami.Icon {
                        source: row.icon.name
                        implicitWidth: Kirigami.Units.iconSizes.smallMedium
                        implicitHeight: Kirigami.Units.iconSizes.smallMedium
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0

                        QQC2.Label {
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                            text: row.text
                        }
                        QQC2.Label {
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            font: Kirigami.Theme.smallFont
                            text: row.modelData.detail
                        }
                    }
                }
            }
        }

        Kirigami.Heading {
            Layout.fillWidth: true
            Layout.topMargin: Kirigami.Units.largeSpacing
            level: 3
            visible: Migrator.networks.length > 0
            text: i18nc("@title:group", "Wi-Fi networks Windows knew")
        }
        QQC2.Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            visible: Migrator.networks.length > 0
            text: i18nc("@info %1 is a list of network names", "%1. Their passwords cannot be read, because Windows encrypts them: type each one when you join that network here.", Migrator.networks.join(", "))
            textFormat: Text.PlainText
        }
    }
}
