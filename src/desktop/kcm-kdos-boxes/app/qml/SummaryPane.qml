/*
 * ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   KD's Homebrew Linux Distro
 * ---------------------------------
 *
 * What pressing Create does, as kdos-box answers it, before anything is
 * written or fetched.
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kdos.boxes


ColumnLayout {
    id: pane

    required property NewBox draft
    readonly property var problem: draft.checkProblem

    signal followed(action: string)

    spacing: Kirigami.Units.largeSpacing

    Component.onCompleted: Qt.callLater(takeFocus)

    function takeFocus(): void {
        facts.forceActiveFocus();
    }

    ColumnLayout {
        Layout.fillWidth: true
        visible: pane.draft.checking

        QQC2.ProgressBar {
            Layout.fillWidth: true
            indeterminate: true
            Accessible.name: checkingLabel.text
        }
        QQC2.Label {
            id: checkingLabel
            Layout.fillWidth: true
            text: i18nc("@info:progress", "Checking…")
        }
    }

    Kirigami.InlineMessage {
        objectName: "checkProblem"
        Layout.fillWidth: true
        visible: pane.problem.title !== undefined
        type: Kirigami.MessageType.Error
        text: i18nc("@info %1 what is wrong, %2 what to do, %3 the command's own words", "%1. %2 (%3)", pane.problem.title ?? "", pane.problem.text ?? "", Boxes.asText(pane.problem.detail ?? ""))
        onVisibleChanged: if (visible) Accessible.announce(text)
        actions: [
            Kirigami.Action {
                text: pane.problem.actionText ?? ""
                onTriggered: pane.followed(pane.problem.action ?? "")
            }
        ]
    }
    Kirigami.InlineMessage {
        objectName: "offlineMessage"
        Layout.fillWidth: true
        visible: pane.draft.checked && pane.draft.pull && !pane.draft.online
        type: Kirigami.MessageType.Warning
        text: i18nc("@info", "This computer is offline, and the software has to be downloaded. Connect to a network to go on.")
        onVisibleChanged: if (visible) Accessible.announce(text)
        actions: [
            Kirigami.Action {
                text: i18nc("@action:button", "Look Again")
                icon.name: "view-refresh"
                onTriggered: pane.draft.retryOnline()
            }
        ]
    }

    Kirigami.FormLayout {
        id: facts

        Layout.fillWidth: true

        QQC2.Label {
            Kirigami.FormData.label: i18nc("@label", "Name:")
            text: pane.draft.title.trim() !== "" ? i18nc("@info %1 shown name, %2 name", "%1 (%2)", pane.draft.title.trim(), pane.draft.name) : pane.draft.name
            textFormat: Text.PlainText
        }
        QQC2.Label {
            Kirigami.FormData.label: i18nc("@label what a box is made from", "Made from:")
            Layout.fillWidth: true
            Layout.maximumWidth: Kirigami.Units.gridUnit * 22
            text: pane.draft.sourceText
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
        }
        QQC2.Label {
            Kirigami.FormData.label: i18nc("@label", "It may reach:")
            Layout.fillWidth: true
            Layout.maximumWidth: Kirigami.Units.gridUnit * 22
            text: pane.draft.reachText.join("\n")
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
        }
        QQC2.Label {
            Kirigami.FormData.label: i18nc("@label", "Download:")
            visible: text !== "" && pane.draft.source !== NewBox.File
            text: pane.draft.downloadText
        }
        QQC2.Label {
            Kirigami.FormData.label: i18nc("@label", "Free space:")
            visible: text !== ""
            text: pane.draft.checked ? pane.draft.freeText : ""
        }
    }

    Kirigami.InlineMessage {
        objectName: "unsignedMessage"
        Layout.fillWidth: true
        visible: pane.draft.checked && pane.draft.pull
        type: Kirigami.MessageType.Information
        text: i18nc("@info", "This software comes from its publisher's registry. KDOS has not signed it and cannot vouch for it.")
    }
    QQC2.Label {
        Layout.fillWidth: true
        visible: pane.draft.source === NewBox.File
        text: i18nc("@info", "The file's signature is checked when you press Create, and its pack stays in the pack store.")
        wrapMode: Text.Wrap
    }
}
