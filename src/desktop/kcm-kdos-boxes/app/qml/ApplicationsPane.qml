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
 * The applications inside the box, each with a switch that puts it in the
 * desktop's menu.
 *
 * ASKING STARTS THE BOX, so a stopped one is asked only after the person has
 * said so.
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kdos.boxes


ColumnLayout {
    id: pane

    readonly property bool created: Boxes.current.created === true
    readonly property bool running: Boxes.current.running === true

    spacing: Kirigami.Units.largeSpacing

    function loadIfRunning(): void {
        if (running && Boxes.appsLoad === Boxes.NotAsked) {
            Boxes.loadApps();
        }
    }

    /* After the bindings that read what it changes. */
    Component.onCompleted: Qt.callLater(loadIfRunning)
    onRunningChanged: Qt.callLater(loadIfRunning)

    QQC2.Label {
        Layout.fillWidth: true
        text: i18nc("@info", "An application in the menu opens from there like any other, and runs inside the box.")
        wrapMode: Text.Wrap
    }

    Kirigami.PlaceholderMessage {
        objectName: "appsMessage"
        Layout.fillWidth: true
        Layout.topMargin: Kirigami.Units.gridUnit * 2
        visible: !pane.created || Boxes.appsLoad === Boxes.LoadFailed || (Boxes.appsLoad === Boxes.NotAsked && !pane.running)
            || (Boxes.appsLoad === Boxes.Loaded && Boxes.apps.count === 0)
        icon.name: Boxes.appsLoad === Boxes.LoadFailed ? "dialog-error" : "applications-other"
        text: !pane.created ? i18nc("@info:placeholder", "This box has not been made")
            : Boxes.appsLoad === Boxes.LoadFailed ? i18nc("@info:placeholder", "The applications could not be listed")
            : Boxes.appsLoad === Boxes.NotAsked ? i18nc("@info:placeholder", "The box is stopped")
            : Boxes.apps.search !== "" ? i18nc("@info:placeholder", "No application matches")
            : i18nc("@info:placeholder", "No applications in this box")
        explanation: !pane.created ? ""
            : Boxes.appsLoad === Boxes.LoadFailed ? Boxes.asText(Boxes.appsError)
            : Boxes.appsLoad === Boxes.NotAsked ? i18nc("@info", "It has to run to say which applications it holds.")
            : Boxes.apps.search !== "" ? ""
            : i18nc("@info", "Install one on the Packages page, and it is listed here.")
        helpfulAction: !pane.created ? null
            : Boxes.appsLoad === Boxes.LoadFailed ? againAction
            : Boxes.appsLoad === Boxes.NotAsked ? startAction : null
    }
    Kirigami.Action {
        id: startAction
        text: i18nc("@action:button", "Start and List")
        icon.name: "media-playback-start"
        onTriggered: Boxes.loadApps()
    }
    Kirigami.Action {
        id: againAction
        text: i18nc("@action:button", "Try Again")
        icon.name: "view-refresh"
        onTriggered: Boxes.loadApps()
    }

    ColumnLayout {
        Layout.fillWidth: true
        visible: Boxes.appsLoad === Boxes.Loading

        QQC2.ProgressBar {
            Layout.fillWidth: true
            indeterminate: true
            Accessible.name: waiting.text
        }
        QQC2.Label {
            id: waiting
            Layout.fillWidth: true
            text: i18nc("@info:progress", "Asking the box for its applications…")
            wrapMode: Text.Wrap
        }
    }

    RowLayout {
        Layout.fillWidth: true
        visible: Boxes.appsLoad === Boxes.Loaded && (Boxes.apps.count > 0 || Boxes.apps.search !== "" || Boxes.apps.hiddenCount > 0)

        Kirigami.SearchField {
            Layout.fillWidth: true
            Accessible.name: i18nc("@label:textbox", "Search the applications")
            onTextChanged: Boxes.apps.search = text
        }
        QQC2.CheckBox {
            visible: Boxes.apps.hiddenCount > 0
            text: i18nc("@option:check entries a menu leaves out", "Show helpers")
            checked: Boxes.apps.showHidden
            Accessible.description: i18nc("@info:whatsthis", "Also lists entries that are not meant for a menu.")
            onCheckedChanged: Boxes.apps.showHidden = checked
        }
    }

    Repeater {
        model: Boxes.appsLoad === Boxes.Loaded ? Boxes.apps : null

        delegate: RowLayout {
            id: row

            required property string appId
            required property string name
            required property string comment
            required property string iconName
            required property bool terminal
            required property bool inMenu
            required property bool fixed

            Layout.fillWidth: true
            spacing: Kirigami.Units.largeSpacing

            Kirigami.Icon {
                source: row.iconName
                fallback: "application-x-executable"
                implicitWidth: Kirigami.Units.iconSizes.medium
                implicitHeight: Kirigami.Units.iconSizes.medium
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0

                QQC2.Label {
                    Layout.fillWidth: true
                    text: row.name
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                }
                QQC2.Label {
                    Layout.fillWidth: true
                    visible: text !== ""
                    text: row.fixed ? i18nc("@info", "In the menu for as long as it is installed")
                        : row.terminal ? (row.comment !== "" ? i18nc("@info %1 what a program does", "%1 (opens in a terminal)", row.comment) : i18nc("@info", "Opens in a terminal"))
                        : row.comment
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    font: Kirigami.Theme.smallFont
                    color: Kirigami.Theme.disabledTextColor
                }
            }
            QQC2.Switch {
                id: menuSwitch

                checked: row.inMenu
                enabled: !row.fixed && !Boxes.busy
                Accessible.name: i18nc("@option:check %1 an application", "%1 in the menu", row.name)
                /* Not toggled(): a screen reader's Toggle action changes
                 * `checked` without it. */
                onCheckedChanged: {
                    if (checked !== row.inMenu && !Boxes.busy) {
                        Boxes.setInMenu(row.appId, checked);
                    }
                }

                /* Pressing it ended the binding; what the box says is
                 * shown again once the command is done, failed or not. */
                Connections {
                    target: Boxes
                    function onAppsSettled(): void {
                        menuSwitch.checked = Qt.binding(() => row.inMenu);
                    }
                }
            }
        }
    }
}
