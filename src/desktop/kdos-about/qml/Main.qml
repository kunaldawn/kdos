/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   Main.qml — About KDOS: the release, its licences, its credits
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami

import org.kdos.about

Kirigami.ApplicationWindow {
    id: window

    property string startPage: "overview"
    property string page: ""

    title: i18nc("@title:window", "About KDOS")
    width: Kirigami.Units.gridUnit * 56
    height: Kirigami.Units.gridUnit * 38
    minimumWidth: Kirigami.Units.gridUnit * 20
    minimumHeight: Kirigami.Units.gridUnit * 20

    pageStack.globalToolBar.style: Kirigami.ApplicationHeaderStyle.ToolBar
    pageStack.defaultColumnWidth: Kirigami.Units.gridUnit * 18

    function show(name: string): void {
        if (name === page) {
            return;
        }
        page = name;
        pageStack.clear();
        switch (name) {
        case "licences":
            pageStack.push(licences);
            break;
        case "credits":
            pageStack.push(credits);
            break;
        default:
            pageStack.push(overview);
        }
    }

    function showProblem(): void {
        problemBar.visible = About.problem.length > 0;
    }

    Component.onCompleted: {
        show(startPage);
        showProblem();
    }

    Connections {
        target: About
        function onPageRequested(page: string): void {
            window.show(page);
        }
        function onProblemChanged(): void {
            window.showProblem();
        }
        function onCopied(): void {
            window.showPassiveNotification(i18nc("@info", "The details are on the clipboard."));
        }
    }

    Component {
        id: overview
        OverviewPage {}
    }
    Component {
        id: licences
        LicencesPage {}
    }
    Component {
        id: credits
        CreditsPage {}
    }

    globalDrawer: Kirigami.GlobalDrawer {
        modal: !window.wideScreen
        width: Kirigami.Units.gridUnit * 11
        showHeaderWhenCollapsed: false
        actions: [
            Kirigami.Action {
                text: i18nc("@action:inmenu the first page", "Overview")
                icon.name: "help-about"
                checked: window.page === "overview"
                onTriggered: window.show("overview")
            },
            Kirigami.Action {
                text: i18nc("@action:inmenu", "Licences")
                icon.name: "license"
                checked: window.page === "licences"
                onTriggered: window.show("licences")
            },
            Kirigami.Action {
                text: i18nc("@action:inmenu", "Credits")
                icon.name: "user-identity"
                checked: window.page === "credits"
                onTriggered: window.show("credits")
            }
        ]
    }

    footer: Kirigami.InlineMessage {
        id: problemBar

        objectName: "problemBar"
        position: Kirigami.InlineMessage.Footer
        type: Kirigami.MessageType.Error
        showCloseButton: true
        text: About.problem
        /* Set on each change, not bound: the close button writes `visible`,
         * which ends a binding, and no later problem would be shown. */
        visible: false
        onVisibleChanged: if (!visible) About.clearProblem()
    }
}
