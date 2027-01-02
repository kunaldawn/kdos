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
 * Copies of what a pack box has written, and the way back to one. A box of
 * another kind says why it has none, rather than showing an empty list that
 * looks like one nobody has filled.
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kdos.boxes


ColumnLayout {
    id: pane

    readonly property bool possible: Boxes.snapshotsNote === ""
    readonly property string problem: Boxes.tagProblem(tag.text)

    spacing: Kirigami.Units.largeSpacing

    Component.onCompleted: if (possible) Boxes.loadSnapshots()

    Kirigami.PlaceholderMessage {
        objectName: "noSnapshots"
        Layout.fillWidth: true
        Layout.topMargin: Kirigami.Units.gridUnit * 2
        visible: !pane.possible
        icon.name: "view-history"
        text: i18nc("@info:placeholder", "No snapshots for this box")
        explanation: Boxes.snapshotsNote
    }

    QQC2.Label {
        Layout.fillWidth: true
        visible: pane.possible
        text: i18nc("@info", "A snapshot is a full copy of what the box has written. Take one before a change you may want to undo.")
        wrapMode: Text.Wrap
    }
    RowLayout {
        Layout.fillWidth: true
        visible: pane.possible

        QQC2.TextField {
            id: tag
            Layout.fillWidth: true
            enabled: !Boxes.busy
            maximumLength: 63
            placeholderText: i18nc("@info:placeholder", "Name (the date and time if empty)")
            Accessible.name: i18nc("@label:textbox", "Name of the snapshot")
            Accessible.description: pane.problem
            onAccepted: takeButton.clicked()
        }
        QQC2.Button {
            id: takeButton
            text: i18nc("@action:button", "Take Snapshot")
            icon.name: "list-add"
            enabled: !Boxes.busy && pane.problem === ""
            onClicked: {
                if (enabled) {
                    Boxes.takeSnapshot(tag.text);
                    tag.clear();
                }
            }
        }
    }
    QQC2.Label {
        Layout.fillWidth: true
        visible: pane.problem !== ""
        text: pane.problem
        wrapMode: Text.Wrap
        color: Kirigami.Theme.negativeTextColor
    }

    QQC2.ProgressBar {
        Layout.fillWidth: true
        visible: pane.possible && Boxes.snapshotsLoad === Boxes.Loading
        indeterminate: true
        Accessible.name: i18nc("@info:progress", "Reading the snapshots")
    }
    Kirigami.InlineMessage {
        Layout.fillWidth: true
        visible: pane.possible && Boxes.snapshotsLoad === Boxes.LoadFailed
        type: Kirigami.MessageType.Error
        text: i18nc("@info %1 error", "The snapshots could not be listed: %1", Boxes.asText(Boxes.snapshotsError))
        actions: [
            Kirigami.Action {
                text: i18nc("@action:button", "Try Again")
                icon.name: "view-refresh"
                onTriggered: Boxes.loadSnapshots()
            }
        ]
    }
    QQC2.Label {
        Layout.fillWidth: true
        visible: pane.possible && Boxes.snapshotsLoad === Boxes.Loaded && Boxes.snapshots.length === 0
        text: i18nc("@info", "No snapshot has been taken of this box.")
        wrapMode: Text.Wrap
        color: Kirigami.Theme.disabledTextColor
    }

    Repeater {
        model: pane.possible ? Boxes.snapshots : []

        delegate: RowLayout {
            id: row

            required property var modelData

            Layout.fillWidth: true
            spacing: Kirigami.Units.largeSpacing

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0

                QQC2.Label {
                    Layout.fillWidth: true
                    text: row.modelData.tag
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                }
                QQC2.Label {
                    Layout.fillWidth: true
                    text: i18nc("@info %1 date and time, %2 a size", "%1 · %2", row.modelData.when, row.modelData.size)
                    elide: Text.ElideRight
                    font: Kirigami.Theme.smallFont
                    color: Kirigami.Theme.disabledTextColor
                }
            }
            QQC2.Button {
                text: i18nc("@action:button", "Roll Back…")
                icon.name: "edit-undo"
                enabled: !Boxes.busy
                Accessible.name: i18nc("@action:button %1 a snapshot", "Roll back to %1", row.modelData.tag)
                onClicked: {
                    rollBackDialog.tag = row.modelData.tag;
                    rollBackDialog.open();
                }
            }
            QQC2.ToolButton {
                text: i18nc("@action:button %1 a snapshot", "Delete the snapshot %1", row.modelData.tag)
                icon.name: "edit-delete"
                display: QQC2.AbstractButton.IconOnly
                enabled: !Boxes.busy
                QQC2.ToolTip.text: i18nc("@info:tooltip", "Delete")
                QQC2.ToolTip.visible: hovered
                QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                onClicked: {
                    dropDialog.tag = row.modelData.tag;
                    dropDialog.open();
                }
            }
        }
    }

    Kirigami.PromptDialog {
        id: rollBackDialog

        property string tag

        objectName: "rollBackDialog"
        parent: pane.QQC2.Overlay.overlay
        title: i18nc("@title:window %1 a snapshot", "Roll Back to %1?", rollBackDialog.tag)
        subtitle: i18nc("@info", "The box stops, and everything written in it since is replaced by what the snapshot holds. Take a snapshot of it as it is now first if you may want that back.")
        dialogType: Kirigami.PromptDialog.Warning
        standardButtons: Kirigami.Dialog.NoButton
        customFooterActions: [
            Kirigami.Action {
                text: i18nc("@action:button", "Roll Back")
                icon.name: "edit-undo"
                onTriggered: {
                    rollBackDialog.close();
                    Boxes.rollBack(rollBackDialog.tag);
                }
            },
            Kirigami.Action {
                text: i18nc("@action:button", "Cancel")
                icon.name: "dialog-cancel"
                onTriggered: rollBackDialog.close()
            }
        ]
    }
    Kirigami.PromptDialog {
        id: dropDialog

        property string tag

        parent: pane.QQC2.Overlay.overlay
        title: i18nc("@title:window %1 a snapshot", "Delete the Snapshot %1?", dropDialog.tag)
        subtitle: i18nc("@info", "The box itself does not change, and there is no way back to this snapshot afterwards.")
        standardButtons: Kirigami.Dialog.NoButton
        customFooterActions: [
            Kirigami.Action {
                text: i18nc("@action:button", "Delete")
                icon.name: "edit-delete"
                onTriggered: {
                    dropDialog.close();
                    Boxes.deleteSnapshot(dropDialog.tag);
                }
            },
            Kirigami.Action {
                text: i18nc("@action:button", "Cancel")
                icon.name: "dialog-cancel"
                onTriggered: dropDialog.close()
            }
        ]
    }
}
