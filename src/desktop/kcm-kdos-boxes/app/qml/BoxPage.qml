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
 * One box: what it is, its applications, its packages and its snapshots.
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kdos.boxes


Kirigami.ScrollablePage {
    id: page

    readonly property var box: Boxes.current
    readonly property bool created: box.created === true

    title: box.displayName ?? Boxes.currentBox

    header: ColumnLayout {
        spacing: 0

        /* Shown by messageChanged, not bound: the close button assigns
         * `visible`, which would end a binding for good. */
        Kirigami.InlineMessage {
            id: message
            Layout.fillWidth: true
            position: Kirigami.InlineMessage.Position.Header
            type: Boxes.messageType
            text: Boxes.asText(Boxes.message)
            showCloseButton: true
            Component.onCompleted: visible = Boxes.message !== ""
        }
        Connections {
            target: Boxes
            function onMessageChanged(): void {
                message.visible = Boxes.message !== "";
                if (Boxes.message !== "") {
                    message.Accessible.announce(Boxes.message);
                }
            }
            function onCurrentChanged(): void {
                pane.load();
            }
        }
        Kirigami.InlineMessage {
            Layout.fillWidth: true
            position: Kirigami.InlineMessage.Position.Header
            visible: Boxes.busy
            type: Kirigami.MessageType.Information
            icon.name: "view-refresh"
            text: Boxes.asText(Boxes.progressText)
        }

        QQC2.TabBar {
            id: tabs

            objectName: "boxTabs"
            Layout.fillWidth: true
            Accessible.name: i18nc("@label the pages of one box", "Pages of this box")

            QQC2.TabButton {
                text: i18nc("@title:tab", "Overview")
            }
            QQC2.TabButton {
                text: i18nc("@title:tab", "Applications")
            }
            QQC2.TabButton {
                text: i18nc("@title:tab", "Packages")
            }
            QQC2.TabButton {
                text: i18nc("@title:tab", "Snapshots")
            }
        }
    }

    function showTab(index: int): void {
        tabs.currentIndex = index;
    }

    Loader {
        id: pane

        property string shownFor: ""

        /* Another box starts at its overview again. */
        function load(): void {
            if (shownFor !== Boxes.currentBox) {
                shownFor = Boxes.currentBox;
                tabs.currentIndex = 0;
            }
        }

        Component.onCompleted: load()
        sourceComponent: [overview, applications, packages, snapshots][tabs.currentIndex]
    }

    Component {
        id: overview
        OverviewPane {}
    }
    Component {
        id: applications
        ApplicationsPane {}
    }
    Component {
        id: packages
        PackagesPane {}
    }
    Component {
        id: snapshots
        SnapshotsPane {}
    }
}
