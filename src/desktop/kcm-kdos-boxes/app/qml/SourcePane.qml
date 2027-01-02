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
 * What a new box starts from. Each choice opens its own detail under it.
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Dialogs as QtDialogs
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kdos.boxes

ColumnLayout {
    id: pane

    required property NewBox draft

    spacing: Kirigami.Units.smallSpacing

    Component.onCompleted: Qt.callLater(takeFocus)

    function takeFocus(): void {
        distributionChoice.forceActiveFocus();
    }

    /* A radio button under which its detail is shown. Chosen in
     * onCheckedChanged, which a screen reader's Toggle action reaches too. */
    component Choice: QQC2.RadioButton {
        required property int source

        Layout.fillWidth: true
        checked: pane.draft.source === source
        onCheckedChanged: if (checked) pane.draft.source = source
    }
    component Detail: QQC2.Label {
        Layout.fillWidth: true
        Layout.leftMargin: Kirigami.Units.gridUnit * 1.5
        Layout.bottomMargin: Kirigami.Units.smallSpacing
        wrapMode: Text.Wrap
        color: Kirigami.Theme.disabledTextColor
    }

    Kirigami.InlineMessage {
        Layout.fillWidth: true
        visible: pane.draft.basesError !== ""
        type: Kirigami.MessageType.Warning
        text: i18nc("@info %1 error", "What is offered here may be incomplete: %1", Boxes.asText(pane.draft.basesError))
    }

    QQC2.ButtonGroup {
        id: sources
    }
    QQC2.ButtonGroup {
        id: distributions
    }

    Choice {
        id: distributionChoice
        QQC2.ButtonGroup.group: sources
        source: NewBox.Distribution
        text: i18nc("@option:radio", "A Linux distribution")
    }
    Detail {
        text: i18nc("@info", "A whole system beside this one, with its own package manager. Most boxes start here.")
    }
    QQC2.ProgressBar {
        Layout.fillWidth: true
        Layout.leftMargin: Kirigami.Units.gridUnit * 1.5
        visible: !pane.draft.loaded
        indeterminate: true
        Accessible.name: i18nc("@info:progress", "Reading what a box can start from")
    }
    Repeater {
        model: pane.draft.source === NewBox.Distribution ? pane.draft.distributions : []

        delegate: RowLayout {
            id: distribution

            required property var modelData

            Layout.fillWidth: true
            Layout.leftMargin: Kirigami.Units.gridUnit * 1.5
            spacing: Kirigami.Units.largeSpacing

            QQC2.RadioButton {
                QQC2.ButtonGroup.group: distributions
                Layout.fillWidth: true
                text: distribution.modelData.title
                checked: pane.draft.distribution === distribution.modelData.id
                Accessible.description: distribution.modelData.size
                onCheckedChanged: if (checked) pane.draft.distribution = distribution.modelData.id
            }
            QQC2.Label {
                text: distribution.modelData.size
                color: Kirigami.Theme.disabledTextColor
                Accessible.ignored: true
            }
        }
    }
    Detail {
        visible: pane.draft.loaded && pane.draft.distributions.length === 0
        text: i18nc("@info", "The list of distributions could not be read. An image can be named below.")
    }

    Choice {
        QQC2.ButtonGroup.group: sources
        source: NewBox.Software
        enabled: pane.draft.boxes.length > 0
        text: i18nc("@option:radio", "The same software as another box")
    }
    Detail {
        text: pane.draft.boxes.length > 0 ? i18nc("@info", "A fresh box made of the same system. What was installed or written in the other one is not in it.")
            : i18nc("@info", "There is no other box to take it from.")
    }
    QQC2.ComboBox {
        id: softwareBox
        Layout.leftMargin: Kirigami.Units.gridUnit * 1.5
        Layout.fillWidth: true
        Layout.maximumWidth: Kirigami.Units.gridUnit * 20
        visible: pane.draft.source === NewBox.Software
        wheelEnabled: false
        textRole: "title"
        valueRole: "name"
        model: pane.draft.boxes
        currentIndex: count > 0 ? indexOfValue(pane.draft.fromBox) : -1
        Accessible.name: i18nc("@label:listbox", "Box to take the software of")
        onActivated: pane.draft.fromBox = currentValue
    }

    Choice {
        QQC2.ButtonGroup.group: sources
        source: NewBox.Clone
        enabled: pane.draft.wholeBoxes.length > 0
        text: i18nc("@option:radio", "A full copy of a box")
    }
    Detail {
        text: pane.draft.wholeBoxes.length > 0 ? i18nc("@info", "With everything written in it, and its settings. A home folder of its own is not copied.")
            : i18nc("@info", "Only a box made from a pack can be copied whole, and there is none.")
    }
    QQC2.ComboBox {
        Layout.leftMargin: Kirigami.Units.gridUnit * 1.5
        Layout.fillWidth: true
        Layout.maximumWidth: Kirigami.Units.gridUnit * 20
        visible: pane.draft.source === NewBox.Clone
        wheelEnabled: false
        textRole: "title"
        valueRole: "name"
        model: pane.draft.wholeBoxes
        currentIndex: count > 0 ? indexOfValue(pane.draft.fromBox) : -1
        Accessible.name: i18nc("@label:listbox", "Box to copy")
        onActivated: pane.draft.fromBox = currentValue
    }

    Choice {
        QQC2.ButtonGroup.group: sources
        source: NewBox.File
        text: i18nc("@option:radio", "A .kpack file")
    }
    Detail {
        text: i18nc("@info", "A box somebody froze into a file, from this computer or another.")
    }
    RowLayout {
        Layout.fillWidth: true
        Layout.leftMargin: Kirigami.Units.gridUnit * 1.5
        visible: pane.draft.source === NewBox.File

        QQC2.Button {
            text: i18nc("@action:button", "Choose File…")
            icon.name: "document-open"
            Accessible.description: pane.draft.file
            onClicked: fileDialog.open()
        }
        QQC2.Label {
            Layout.fillWidth: true
            text: pane.draft.file !== "" ? pane.draft.file : i18nc("@info", "No file chosen")
            textFormat: Text.PlainText
            elide: Text.ElideMiddle
        }
    }

    Choice {
        QQC2.ButtonGroup.group: sources
        source: NewBox.Image
        text: i18nc("@option:radio", "An image from a registry")
    }
    Detail {
        text: i18nc("@info", "Advanced: any container image, by its full reference.")
    }
    QQC2.TextField {
        Layout.leftMargin: Kirigami.Units.gridUnit * 1.5
        Layout.fillWidth: true
        visible: pane.draft.source === NewBox.Image
        text: pane.draft.image
        placeholderText: "docker.io/library/debian:13"
        inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
        Accessible.name: i18nc("@label:textbox", "Image reference")
        Accessible.description: pane.draft.source === NewBox.Image ? pane.draft.sourceProblem : ""
        onTextEdited: pane.draft.image = text
    }
    QQC2.Label {
        Layout.fillWidth: true
        Layout.leftMargin: Kirigami.Units.gridUnit * 1.5
        visible: text !== ""
        text: pane.draft.sourceProblem
        wrapMode: Text.Wrap
        color: Kirigami.Theme.negativeTextColor
    }

    QtDialogs.FileDialog {
        id: fileDialog
        title: i18nc("@title:window", "Choose a Pack File")
        nameFilters: [i18nc("@item:inlistbox file type", "KDOS packs (*.kpack)")]
        onAccepted: pane.draft.chooseFile(selectedFile)
    }
}
