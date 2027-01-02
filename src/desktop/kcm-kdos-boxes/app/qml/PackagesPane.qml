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
 * Installing in the box with its own package manager. What the manager prints
 * is shown as it comes: the names are the distribution's, and only it can say
 * why one was not found.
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
    readonly property string problem: Boxes.packagesProblem(names.text)

    spacing: Kirigami.Units.largeSpacing

    Kirigami.PlaceholderMessage {
        Layout.fillWidth: true
        Layout.topMargin: Kirigami.Units.gridUnit * 2
        visible: !pane.created
        icon.name: "package-x-generic"
        text: i18nc("@info:placeholder", "This box has not been made")
    }

    QQC2.Label {
        Layout.fillWidth: true
        visible: pane.created
        text: i18nc("@info", "Packages come from the box's own distribution and are installed inside the box only. Write their names as that distribution spells them, with a space between two.")
        wrapMode: Text.Wrap
    }
    Kirigami.InlineMessage {
        Layout.fillWidth: true
        visible: pane.created && Boxes.packagesNote !== ""
        type: Kirigami.MessageType.Warning
        text: Boxes.packagesNote
    }

    RowLayout {
        Layout.fillWidth: true
        visible: pane.created

        QQC2.TextField {
            id: names

            objectName: "packageNames"
            Layout.fillWidth: true
            enabled: !Boxes.busy
            inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
            placeholderText: i18nc("@info:placeholder two package names", "gedit gimp")
            Accessible.name: i18nc("@label:textbox", "Packages to install")
            Accessible.description: pane.problem
            onAccepted: installButton.clicked()
        }
        QQC2.Button {
            id: installButton
            text: i18nc("@action:button", "Install")
            icon.name: "install"
            enabled: !Boxes.busy && names.text.trim() !== "" && pane.problem === ""
            onClicked: if (enabled) Boxes.install(names.text)
        }
    }
    QQC2.Label {
        Layout.fillWidth: true
        visible: pane.problem !== ""
        text: pane.problem
        textFormat: Text.PlainText
        wrapMode: Text.Wrap
        color: Kirigami.Theme.negativeTextColor
    }

    QQC2.ProgressBar {
        Layout.fillWidth: true
        visible: Boxes.installingHere
        indeterminate: true
        Accessible.name: i18nc("@info:progress", "Installing")
    }

    QQC2.ScrollView {
        Layout.fillWidth: true
        Layout.preferredHeight: Kirigami.Units.gridUnit * 16
        visible: Boxes.installLog !== ""

        QQC2.TextArea {
            id: log

            readOnly: true
            text: Boxes.installLog
            textFormat: TextEdit.PlainText
            wrapMode: TextEdit.WrapAnywhere
            font: Kirigami.Theme.fixedWidthFont
            Accessible.name: i18nc("@label:textbox", "What the package manager says")
            onTextChanged: cursorPosition = length
        }
    }
}
