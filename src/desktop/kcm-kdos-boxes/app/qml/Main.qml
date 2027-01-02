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
 * The window: the list of boxes, the chosen one beside it, and the New Box
 * steps over both.
 *
 * A WINDOW CLOSED WHILE A BOX IS MADE ASKS. Closed without a word, the person
 * would take the box for abandoned, or the download for stopped; both answers
 * are offered, and what goes on without a window reports in a notification.
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kdos.boxes


Kirigami.ApplicationWindow {
    id: window

    property bool closeAnyway: false

    title: pageStack.layers.depth > 1 ? i18nc("@title:window", "New Box")
        : Boxes.currentBox !== "" && boxPage !== null ? (Boxes.current.displayName ?? Boxes.currentBox)
        : i18nc("@title:window", "Boxes")
    width: Kirigami.Units.gridUnit * 52
    height: Kirigami.Units.gridUnit * 36
    minimumWidth: Kirigami.Units.gridUnit * 20
    minimumHeight: Kirigami.Units.gridUnit * 20

    pageStack.globalToolBar.style: Kirigami.ApplicationHeaderStyle.ToolBar
    pageStack.globalToolBar.showNavigationButtons: Kirigami.ApplicationHeaderStyle.ShowBackButton
    pageStack.columnView.columnWidth: Kirigami.Units.gridUnit * 18

    property Item boxPage: null

    function showBox(box: string): void {
        if (!Boxes.openBox(box)) {
            return;
        }
        if (boxPage === null) {
            boxPage = pageStack.push(Qt.resolvedUrl("BoxPage.qml"));
        } else {
            pageStack.currentIndex = pageStack.depth - 1;
        }
    }

    function leaveBox(): void {
        if (boxPage !== null) {
            boxPage = null;
            pageStack.pop(pageStack.get(0));
        }
    }

    /* A box being made, or one whose end nobody has read, is shown again
     * instead of an empty form. */
    function showNew(): void {
        if (pageStack.layers.depth === 1) {
            if (Boxes.newBox.job.state === CreateJob.Idle) {
                Boxes.newBox.begin();
            }
            const page = pageStack.layers.push(Qt.resolvedUrl("NewBoxPage.qml"));
            page.leaveRequested.connect(window.leaveNew);
            page.boxOpened.connect(window.showMade);
        }
    }

    function showMade(box: string, tab: int, terminal: bool): void {
        leaveNew();
        showBox(box);
        (boxPage as BoxPage)?.showTab(tab);
        if (terminal) {
            Boxes.openTerminal();
        }
    }

    function leaveNew(): void {
        if (!Boxes.newBox.job.active) {
            Boxes.newBox.job.reset();
        }
        if (pageStack.layers.depth > 1) {
            pageStack.layers.pop();
        }
    }

    pageStack.initialPage: HomePage {
        onNewRequested: window.showNew()
        onBoxChosen: box => window.showBox(box)
    }

    /* Nobody reads a list in a window that is not there. */
    Binding {
        target: Boxes
        property: "watching"
        value: window.visible && window.visibility !== Window.Minimized
    }

    Connections {
        target: Boxes
        function onBoxRequested(box: string): void {
            if (!Boxes.newBox.job.active) {
                window.leaveNew();
            }
            window.showBox(box);
        }
        function onNewRequested(): void {
            window.showNew();
        }
        function onCurrentChanged(): void {
            if (Boxes.currentBox === "") {
                window.leaveBox();
            }
        }
    }

    /* Its answers are about a box still being made. */
    Connections {
        target: Boxes.newBox.job
        function onStateChanged(): void {
            if (!Boxes.newBox.job.active) {
                closeDialog.close();
            }
        }
    }

    onClosing: close => {
        if (Boxes.newBox.job.active && !closeAnyway) {
            close.accepted = false;
            closeDialog.open();
            return;
        }
        closeAnyway = false;
    }

    Kirigami.PromptDialog {
        id: closeDialog

        objectName: "closeDialog"
        title: i18nc("@title:window", "A Box Is Still Being Made")
        subtitle: i18nc("@info %1 box", "%1 can go on being made without this window. A notification tells you when it is ready.", Boxes.newBox.job.box)
        standardButtons: Kirigami.Dialog.NoButton
        customFooterActions: [
            Kirigami.Action {
                text: i18nc("@action:button", "Keep Going in the Background")
                icon.name: "window-minimize"
                onTriggered: {
                    closeDialog.close();
                    window.closeAnyway = true;
                    window.close();
                }
            },
            Kirigami.Action {
                text: i18nc("@action:button", "Cancel the Box")
                icon.name: "dialog-cancel"
                onTriggered: {
                    closeDialog.close();
                    Boxes.newBox.job.cancel();
                    window.closeAnyway = true;
                    window.close();
                }
            },
            Kirigami.Action {
                text: i18nc("@action:button", "Stay Here")
                icon.name: "go-previous"
                onTriggered: closeDialog.close()
            }
        ]
    }
}
