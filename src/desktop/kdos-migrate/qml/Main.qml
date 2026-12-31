/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   Main.qml — Move from Windows: a volume, what to bring, the copy, the end
 *
 * One page for each of Migrator's phases. The window holds no state of its
 * own but what is typed into it.
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami

import org.kdos.migrate

Kirigami.ApplicationWindow {
    id: window

    title: i18nc("@title:window", "Move from Windows")
    width: Kirigami.Units.gridUnit * 40
    height: Kirigami.Units.gridUnit * 34
    minimumWidth: Kirigami.Units.gridUnit * 22
    minimumHeight: Kirigami.Units.gridUnit * 20

    pageStack.globalToolBar.style: Kirigami.ApplicationHeaderStyle.ToolBar
    pageStack.globalToolBar.showNavigationButtons: Kirigami.ApplicationHeaderStyle.NoNavigationButtons

    function pageFor(phase: int): Component {
        switch (phase) {
        case Migrator.ChooseItems:
            return itemsPage;
        case Migrator.Copying:
            return copyPage;
        case Migrator.Done:
            return donePage;
        }
        return volumePage;
    }

    /* A copy that is closed over is stopped, not left running unseen. */
    onClosing: close => {
        if (Migrator.phase === Migrator.Copying) {
            close.accepted = false;
            stopDialog.open();
        }
    }

    Component.onCompleted: {
        pageStack.push(volumePage);
        Migrator.refresh();
    }

    Connections {
        target: Migrator
        function onPhaseChanged(): void {
            window.pageStack.clear();
            window.pageStack.push(window.pageFor(Migrator.phase));
            stopDialog.close();
        }
    }

    Kirigami.PromptDialog {
        id: stopDialog
        title: i18nc("@title:window", "Stop Copying?")
        subtitle: i18nc("@info", "What has been copied stays. Running this again brings the rest.")
        standardButtons: Kirigami.Dialog.NoButton
        customFooterActions: [
            Kirigami.Action {
                text: i18nc("@action:button", "Stop Copying")
                icon.name: "process-stop"
                onTriggered: {
                    stopDialog.close();
                    Migrator.cancel();
                }
            },
            Kirigami.Action {
                text: i18nc("@action:button", "Go On")
                onTriggered: stopDialog.close()
            }
        ]
    }

    Component {
        id: volumePage
        VolumePage {}
    }
    Component {
        id: itemsPage
        ItemsPage {}
    }
    Component {
        id: copyPage
        CopyPage {
            onStopRequested: stopDialog.open()
        }
    }
    Component {
        id: donePage
        DonePage {
            onQuitRequested: window.close()
        }
    }
}
