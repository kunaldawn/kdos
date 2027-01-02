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
 * The new box's name, the name people see, and its colour.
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

    signal goOn

    spacing: Kirigami.Units.largeSpacing

    Component.onCompleted: Qt.callLater(takeFocus)

    function takeFocus(): void {
        nameField.forceActiveFocus();
        nameField.selectAll();
    }

    Kirigami.FormLayout {
        Layout.fillWidth: true

        QQC2.TextField {
            id: nameField

            objectName: "boxName"
            Kirigami.FormData.label: i18nc("@label:textbox", "Name:")
            text: pane.draft.name
            maximumLength: 63
            inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
            Accessible.name: i18nc("@label:textbox", "Name of the box")
            Accessible.description: pane.draft.nameProblem
            onTextEdited: pane.draft.name = text
            onAccepted: pane.goOn()
        }
        QQC2.Label {
            Layout.fillWidth: true
            Layout.maximumWidth: Kirigami.Units.gridUnit * 24
            text: pane.draft.nameProblem !== "" ? pane.draft.nameProblem
                : i18nc("@info", "Letters, digits, dots, dashes and underscores. It cannot be changed later.")
            wrapMode: Text.Wrap
            font: Kirigami.Theme.smallFont
            color: pane.draft.nameProblem !== "" ? Kirigami.Theme.negativeTextColor : Kirigami.Theme.disabledTextColor
        }
        QQC2.TextField {
            Kirigami.FormData.label: i18nc("@label:textbox", "Shown as:")
            text: pane.draft.title
            placeholderText: pane.draft.name
            Accessible.name: i18nc("@label:textbox", "Shown name, optional")
            Accessible.description: pane.draft.titleProblem
            onTextEdited: pane.draft.title = text
            onAccepted: pane.goOn()
        }
        QQC2.Label {
            Layout.fillWidth: true
            Layout.maximumWidth: Kirigami.Units.gridUnit * 24
            text: pane.draft.titleProblem !== "" ? pane.draft.titleProblem
                : i18nc("@info", "Optional: any words, shown in lists in place of the name. It can be changed later.")
            wrapMode: Text.Wrap
            font: Kirigami.Theme.smallFont
            color: pane.draft.titleProblem !== "" ? Kirigami.Theme.negativeTextColor : Kirigami.Theme.disabledTextColor
        }
        AccentPicker {
            Kirigami.FormData.label: i18nc("@label", "Colour:")
            accents: Boxes.accents
            current: pane.draft.values.accent ?? "session"
            onPicked: accentId => pane.draft.values.accent = accentId
        }
        QQC2.Label {
            Layout.fillWidth: true
            Layout.maximumWidth: Kirigami.Units.gridUnit * 24
            text: i18nc("@info", "The box's windows wear this colour on their title bars, so they are told apart from the rest.")
            wrapMode: Text.Wrap
            font: Kirigami.Theme.smallFont
            color: Kirigami.Theme.disabledTextColor
        }
    }

    Kirigami.InlineMessage {
        objectName: "keptMessage"
        Layout.fillWidth: true
        visible: pane.draft.nameKept
        type: Kirigami.MessageType.Information
        text: i18nc("@info %1 box", "The settings of an earlier box named %1 are still here. You can make that box again as it was, with what it was made from and what it might reach. For a different box, choose another name.", pane.draft.name)
        actions: [
            Kirigami.Action {
                text: i18nc("@action:button", "Make That Box Again")
                icon.name: "edit-redo"
                onTriggered: pane.draft.createKept()
            }
        ]
    }
    Kirigami.InlineMessage {
        Layout.fillWidth: true
        visible: pane.draft.nameHasData && pane.draft.nameProblem === ""
        type: Kirigami.MessageType.Warning
        text: i18nc("@info %1 box", "A deleted box named %1 left files behind, and the new box takes them over. Choose another name to start empty.", pane.draft.name)
    }
}
