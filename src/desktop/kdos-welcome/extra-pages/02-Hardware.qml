/*
 * ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   02-Hardware.qml — does this computer work with KDOS
 *
 * On the live medium alone, straight after Accessibility: a person trying
 * KDOS on a laptop learns there, before installing, whether its Wi-Fi, sound
 * and camera work. An installed machine has the same list in Health, in
 * System Settings. Live is Welcome Center's argument, read as 35-Persist.qml
 * reads it.
 *
 * `kdos hardware --json` gives a `label`, a `name`, a `detail` sentence and
 * a `level` for each device: ok, note (works in part, or switched off), warn
 * (does not work) and skip (nothing measured says either way). The page
 * shows them as they come, what needs attention first, and never turns a
 * skip into a tick. `advice` is what to do about missing firmware, over a
 * phone's connection when the machine has none. The command exits 0 for
 * every report, since Run.qml is handed a failed command's error and not
 * its output.
 *
 * It asks as the session's user, who cannot read the kernel log, so a
 * device's own failed firmware request may be missing; the button runs the
 * same command as root in a terminal, where sudo asks for the password.
 * ---------------------------------
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami

import org.kde.plasma.welcome as Welcome

import "kdos" as Kdos
import "kdos/devices.js" as Devices

Welcome.ScrollablePage {
    id: page

    show: Qt.application.arguments.indexOf("--live-environment") >= 0

    heading: i18ndc("kdos-welcome", "@title:window", "This Computer")
    description: i18ndc("kdos-welcome", "@info:usagetip", "What KDOS found in this computer, and whether each part works. Nothing is sent anywhere.")

    Kdos.Run {
        id: run
    }

    property var report: null
    property bool asked: false
    property string failure: ""

    readonly property var devices: Devices.ordered(page.report)
    readonly property int faults: Devices.count(page.report, "warn")
    readonly property string advice: page.report !== null && typeof page.report.advice === "string" ? page.report.advice : ""

    function refresh(): void {
        run.json(["kdos", "hardware", "--json"], (code, value) => {
            page.report = value !== null && Array.isArray(value.devices) ? value : null;
            page.asked = true;
        });
    }

    Component.onCompleted: refresh()

    view: Kdos.Flick {
        Kirigami.InlineMessage {
            Layout.fillWidth: true
            type: Kirigami.MessageType.Error
            visible: page.failure.length > 0
            text: page.failure
            showCloseButton: true
            onVisibleChanged: if (!visible) page.failure = ""
        }

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: page.asked
            type: page.report === null || page.faults > 0 ? Kirigami.MessageType.Warning : Kirigami.MessageType.Positive
            text: page.report === null
                ? i18ndc("kdos-welcome", "@info", "The devices of this computer could not be read.")
                : page.faults > 0
                ? i18ndcp("kdos-welcome", "@info", "%1 device needs attention.", "%1 devices need attention.", page.faults)
                : i18ndc("kdos-welcome", "@info", "No fault was found.")
        }

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: page.advice.length > 0
            type: Kirigami.MessageType.Information
            text: page.advice
        }

        Repeater {
            model: page.devices

            delegate: RowLayout {
                id: device

                required property var modelData

                readonly property string level: modelData.level
                readonly property string standing: level === "ok"
                    ? i18ndc("kdos-welcome", "@info the state of a device", "Works")
                    : level === "warn"
                    ? i18ndc("kdos-welcome", "@info the state of a device", "Needs attention")
                    : level === "note"
                    ? i18ndc("kdos-welcome", "@info the state of a device", "Note")
                    : i18ndc("kdos-welcome", "@info the state of a device", "Not checked")

                Layout.fillWidth: true
                spacing: Kirigami.Units.largeSpacing

                Accessible.role: Accessible.ListItem
                Accessible.name: i18ndc("kdos-welcome", "@info %1 a kind of device, %2 its state, %3 its name, %4 a sentence", "%1: %2. %3. %4", modelData.label, standing, modelData.name, modelData.detail)

                Kirigami.Icon {
                    Layout.alignment: Qt.AlignTop
                    implicitWidth: Kirigami.Units.iconSizes.smallMedium
                    implicitHeight: Kirigami.Units.iconSizes.smallMedium
                    source: device.level === "warn" ? "data-error" : device.level === "ok" ? "data-success" : "data-information"
                    Accessible.ignored: true
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0

                    QQC2.Label {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        textFormat: Text.PlainText
                        font.bold: true
                        color: device.level === "warn" ? Kirigami.Theme.negativeTextColor : Kirigami.Theme.textColor
                        text: i18ndc("kdos-welcome", "@title %1 a kind of device, %2 its state", "%1: %2", device.modelData.label, device.standing)
                        Accessible.ignored: true
                    }
                    QQC2.Label {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        textFormat: Text.PlainText
                        text: i18ndc("kdos-welcome", "@info %1 a device's name, %2 a sentence about its state", "%1. %2", device.modelData.name, device.modelData.detail)
                        Accessible.ignored: true
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Kirigami.Units.smallSpacing

            QQC2.Button {
                text: i18ndc("kdos-welcome", "@action:button", "Check Again")
                icon.name: "view-refresh"
                enabled: !run.busy
                onClicked: page.refresh()
            }
            QQC2.Button {
                text: i18ndc("kdos-welcome", "@action:button runs the check as root in a terminal", "Check with the Kernel Log")
                icon.name: "utilities-terminal"
                onClicked: run.launch(["konsole", "--hold", "-e", "sudo", "kdos", "hardware"], (code, text) => page.failure = text)
            }
        }
    }
}
