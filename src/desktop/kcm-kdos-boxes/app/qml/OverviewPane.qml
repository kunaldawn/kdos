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
 * What a box is and what runs it. Its limits are a link away, on the one page
 * that edits them.
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kdos.boxes


ColumnLayout {
    id: pane

    readonly property var box: Boxes.current
    readonly property bool running: box.running === true
    readonly property bool created: box.created === true
    readonly property bool unmanaged: box.unmanaged === true
    readonly property bool appBox: box.appBox === true
    /* Deleting an installed store application's settings would release the
     * image it was installed as. Once it is uninstalled, its settings and a
     * home folder of its own are what is left, and this is the last row that
     * can delete them. */
    readonly property bool dataCanGo: !unmanaged && !(appBox && box.lane === "store" && (created || box.appMissing !== true))

    spacing: Kirigami.Units.largeSpacing

    RowLayout {
        Layout.fillWidth: true
        spacing: Kirigami.Units.largeSpacing

        Kirigami.Icon {
            source: (pane.box.iconName ?? "preferences-security") === "preferences-security" ? "preferences-virtualization-container" : pane.box.iconName
            implicitWidth: Kirigami.Units.iconSizes.large
            implicitHeight: Kirigami.Units.iconSizes.large
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 0

            Kirigami.Heading {
                Layout.fillWidth: true
                text: pane.box.displayName ?? ""
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
            }
            QQC2.Label {
                Layout.fillWidth: true
                text: pane.box.stateText ?? ""
                wrapMode: Text.Wrap
            }
        }
    }

    Flow {
        Layout.fillWidth: true
        spacing: Kirigami.Units.smallSpacing

        QQC2.Button {
            visible: pane.created && !pane.running
            enabled: !Boxes.busy
            text: i18nc("@action:button", "Start")
            icon.name: "media-playback-start"
            onClicked: Boxes.startBox()
        }
        QQC2.Button {
            visible: pane.running
            enabled: !Boxes.busy
            text: i18nc("@action:button", "Stop")
            icon.name: "media-playback-stop"
            onClicked: Boxes.stopBox()
        }
        QQC2.Button {
            visible: pane.created
            text: i18nc("@action:button", "Open Terminal")
            icon.name: "utilities-terminal"
            Accessible.description: i18nc("@info:whatsthis", "Opens a terminal window with a shell inside the box.")
            onClicked: Boxes.openTerminal()
        }
        QQC2.Button {
            visible: !pane.unmanaged
            text: i18nc("@action:button", "Permissions…")
            icon.name: "preferences-security"
            Accessible.description: i18nc("@info:whatsthis", "Opens this box in System Settings, where what it may reach is set.")
            onClicked: Boxes.openPermissions()
        }
        QQC2.Button {
            visible: !pane.unmanaged
            enabled: !Boxes.busy
            text: i18nc("@action:button", "Change Shown Name…")
            icon.name: "edit-rename"
            onClicked: {
                titleField.text = pane.box.title ?? "";
                titleDialog.open();
            }
        }
        QQC2.Button {
            visible: pane.box.listed === true && pane.box.settingsNeeded !== true
            enabled: !Boxes.busy
            text: i18nc("@action:button", "Delete…")
            icon.name: "edit-delete"
            onClicked: {
                deleteData.checked = false;
                deleteDialog.open();
            }
        }
    }

    Kirigami.InlineMessage {
        Layout.fillWidth: true
        visible: pane.unmanaged
        type: Kirigami.MessageType.Information
        text: i18nc("@info", "This box was made outside KDOS, so it has no settings here and nothing limits what it may reach.")
    }
    Kirigami.InlineMessage {
        Layout.fillWidth: true
        visible: Boxes.loaded && pane.box.listed === false
        type: Kirigami.MessageType.Warning
        text: i18nc("@info", "There is no box of this name any more.")
    }
    Kirigami.InlineMessage {
        Layout.fillWidth: true
        visible: pane.box.listed === true && !pane.created
        type: Kirigami.MessageType.Information
        text: pane.box.appMissing === true && pane.box.appImage === true ? i18nc("@info", "Only its settings are here, and its application is not installed. Open its AppImage file again to install it, and this box is made with them.")
            : pane.box.appMissing === true ? i18nc("@info", "Only its settings are here, and its application is not installed. Installing it again in Discover makes this box with them.")
            : pane.appBox ? i18nc("@info", "Only its settings are here. It is made the next time its application starts.")
            : i18nc("@info", "Only its settings are here. Permissions can make it again from them.")
    }

    Kirigami.FormLayout {
        Layout.fillWidth: true

        Kirigami.SelectableLabel {
            Kirigami.FormData.label: i18nc("@label", "Name:")
            text: Boxes.currentBox
            font: Kirigami.Theme.fixedWidthFont
            Accessible.name: i18nc("@info:whatsthis %1 box name", "Box name: %1", text)
        }
        Kirigami.SelectableLabel {
            Kirigami.FormData.label: i18nc("@label what a box is made of", "Made of:")
            visible: text !== ""
            text: (pane.box.base ?? "").replace(/^(image|pack):/, "")
            font: Kirigami.Theme.fixedWidthFont
            Accessible.name: i18nc("@info:whatsthis %1 an image or a pack", "Made of: %1", text)
        }
        QQC2.Label {
            Kirigami.FormData.label: i18nc("@label", "Written:")
            visible: text !== ""
            text: pane.box.disk ?? ""
        }
        QQC2.Label {
            Kirigami.FormData.label: i18nc("@label", "In the menu:")
            visible: (pane.box.exports ?? []).length > 0
            Layout.maximumWidth: Kirigami.Units.gridUnit * 20
            text: (pane.box.exports ?? []).join(", ")
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
        }
    }

    Kirigami.Dialog {
        id: titleDialog

        parent: pane.QQC2.Overlay.overlay
        title: i18nc("@title:window", "Change the Shown Name")
        preferredWidth: Kirigami.Units.gridUnit * 22
        padding: Kirigami.Units.largeSpacing
        standardButtons: Kirigami.Dialog.NoButton
        customFooterActions: [
            Kirigami.Action {
                id: titleSave
                text: i18nc("@action:button", "Change")
                icon.name: "dialog-ok-apply"
                onTriggered: {
                    titleDialog.close();
                    Boxes.setBoxTitle(titleField.text);
                }
            },
            Kirigami.Action {
                text: i18nc("@action:button", "Cancel")
                icon.name: "dialog-cancel"
                onTriggered: titleDialog.close()
            }
        ]

        ColumnLayout {
            spacing: Kirigami.Units.smallSpacing

            QQC2.Label {
                Layout.fillWidth: true
                text: i18nc("@info %1 box name", "What this box is called in lists. Its own name stays %1. Leave it empty to show that.", Boxes.currentBox)
                wrapMode: Text.Wrap
            }
            QQC2.TextField {
                id: titleField
                Layout.fillWidth: true
                maximumLength: 40
                placeholderText: Boxes.currentBox
                Accessible.name: i18nc("@label:textbox", "Shown name")
                onAccepted: titleSave.trigger()
            }
        }
    }

    Kirigami.Dialog {
        id: deleteDialog

        objectName: "deleteDialog"
        parent: pane.QQC2.Overlay.overlay
        title: i18nc("@title:window %1 box", "Delete %1?", pane.box.displayName ?? "")
        preferredWidth: Kirigami.Units.gridUnit * 26
        padding: Kirigami.Units.largeSpacing
        standardButtons: Kirigami.Dialog.NoButton
        customFooterActions: [
            Kirigami.Action {
                text: i18nc("@action:button", "Delete")
                icon.name: "edit-delete"
                onTriggered: {
                    deleteDialog.close();
                    /* The tick outlives its box when the listing changes
                     * under the open dialog. */
                    Boxes.deleteBox(pane.dataCanGo && deleteData.checked);
                }
            },
            Kirigami.Action {
                text: i18nc("@action:button", "Cancel")
                icon.name: "dialog-cancel"
                onTriggered: deleteDialog.close()
            }
        ]

        ColumnLayout {
            spacing: Kirigami.Units.largeSpacing

            QQC2.Label {
                Layout.fillWidth: true
                visible: pane.running
                text: i18nc("@info", "It is running. Programs open in it are closed, and what they have not saved is lost.")
                wrapMode: Text.Wrap
            }
            QQC2.Label {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: !pane.created && pane.appBox && pane.box.appMissing !== true ? i18nc("@info", "Its settings are deleted. If its application is still installed, its box is made with the usual settings the next time it starts.")
                    : !pane.created ? i18nc("@info", "Its settings are deleted.")
                    : pane.appBox ? i18nc("@info", "This is an installed application's box. Its settings are kept, and it is made again the next time the application starts. To uninstall the application, use Discover.")
                    : i18nc("@info", "Deleted: everything installed in it, its settings, and its entries in the menu. Your own home folder is not touched.")
            }
            QQC2.CheckBox {
                id: deleteData
                Layout.fillWidth: true
                visible: pane.dataCanGo
                text: pane.appBox && pane.created ? i18nc("@option:check", "Also delete its settings, its snapshots and the home folder it has of its own")
                    : i18nc("@option:check", "Also delete its snapshots and the home folder it has of its own")
            }
            QQC2.Label {
                Layout.fillWidth: true
                visible: pane.dataCanGo && !deleteData.checked
                text: i18nc("@info", "Without this, files of that kind stay on the disk, and a new box of the same name takes them over.")
                wrapMode: Text.Wrap
                font: Kirigami.Theme.smallFont
                color: Kirigami.Theme.disabledTextColor
            }
        }
    }
}
