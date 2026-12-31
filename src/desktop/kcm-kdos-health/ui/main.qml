/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   Health — `kdos doctor`, a row per check, and `kdos hardware`, a row
 *   per device
 *
 * Laid out as kinfocenter's command-output pages are — loading, nothing to
 * show, the report; Check Again, Copy to Clipboard and a filter — with one
 * row per check instead of a block of text, so a check that needs attention
 * is marked in the negative colour and named as such to a screen reader.
 * The devices are the last section. When one lacks firmware, a message over
 * the list says how to get it, over a phone's connection when the machine
 * has none.
 * Save Bug Report writes `kdos report`'s redacted file and names it in a
 * message whose action opens its folder.
 * Check Again's shortcut is a key string, not a StandardKey: Kirigami's
 * tooltip prints the shortcut as text, and an enum prints as its number.
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kcmutils as KCM
import org.kde.kirigami as Kirigami

KCM.ScrollViewKCM {
    id: root

    readonly property var controller: kcm.controller
    readonly property bool hasReport: controller.ready && controller.error.length === 0 && controller.total > 0

    implicitWidth: Kirigami.Units.gridUnit * 36
    implicitHeight: Kirigami.Units.gridUnit * 30

    actions: [
        Kirigami.Action {
            icon.name: "view-refresh"
            text: i18ndc("kdos-kcm-health", "@action:button", "Check Again")
            enabled: root.controller.ready
            shortcut: "F5"
            onTriggered: root.controller.refresh()
        },
        Kirigami.Action {
            icon.name: "edit-copy-symbolic"
            text: i18ndc("kdos-kcm-health", "@action:button copies the report", "Copy to Clipboard")
            enabled: root.hasReport
            onTriggered: root.controller.copyToClipboard()
        },
        Kirigami.Action {
            icon.name: "tools-report-bug"
            text: i18ndc("kdos-kcm-health", "@action:button writes a file to attach to a bug report", "Save Bug Report")
            tooltip: i18ndc("kdos-kcm-health", "@info:tooltip", "Write one file for a bug report, with user names, the host name, network addresses and Wi-Fi names taken out")
            enabled: !root.controller.reporting
            onTriggered: root.controller.saveReport()
        }
    ]

    header: ColumnLayout {
        spacing: Kirigami.Units.smallSpacing
        visible: root.hasReport || bugReport.visible

        Kirigami.InlineMessage {
            id: bugReport

            Layout.fillWidth: true
            visible: root.controller.reporting || root.controller.reportPath.length > 0 || root.controller.reportError.length > 0
            type: root.controller.reportError.length > 0 ? Kirigami.MessageType.Error : Kirigami.MessageType.Information
            text: root.controller.reporting
                ? i18ndc("kdos-kcm-health", "@info", "Writing the bug report…")
                : root.controller.reportError.length > 0
                    ? i18ndc("kdos-kcm-health", "@info %1 is why", "The bug report could not be written: %1", root.controller.reportError)
                    : i18ndc("kdos-kcm-health", "@info %1 is a file path", "Bug report saved as %1. Read it before you attach it.", root.controller.reportPath)
            actions: [
                Kirigami.Action {
                    icon.name: "document-open-folder"
                    text: i18ndc("kdos-kcm-health", "@action:button", "Show in Folder")
                    visible: root.controller.reportPath.length > 0 && !root.controller.reporting
                    onTriggered: root.controller.showReport()
                }
            ]
        }

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: root.hasReport
            type: root.controller.warnings > 0 ? Kirigami.MessageType.Warning : Kirigami.MessageType.Positive
            text: root.controller.warnings > 0
                ? i18ndcp("kdos-kcm-health", "@info", "%1 check needs attention.", "%1 checks need attention.", root.controller.warnings)
                : root.controller.skipped > 0
                    ? i18ndcp("kdos-kcm-health", "@info", "Everything checked is fine; %1 item could not be checked on this machine.", "Everything checked is fine; %1 items could not be checked on this machine.", root.controller.skipped)
                    : i18ndc("kdos-kcm-health", "@info", "Everything checked is fine.")
        }

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: root.hasReport && root.controller.advice.length > 0
            type: Kirigami.MessageType.Information
            text: root.controller.advice
        }

        Kirigami.SearchField {
            id: filterField
            Layout.fillWidth: true
            visible: root.hasReport
            placeholderText: i18ndc("kdos-kcm-health", "@label placeholder", "Filter…")
            Accessible.name: i18ndc("kdos-kcm-health", "accessible name for the filter", "Filter the checks")
            Accessible.searchEdit: true
            onTextChanged: root.controller.filter = text
        }
    }

    view: ListView {
        id: list

        model: root.controller.checks
        activeFocusOnTab: true
        Accessible.name: i18ndc("kdos-kcm-health", "@label accessible name of the list", "Health checks")

        section.property: "section"
        section.delegate: Kirigami.ListSectionHeader {
            required property string section
            width: ListView.view.width
            text: section
        }

        delegate: QQC2.ItemDelegate {
            id: check

            required property string section
            required property string level
            required property string message

            readonly property bool failed: level === "warn"
            readonly property bool skipped: level === "skip"
            readonly property bool noted: level === "note"

            width: ListView.view.width
            hoverEnabled: false
            down: false

            Accessible.role: Accessible.ListItem
            Accessible.name: failed
                ? i18ndc("kdos-kcm-health", "@info accessible %1 is a check's message", "Needs attention: %1", message)
                : skipped
                    ? i18ndc("kdos-kcm-health", "@info accessible %1 is a check's message", "Not checked here: %1", message)
                : noted
                    ? i18ndc("kdos-kcm-health", "@info accessible %1 is a device and its state", "Note: %1", message)
                    : i18ndc("kdos-kcm-health", "@info accessible %1 is a check's message", "Passed: %1", message)

            contentItem: RowLayout {
                spacing: Kirigami.Units.largeSpacing

                Kirigami.Icon {
                    Layout.alignment: Qt.AlignTop
                    implicitWidth: Kirigami.Units.iconSizes.small
                    implicitHeight: Kirigami.Units.iconSizes.small
                    source: check.failed ? "data-error" : check.skipped || check.noted ? "data-information" : "data-success"
                    Accessible.ignored: true
                }

                Kirigami.SelectableLabel {
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    text: check.message
                    color: check.failed ? Kirigami.Theme.negativeTextColor
                        : check.skipped ? Kirigami.Theme.disabledTextColor
                        : Kirigami.Theme.textColor
                    Accessible.ignored: true
                }
            }
        }

        Kirigami.PlaceholderMessage {
            anchors.centerIn: parent
            width: parent.width - Kirigami.Units.gridUnit * 4
            visible: root.controller.ready && !root.hasReport
            icon.name: root.controller.error.length > 0 ? "action-unavailable-symbolic" : "edit-none"
            text: root.controller.error.length > 0
                ? root.controller.error
                : i18ndc("kdos-kcm-health", "@info", "kdos doctor reported no checks")
            explanation: root.controller.explanation
        }

        Kirigami.PlaceholderMessage {
            anchors.centerIn: parent
            width: parent.width - Kirigami.Units.gridUnit * 4
            visible: root.hasReport && list.count === 0
            icon.name: "edit-none"
            text: i18ndc("kdos-kcm-health", "@info", "No check matches the filter")
        }

        QQC2.BusyIndicator {
            id: busy

            /* Shown only after a moment, so a doctor that answers at once
             * does not flash a spinner. */
            property bool shown: false

            anchors.centerIn: parent
            running: shown && !root.controller.ready
            visible: running
            Accessible.name: i18ndc("kdos-kcm-health", "@info accessible name", "Running the checks")

            Timer {
                interval: Kirigami.Units.veryLongDuration
                running: !root.controller.ready
                onTriggered: busy.shown = true
            }

            Connections {
                target: root.controller
                function onReadyChanged() {
                    if (root.controller.ready) {
                        busy.shown = false;
                    }
                }
            }
        }
    }
}
