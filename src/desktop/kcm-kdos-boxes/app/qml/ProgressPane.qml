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
 * A box being made, and how it went.
 *
 * NO PERCENTAGE. podman says when a part of a download begins and never how
 * many there are, so the bar only moves; a number here would be invented.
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
    readonly property CreateJob job: draft.job
    readonly property bool failed: job.state === CreateJob.Failed
    readonly property bool done: job.state === CreateJob.Succeeded
    property bool showLog: false

    signal followed(action: string)
    signal leaveRequested
    signal boxOpened(box: string, tab: int, terminal: bool)

    spacing: Kirigami.Units.largeSpacing

    Component.onCompleted: Qt.callLater(takeFocus)

    function takeFocus(): void {
        cancelButton.forceActiveFocus();
    }

    Connections {
        target: pane.job
        function onStateChanged(): void {
            if (pane.failed) {
                heading.Accessible.announce(pane.job.errorTitle + ". " + pane.job.errorText);
                failedButton.forceActiveFocus();
            } else if (pane.done) {
                heading.Accessible.announce(heading.text);
                terminalButton.forceActiveFocus();
            }
        }
    }

    Kirigami.Heading {
        id: heading
        Layout.fillWidth: true
        text: pane.failed ? pane.job.errorTitle
            : pane.done ? i18nc("@title %1 box", "%1 Is Ready", pane.job.box)
            : i18nc("@title %1 box", "Making %1", pane.job.box)
        wrapMode: Text.Wrap
    }

    // ── while it runs ─────────────────────────────────────────────────────
    QQC2.ProgressBar {
        Layout.fillWidth: true
        visible: pane.job.active
        indeterminate: true
        Accessible.name: pane.job.headline
        Accessible.description: pane.job.detail
    }
    QQC2.Label {
        id: headline
        objectName: "headline"
        Layout.fillWidth: true
        visible: text !== ""
        text: pane.job.headline
        wrapMode: Text.Wrap
        onTextChanged: if (headline.text !== "") headline.Accessible.announce(headline.text)
    }
    /* Kept in place while empty, so what stands under it does not jump. */
    QQC2.Label {
        objectName: "detail"
        Layout.fillWidth: true
        visible: pane.job.active
        text: pane.job.detail
        textFormat: Text.PlainText
        elide: Text.ElideRight
        color: Kirigami.Theme.disabledTextColor
    }

    // ── how it went ───────────────────────────────────────────────────────
    QQC2.Label {
        Layout.fillWidth: true
        visible: pane.failed
        text: pane.job.errorText
        wrapMode: Text.Wrap
    }
    Kirigami.SelectableLabel {
        Layout.fillWidth: true
        visible: pane.failed && text !== ""
        text: pane.job.errorDetail
        textFormat: Text.PlainText
        wrapMode: Text.Wrap
        color: Kirigami.Theme.disabledTextColor
        Accessible.name: i18nc("@info:whatsthis %1 the command's own words", "What the command said: %1", text)
    }
    QQC2.Label {
        Layout.fillWidth: true
        visible: pane.done
        text: i18nc("@info", "Install software in it, then choose which of its applications are in the menu. A terminal in it works like one on that system.")
        wrapMode: Text.Wrap
    }

    ColumnLayout {
        Layout.fillWidth: true
        spacing: Kirigami.Units.smallSpacing

        Repeater {
            model: pane.job.stages

            delegate: RowLayout {
                id: stage

                required property var modelData
                readonly property bool now: modelData.state === "current"

                spacing: Kirigami.Units.smallSpacing
                Accessible.role: Accessible.StaticText
                Accessible.name: modelData.state === "done" ? i18nc("@info %1 a step", "Done: %1", modelData.text)
                    : now && pane.failed ? i18nc("@info %1 a step", "Stopped at: %1", modelData.text)
                    : now ? i18nc("@info %1 a step", "Now: %1", modelData.text)
                    : i18nc("@info %1 a step", "Not yet: %1", modelData.text)

                Kirigami.Icon {
                    implicitWidth: Kirigami.Units.iconSizes.small
                    implicitHeight: Kirigami.Units.iconSizes.small
                    source: stage.modelData.state === "done" ? "dialog-ok-apply"
                        : stage.now && pane.failed ? "dialog-error"
                        : stage.now ? "go-next" : "media-playback-pause"
                }
                QQC2.Label {
                    text: stage.modelData.text
                    font.bold: stage.now
                    color: stage.modelData.state === "waiting" ? Kirigami.Theme.disabledTextColor : Kirigami.Theme.textColor
                    Accessible.ignored: true
                }
            }
        }
    }

    Kirigami.InlineMessage {
        Layout.fillWidth: true
        visible: pane.draft.removeProblem !== ""
        type: Kirigami.MessageType.Error
        text: Boxes.asText(pane.draft.removeProblem)
    }

    Flow {
        Layout.fillWidth: true
        spacing: Kirigami.Units.smallSpacing

        QQC2.Button {
            id: cancelButton
            visible: pane.job.active
            enabled: pane.job.state === CreateJob.Running
            text: i18nc("@action:button", "Cancel")
            icon.name: "dialog-cancel"
            Accessible.description: i18nc("@info:whatsthis", "Stops, and takes away what was made so far.")
            onClicked: pane.job.cancel()
        }

        QQC2.Button {
            id: failedButton
            objectName: "failedButton"
            visible: pane.failed
            enabled: !pane.draft.removing
            text: pane.job.errorActionText
            highlighted: true
            onClicked: pane.followed(pane.job.errorAction)
        }
        QQC2.Button {
            visible: pane.job.leftBox
            enabled: !pane.draft.removing
            text: i18nc("@action:button", "Remove the Box")
            icon.name: "edit-delete"
            onClicked: pane.draft.removeLeft()
        }
        QQC2.Button {
            visible: pane.failed && pane.job.errorAction !== ""
            enabled: !pane.draft.removing
            text: i18nc("@action:button", "Close")
            icon.name: "dialog-close"
            onClicked: pane.leaveRequested()
        }

        QQC2.Button {
            id: terminalButton
            visible: pane.done
            text: i18nc("@action:button", "Open Terminal")
            icon.name: "utilities-terminal"
            onClicked: pane.boxOpened(pane.job.box, 0, true)
        }
        QQC2.Button {
            visible: pane.done
            text: i18nc("@action:button", "Install Packages…")
            icon.name: "install"
            onClicked: pane.boxOpened(pane.job.box, 2, false)
        }
        QQC2.Button {
            visible: pane.done
            text: i18nc("@action:button", "Add Applications to the Menu…")
            icon.name: "applications-other"
            onClicked: pane.boxOpened(pane.job.box, 1, false)
        }
        QQC2.Button {
            visible: pane.done
            text: i18nc("@action:button", "Close")
            icon.name: "dialog-close"
            onClicked: pane.boxOpened(pane.job.box, 0, false)
        }

        QQC2.Button {
            visible: pane.job.log !== ""
            checkable: true
            checked: pane.showLog
            text: checked ? i18nc("@action:button", "Hide Log") : i18nc("@action:button", "Show Log")
            icon.name: "view-list-text"
            onCheckedChanged: pane.showLog = checked
        }
    }

    QQC2.ScrollView {
        Layout.fillWidth: true
        Layout.preferredHeight: Kirigami.Units.gridUnit * 14
        visible: pane.showLog && pane.job.log !== ""

        QQC2.TextArea {
            readOnly: true
            text: pane.showLog ? pane.job.log : ""
            textFormat: TextEdit.PlainText
            wrapMode: TextEdit.WrapAnywhere
            font: Kirigami.Theme.fixedWidthFont
            Accessible.name: i18nc("@label:textbox", "Log")
            onTextChanged: cursorPosition = length
        }
    }
}
