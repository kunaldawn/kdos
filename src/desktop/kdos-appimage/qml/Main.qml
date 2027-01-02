/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   Main.qml — what an AppImage is, and the three answers to it
 */

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami

import org.kdos.appimage

Kirigami.ApplicationWindow {
    id: window

    readonly property bool working: Installer.state === Installer.Installing || Installer.state === Installer.Trying

    title: i18nc("@title:window", "AppImage")
    width: Kirigami.Units.gridUnit * 32
    height: Kirigami.Units.gridUnit * 27
    minimumWidth: Kirigami.Units.gridUnit * 20
    minimumHeight: Kirigami.Units.gridUnit * 16

    pageStack.globalToolBar.style: Kirigami.ApplicationHeaderStyle.None

    /* Closed while it works, the window comes back with the result. */
    onClosing: {
        if (!window.working && Installer.state !== Installer.Running) {
            Qt.quit();
        }
    }

    Connections {
        target: Installer
        function onChanged(): void {
            if (Installer.state === Installer.Running) {
                window.hide();
            } else if (!window.visible && !window.working) {
                window.show();
            }
        }
    }

    pageStack.initialPage: Kirigami.ScrollablePage {
        ColumnLayout {
            spacing: Kirigami.Units.largeSpacing

            Kirigami.InlineMessage {
                Layout.fillWidth: true
                type: Kirigami.MessageType.Error
                visible: text.length > 0
                text: Installer.problemHtml
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: Kirigami.Units.largeSpacing

                Kirigami.Icon {
                    Layout.alignment: Qt.AlignTop
                    source: Installer.icon
                    implicitWidth: Kirigami.Units.iconSizes.huge
                    implicitHeight: Kirigami.Units.iconSizes.huge
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: Kirigami.Units.smallSpacing

                    Kirigami.Heading {
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        textFormat: Text.PlainText
                        text: {
                            switch (Installer.state) {
                            case Installer.Refused:
                                return i18nc("@title", "This file cannot be installed");
                            case Installer.Installing:
                                return i18nc("@title %1 is an application", "Installing %1", Installer.name);
                            case Installer.Trying:
                                return i18nc("@title %1 is an application", "Getting %1 ready", Installer.name);
                            case Installer.Installed:
                                return i18nc("@title %1 is an application", "%1 is installed", Installer.name);
                            case Installer.Asking:
                                return Installer.same ? i18nc("@title %1 is an application", "%1 is installed", Installer.name)
                                                      : i18nc("@title %1 is an application", "Install %1?", Installer.name);
                            default:
                                return Installer.name;
                            }
                        }
                    }
                    QQC2.Label {
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        visible: text.length > 0
                        text: Installer.comment
                        textFormat: Text.PlainText
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                visible: window.working || Installer.state === Installer.Reading
                spacing: Kirigami.Units.largeSpacing

                QQC2.BusyIndicator {
                    running: parent.visible
                }
                QQC2.Label {
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    textFormat: Text.PlainText
                    text: Installer.state === Installer.Reading ? i18nc("@info:progress", "Looking at the file…") : Installer.progress
                }
            }
            QQC2.Label {
                Layout.fillWidth: true
                visible: window.working
                wrapMode: Text.Wrap
                text: i18nc("@info", "You can close this window. It opens again if there is something to say.")
            }

            QQC2.Label {
                Layout.fillWidth: true
                visible: Installer.state === Installer.Installed
                wrapMode: Text.Wrap
                text: i18nc("@info", "It is in the application menu, and Discover lists it and removes it. You can delete the file you opened: the box has its own copy.")
            }

            ColumnLayout {
                Layout.fillWidth: true
                visible: Installer.state === Installer.Asking
                spacing: Kirigami.Units.largeSpacing

                Kirigami.InlineMessage {
                    Layout.fillWidth: true
                    visible: true
                    type: Kirigami.MessageType.Warning
                    text: i18nc("@info", "Nobody has checked this file. Install it only if you trust where you got it. It does not update itself: a newer file replaces it.")
                }

                QQC2.Label {
                    Layout.fillWidth: true
                    visible: text.length > 0
                    wrapMode: Text.Wrap
                    textFormat: Text.PlainText
                    text: Installer.notes
                }

                QQC2.Label {
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    text: useFiles.checked && useFiles.visible
                        ? i18nc("@info", "It runs in a box of its own. It can use the internet, the screen, the speakers and the microphone, and it can read, change and delete everything in your home folder.")
                        : i18nc("@info", "It runs in a box of its own. It can use the internet, the screen, the speakers and the microphone. It has a home folder of its own, so files you pick in its Open dialog cannot be read.")
                }
                QQC2.Switch {
                    id: useFiles

                    Layout.fillWidth: true
                    visible: !Installer.installed
                    text: i18nc("@option:check", "Let it use my files")
                    checked: Installer.useFiles
                    onToggled: Installer.useFiles = checked
                }

                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: Kirigami.Units.largeSpacing

                    QQC2.Label {
                        text: i18nc("@label", "File:")
                    }
                    QQC2.Label {
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        text: Installer.fileName
                        textFormat: Text.PlainText
                    }
                    QQC2.Label {
                        visible: version.visible
                        text: i18nc("@label", "Version:")
                    }
                    QQC2.Label {
                        id: version

                        Layout.fillWidth: true
                        visible: text.length > 0
                        text: Installer.version
                        textFormat: Text.PlainText
                    }
                    QQC2.Label {
                        text: i18nc("@label", "Size:")
                    }
                    QQC2.Label {
                        Layout.fillWidth: true
                        text: Installer.size
                        textFormat: Text.PlainText
                    }
                    QQC2.Label {
                        Layout.alignment: Qt.AlignTop
                        text: i18nc("@label a checksum", "SHA-256:")
                    }
                    Kirigami.SelectableLabel {
                        Layout.fillWidth: true
                        wrapMode: Text.WrapAnywhere
                        text: Installer.sha256
                        font: Kirigami.Theme.fixedWidthFont
                        Accessible.name: i18nc("@label a checksum", "SHA-256")
                    }
                }
            }
        }

        footer: QQC2.ToolBar {
            position: QQC2.ToolBar.Footer

            contentItem: RowLayout {
                spacing: Kirigami.Units.smallSpacing

                Item {
                    Layout.fillWidth: true
                }
                QQC2.Button {
                    visible: Installer.state === Installer.Asking
                    enabled: Installer.canBuild
                    icon.name: "media-playback-start"
                    text: i18nc("@action:button", "Try Once")
                    QQC2.ToolTip.visible: hovered
                    QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                    QQC2.ToolTip.text: i18nc("@info:tooltip", "Runs it in a box with no internet and none of your files. The box and everything in it is deleted when the application closes.")
                    onClicked: Installer.tryOnce()
                }
                QQC2.Button {
                    visible: Installer.state === Installer.Asking && !Installer.same
                    enabled: Installer.canBuild
                    icon.name: "install"
                    text: Installer.installed ? i18nc("@action:button", "Replace") : i18nc("@action:button", "Install in a Box")
                    onClicked: Installer.install()
                }
                QQC2.Button {
                    visible: Installer.state === Installer.Installed || (Installer.state === Installer.Asking && Installer.same)
                    icon.name: "system-run"
                    text: i18nc("@action:button", "Open")
                    onClicked: Installer.open()
                }
                QQC2.Button {
                    icon.name: cancels ? "dialog-cancel" : "window-close"
                    text: cancels ? i18nc("@action:button", "Cancel") : i18nc("@action:button", "Close")
                    onClicked: window.close()

                    readonly property bool cancels: Installer.state === Installer.Asking && !Installer.same
                }
            }
        }
    }
}
