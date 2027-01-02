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
 * Every box, in two sections: those the person made, and those an installed
 * application runs in.
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kirigami.delegates as KD
import org.kdos.boxes

Kirigami.ScrollablePage {
    id: page

    signal newRequested
    signal boxChosen(box: string)

    title: i18nc("@title", "Boxes")

    actions: [
        Kirigami.Action {
            id: newAction
            text: i18nc("@action:button", "New Box…")
            icon.name: "list-add"
            shortcut: StandardKey.New
            onTriggered: page.newRequested()
        },
        Kirigami.Action {
            text: i18nc("@action:button", "Refresh")
            icon.name: "view-refresh"
            displayHint: Kirigami.DisplayHint.AlwaysHide
            shortcut: StandardKey.Refresh
            onTriggered: Boxes.refresh()
        }
    ]

    header: ColumnLayout {
        spacing: 0

        /* A listing that fails after a good one leaves the last rows on
         * screen, so the error stands above them; with no rows the
         * placeholder says it. */
        Kirigami.InlineMessage {
            Layout.fillWidth: true
            position: Kirigami.InlineMessage.Position.Header
            type: Kirigami.MessageType.Error
            text: i18nc("@info %1 error", "The boxes could not be listed again, so their states may be out of date: %1", Boxes.asText(Boxes.listError))
            visible: Boxes.listError !== "" && Boxes.total > 0
        }
        /* What is said about a box belongs to its page; with none open it
         * is said here, a box that was just deleted among it. */
        Kirigami.InlineMessage {
            Layout.fillWidth: true
            position: Kirigami.InlineMessage.Position.Header
            type: Boxes.messageType
            text: Boxes.asText(Boxes.message)
            visible: Boxes.message !== "" && Boxes.currentBox === ""
            showCloseButton: true
            onVisibleChanged: if (!visible && Boxes.currentBox === "") Boxes.dismissMessage()
        }
        /* The back button leaves the steps while the box is made. */
        Kirigami.InlineMessage {
            id: makingMessage

            readonly property CreateJob job: Boxes.newBox.job

            objectName: "makingMessage"
            Layout.fillWidth: true
            position: Kirigami.InlineMessage.Position.Header
            visible: job.state !== CreateJob.Idle
            type: job.state === CreateJob.Failed ? Kirigami.MessageType.Error
                : job.state === CreateJob.Succeeded ? Kirigami.MessageType.Positive
                : Kirigami.MessageType.Information
            text: job.state === CreateJob.Failed ? i18nc("@info %1 what went wrong, %2 why", "%1. %2", job.errorTitle, job.errorText)
                : job.state === CreateJob.Succeeded ? i18nc("@info %1 box", "%1 is ready to use.", job.box)
                : i18nc("@info %1 box, %2 what is happening", "Making %1. %2", job.box, job.headline)
            actions: [
                Kirigami.Action {
                    text: i18nc("@action:button", "Show")
                    icon.name: "go-next"
                    onTriggered: page.newRequested()
                }
            ]
        }
        Kirigami.SearchField {
            Layout.fillWidth: true
            Layout.margins: Kirigami.Units.smallSpacing
            visible: Boxes.total > 0
            Accessible.name: i18nc("@label:textbox", "Search boxes")
            KeyNavigation.down: view
            onTextChanged: Boxes.list.search = text
        }
    }

    ListView {
        id: view

        objectName: "boxList"
        Accessible.role: Accessible.List
        Accessible.name: i18nc("@label list of boxes", "Boxes")
        currentIndex: -1
        model: Boxes.list

        section.property: "section"
        section.delegate: Kirigami.ListSectionHeader {
            required property string section
            width: ListView.view.width
            text: section
        }

        delegate: KD.SubtitleDelegate {
            id: row

            required property int index
            required property string name
            required property var model
            readonly property string decoration: model.decoration

            width: ListView.view.width
            text: model.display
            subtitle: model.subtitle
            /* The page's shield says what a box may do; a list of boxes
             * says what they are. */
            icon.name: decoration === "preferences-security" ? "preferences-virtualization-container" : decoration
            highlighted: name === Boxes.currentBox
            Accessible.name: text
            Accessible.description: subtitle
            onClicked: {
                view.currentIndex = index;
                page.boxChosen(name);
            }
        }

        Kirigami.PlaceholderMessage {
            objectName: "emptyMessage"
            anchors.centerIn: parent
            width: parent.width - Kirigami.Units.gridUnit * 2
            visible: view.count === 0
            icon.name: Boxes.listError !== "" ? "dialog-error" : "preferences-virtualization-container"
            text: !Boxes.loaded ? i18nc("@info:placeholder", "Reading the boxes…")
                : Boxes.listError !== "" ? i18nc("@info:placeholder", "The boxes could not be listed")
                : Boxes.total > 0 ? i18nc("@info:placeholder", "No box matches")
                : i18nc("@info:placeholder", "No boxes yet")
            explanation: Boxes.listError !== "" ? Boxes.asText(Boxes.listError)
                : Boxes.loaded && Boxes.total === 0 ? i18nc("@info", "A box holds other software, such as a whole Debian or Fedora, beside this system and apart from it. Its programs open in windows of their own.")
                : ""
            helpfulAction: !Boxes.loaded ? null
                : Boxes.listError !== "" ? retryAction
                : Boxes.total === 0 ? newAction : null
        }
    }

    Kirigami.Action {
        id: retryAction
        text: i18nc("@action:button", "Try Again")
        icon.name: "view-refresh"
        onTriggered: Boxes.refresh()
    }
}
