/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   Main.qml — Web Apps: the ones there are, and a site to add
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami

import org.kdos.webapps

Kirigami.ApplicationWindow {
    id: window

    title: i18nc("@title:window", "Web Apps")
    width: Kirigami.Units.gridUnit * 40
    height: Kirigami.Units.gridUnit * 36
    minimumWidth: Kirigami.Units.gridUnit * 20
    minimumHeight: Kirigami.Units.gridUnit * 20

    pageStack.globalToolBar.style: Kirigami.ApplicationHeaderStyle.ToolBar

    Connections {
        target: WebApps
        function onAdded(): void {
            address.clear();
            appName.clear();
        }
    }

    Kirigami.PromptDialog {
        id: removeDialog

        property string targetId
        property string targetName

        title: i18nc("@title:window %1 is a web app", "Remove %1?", targetName)
        subtitle: i18nc("@info", "Its logins, cookies and offline data are deleted with it. Your account on the site is not touched.")
        standardButtons: Kirigami.Dialog.Cancel
        customFooterActions: [
            Kirigami.Action {
                text: i18nc("@action:button", "Remove")
                icon.name: "edit-delete"
                onTriggered: {
                    removeDialog.close();
                    WebApps.remove(removeDialog.targetId);
                }
            }
        ]
    }

    pageStack.initialPage: Kirigami.ScrollablePage {
        title: i18nc("@title", "Web Apps")

        ColumnLayout {
            spacing: Kirigami.Units.largeSpacing

            Kirigami.InlineMessage {
                Layout.fillWidth: true
                type: Kirigami.MessageType.Error
                showCloseButton: true
                text: WebApps.problem
                visible: WebApps.problem.length > 0
                onVisibleChanged: if (!visible) WebApps.clearProblem()
            }
            Kirigami.InlineMessage {
                Layout.fillWidth: true
                type: Kirigami.MessageType.Warning
                visible: !WebApps.browser
                text: i18nc("@info", "Web apps open in Firefox, and Firefox is not installed. Get it from Discover first.")
            }

            QQC2.Label {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: i18nc("@info", "A web app is a site in a window of its own, with its own entry in the menu. It signs in separately from Firefox and from every other web app.")
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                enabled: WebApps.browser

                QQC2.Label {
                    text: i18nc("@label:textbox", "Address:")
                    Layout.alignment: Qt.AlignRight
                }
                QQC2.TextField {
                    id: address
                    Layout.fillWidth: true
                    inputMethodHints: Qt.ImhUrlCharactersOnly
                    placeholderText: "https://"
                    Accessible.name: i18nc("@label:textbox", "Address of the site")
                    onAccepted: addButton.clicked()
                }
                QQC2.Label {
                    text: i18nc("@label:textbox", "Name:")
                    Layout.alignment: Qt.AlignRight
                }
                QQC2.TextField {
                    id: appName
                    Layout.fillWidth: true
                    placeholderText: i18nc("@info:placeholder", "The site's own name")
                    Accessible.name: i18nc("@label:textbox", "Name in the menu")
                    onAccepted: addButton.clicked()
                }
                RowLayout {
                    Layout.column: 1
                    Layout.row: 2

                    QQC2.Button {
                        id: addButton
                        text: i18nc("@action:button", "Add Web App")
                        icon.name: "list-add"
                        enabled: address.text.trim().length > 0 && !WebApps.busy
                        onClicked: if (enabled) WebApps.add(address.text, appName.text)
                    }
                    QQC2.BusyIndicator {
                        visible: WebApps.adding.length > 0
                        running: visible
                        implicitHeight: addButton.implicitHeight
                        implicitWidth: implicitHeight
                        Accessible.name: i18nc("@info:progress", "Reading the site")
                    }
                }
            }

            Kirigami.Heading {
                Layout.topMargin: Kirigami.Units.largeSpacing
                level: 2
                visible: WebApps.apps.length > 0
                text: i18nc("@title:group", "In the Menu")
            }

            Repeater {
                model: WebApps.apps

                delegate: RowLayout {
                    id: app

                    required property var modelData

                    Layout.fillWidth: true
                    spacing: Kirigami.Units.largeSpacing

                    Kirigami.Icon {
                        source: app.modelData.icon
                        fallback: "applications-internet"
                        implicitWidth: Kirigami.Units.iconSizes.medium
                        implicitHeight: Kirigami.Units.iconSizes.medium
                    }
                    Entry {
                        title: app.modelData.name
                        subtitle: app.modelData.url
                    }
                    QQC2.Button {
                        text: i18nc("@action:button", "Open")
                        icon.name: "system-run"
                        Accessible.name: i18nc("@action:button %1 is a web app", "Open %1", app.modelData.name)
                        onClicked: WebApps.open(app.modelData.id)
                    }
                    QQC2.ToolButton {
                        icon.name: "edit-delete"
                        display: QQC2.AbstractButton.IconOnly
                        text: i18nc("@action:button %1 is a web app", "Remove %1", app.modelData.name)
                        enabled: !WebApps.busy
                        /* Without the name, which is the site's own text:
                         * a tool tip draws markup, and fetches its images. */
                        QQC2.ToolTip.text: i18nc("@info:tooltip", "Remove")
                        QQC2.ToolTip.visible: hovered
                        QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                        onClicked: {
                            removeDialog.targetId = app.modelData.id;
                            removeDialog.targetName = app.modelData.name;
                            removeDialog.open();
                        }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: Kirigami.Units.largeSpacing

                Kirigami.Heading {
                    Layout.fillWidth: true
                    level: 2
                    text: i18nc("@title:group", "Suggestions")
                }
                Kirigami.SearchField {
                    Layout.maximumWidth: Kirigami.Units.gridUnit * 14
                    Accessible.name: i18nc("@label:textbox", "Search the suggestions")
                    onTextChanged: WebApps.search = text
                }
            }

            Repeater {
                model: WebApps.sites

                delegate: RowLayout {
                    id: site

                    required property var modelData

                    Layout.fillWidth: true
                    spacing: Kirigami.Units.largeSpacing

                    Entry {
                        title: site.modelData.name
                        subtitle: site.modelData.summary
                    }
                    QQC2.Button {
                        text: i18nc("@action:button", "Add")
                        icon.name: "list-add"
                        enabled: !WebApps.busy && WebApps.browser
                        Accessible.name: i18nc("@action:button %1 is a web site", "Add %1", site.modelData.name)
                        onClicked: WebApps.add(site.modelData.name)
                    }
                }
            }

            QQC2.Label {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                visible: WebApps.search.length > 0 && WebApps.sites.length === 0
                text: i18nc("@info", "No suggestion matches. Any site can be added by its address above.")
            }
        }
    }
}
