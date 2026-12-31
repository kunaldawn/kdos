/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   VolumePage.qml — which Windows volume, and its key when it has one
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami

import org.kdos.migrate

Kirigami.ScrollablePage {
    id: page

    title: i18nc("@title", "Choose the Windows Volume")

    actions: [
        Kirigami.Action {
            text: i18nc("@action:button", "Look Again")
            icon.name: "view-refresh"
            enabled: !Migrator.busy
            onTriggered: Migrator.refresh()
        }
    ]

    ColumnLayout {
        spacing: Kirigami.Units.largeSpacing

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            type: Kirigami.MessageType.Error
            visible: text.length > 0
            text: Migrator.problem
        }

        QQC2.Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: i18nc("@info", "Your files, bookmarks and Firefox profile are copied from Windows into your folders here. The Windows volume is opened so that it can only be read, and nothing on it changes.")
        }

        Repeater {
            model: Migrator.volumes

            delegate: Kirigami.AbstractCard {
                id: card

                required property var modelData

                Layout.fillWidth: true

                contentItem: GridLayout {
                    columns: 3
                    columnSpacing: Kirigami.Units.largeSpacing

                    Kirigami.Icon {
                        source: card.modelData.locked ? "drive-harddisk-encrypted" : "drive-harddisk"
                        implicitWidth: Kirigami.Units.iconSizes.medium
                        implicitHeight: Kirigami.Units.iconSizes.medium
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0

                        QQC2.Label {
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                            text: card.modelData.name
                            textFormat: Text.PlainText
                        }
                        QQC2.Label {
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                            font: Kirigami.Theme.smallFont
                            text: card.modelData.locked ? i18nc("@info %1 is a size and a disk", "%1, locked with BitLocker", card.modelData.detail) : card.modelData.detail
                            textFormat: Text.PlainText
                        }
                    }

                    QQC2.Button {
                        text: i18nc("@action:button", "Open")
                        icon.name: card.modelData.locked ? "unlock" : "document-open"
                        enabled: !Migrator.busy
                        visible: Migrator.keyDevice !== card.modelData.device
                        Accessible.name: i18nc("@action:button %1 is a disk volume", "Open %1", card.modelData.name)
                        onClicked: Migrator.openVolume(card.modelData.device)
                    }

                    ColumnLayout {
                        Layout.columnSpan: 3
                        Layout.fillWidth: true
                        visible: Migrator.keyDevice === card.modelData.device

                        QQC2.Label {
                            id: keyLabel
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            text: i18nc("@info", "Type the volume's BitLocker recovery key: 48 digits, which Microsoft keeps at account.microsoft.com/devices/recoverykey. A password set for the volume works too.")
                        }

                        RowLayout {
                            Layout.fillWidth: true

                            Kirigami.PasswordField {
                                id: key
                                Layout.fillWidth: true
                                Accessible.name: i18nc("@label:textbox", "BitLocker recovery key")
                                Accessible.description: keyLabel.text
                                onAccepted: unlock.clicked()
                                onVisibleChanged: if (visible) forceActiveFocus()

                                /* A key that failed is selected, so the next
                                 * one typed replaces it, not joins it. */
                                Connections {
                                    target: Migrator
                                    enabled: key.visible
                                    function onProblemChanged(): void {
                                        if (Migrator.problem.length > 0) {
                                            key.selectAll();
                                            key.forceActiveFocus();
                                        }
                                    }
                                }
                            }
                            QQC2.Button {
                                id: unlock
                                text: i18nc("@action:button", "Unlock")
                                icon.name: "unlock"
                                enabled: key.text.trim().length > 0 && !Migrator.busy
                                onClicked: if (enabled) Migrator.openVolume(card.modelData.device, key.text)
                            }
                            QQC2.Button {
                                text: i18nc("@action:button", "Cancel")
                                icon.name: "dialog-cancel"
                                onClicked: {
                                    key.clear();
                                    Migrator.forgetKey();
                                }
                            }
                        }
                    }
                }
            }
        }

        QQC2.BusyIndicator {
            Layout.alignment: Qt.AlignHCenter
            visible: Migrator.busy
            running: visible
            Accessible.name: i18nc("@info:progress", "Opening the volume")
        }

        Kirigami.PlaceholderMessage {
            Layout.fillWidth: true
            Layout.topMargin: Kirigami.Units.gridUnit * 3
            visible: Migrator.volumes.length === 0 && !Migrator.busy
            icon.name: "drive-harddisk"
            text: i18nc("@info", "No Windows volume was found")
            explanation: i18nc("@info", "If Windows is on another computer or disk, connect that disk with a USB adapter, or copy your files to a stick in Windows, then look again.")
        }
    }
}
