/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   Encrypted DNS — who answers this computer's name lookups
 *
 * THE COST IS ON THE PAGE BESIDE THE CHOICE. With a service chosen there is
 * no way back to the network's servers by itself, so a network that wants a
 * sign-in first answers nothing, and a person who was not told turns the
 * network off instead of this.
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kcmutils as KCM
import org.kde.kirigami as Kirigami

KCM.SimpleKCM {
    id: root

    readonly property var controller: kcm.controller

    implicitWidth: Kirigami.Units.gridUnit * 36
    implicitHeight: Kirigami.Units.gridUnit * 30

    ColumnLayout {
        spacing: Kirigami.Units.largeSpacing

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            type: Kirigami.MessageType.Error
            text: root.controller.errorMessage
            visible: text.length > 0
            showCloseButton: true
            onVisibleChanged: {
                if (!visible) {
                    root.controller.dismissError();
                }
            }
        }

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            type: Kirigami.MessageType.Information
            text: root.controller.readOnlyReason
            visible: text.length > 0
        }

        QQC2.Label {
            Layout.fillWidth: true
            visible: root.controller.available
            wrapMode: Text.Wrap
            text: i18ndc("kdos-kcm-firewall", "@info", "Before this computer opens a site it asks a DNS server for the site's address, in the clear: the network, and whoever runs it, can read every name. With encrypted DNS the question goes over HTTPS to the service you choose, which then sees the names instead.")
        }

        Repeater {
            model: root.controller.available ? root.controller.choices : []

            delegate: ColumnLayout {
                id: row

                required property var modelData

                Layout.fillWidth: true
                spacing: 0

                QQC2.RadioButton {
                    id: button

                    Layout.fillWidth: true
                    text: row.modelData.name
                    checked: root.controller.provider === row.modelData.id
                    enabled: root.controller.canChange && !root.controller.applying
                    Accessible.description: row.modelData.description
                    onClicked: {
                        root.controller.provider = row.modelData.id;
                        checked = Qt.binding(() => root.controller.provider === row.modelData.id);
                    }
                }

                QQC2.Label {
                    Layout.fillWidth: true
                    leftPadding: button.indicator.width + button.spacing
                    wrapMode: Text.Wrap
                    font: Kirigami.Theme.smallFont
                    color: Kirigami.Theme.disabledTextColor
                    text: row.modelData.description
                    Accessible.ignored: true
                }
            }
        }

        QQC2.Label {
            Layout.fillWidth: true
            visible: root.controller.available
            wrapMode: Text.Wrap
            text: i18ndc("kdos-kcm-firewall", "@info", "A hotel, café or airport network with a sign-in page needs Off until you have signed in. If the chosen service cannot be reached, names do not resolve; the network's own servers are never used in its place.")
        }

        QQC2.Label {
            Layout.fillWidth: true
            visible: root.controller.available
            wrapMode: Text.Wrap
            font: Kirigami.Theme.smallFont
            color: Kirigami.Theme.disabledTextColor
            text: i18ndc("kdos-kcm-firewall", "@info", "Names ending in .local, the private domain your router announces (such as lan) and a VPN's own domains are still answered by the network or the VPN. A VPN that carries all traffic answers every name while it is connected.")
        }

        Kirigami.PlaceholderMessage {
            Layout.fillWidth: true
            Layout.topMargin: Kirigami.Units.gridUnit * 4
            visible: !root.controller.loading && !root.controller.available
            icon.name: "action-unavailable-symbolic"
            text: i18ndc("kdos-kcm-firewall", "@info", "Encrypted DNS cannot be turned on")
            explanation: root.controller.unavailableReason
            helpfulAction: Kirigami.Action {
                icon.name: "view-refresh"
                text: i18ndc("kdos-kcm-firewall", "@action:button", "Try Again")
                onTriggered: root.controller.load()
            }
        }
    }
}
