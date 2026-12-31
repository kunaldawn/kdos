/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   InstallPage — the install, as kinstall's event stream tells it
 *
 * Entering the page starts it; there is no Back from here. On the left the
 * steps, the plan kinstall sent first, each a StepMark and its title in the
 * fixed-width font as a boot log lists them, each moving as its events
 * arrive, under a bar over the whole install; a warning is listed as it
 * arrives, as the Done page lists it (WarningList). On the right the console
 * (ConsoleView), every line of the install as it comes, filling the page's
 * height. Maximised, the console takes the steps' room too and carries the
 * bar itself. On a page narrower than `splitWidth` the console sits under the
 * steps instead, and the page scrolls.
 */

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kdos.installer

WizardPage {
    id: page

    heading: Backend.answers.plan === "repair" ? i18nc("@title", "Repairing KDOS") : i18nc("@title", "Installing KDOS")
    readonly property var events: Backend.events
    /* The window's announcement clock, handed to the console. */
    property var clock: null
    readonly property real splitWidth: Kirigami.Units.gridUnit * 36
    readonly property bool split: availableWidth >= splitWidth
    /* The console has the page's whole height: beside the steps, or
     * alone. */
    readonly property bool fullHeight: split || term.maximised
    complete: false

    onEntered: Backend.startInstall()

    GridLayout {
        Layout.fillWidth: true
        Layout.preferredHeight: page.fullHeight ? page.availableHeight : -1
        columns: page.split ? 2 : 1
        columnSpacing: Kirigami.Units.largeSpacing * 2
        rowSpacing: Kirigami.Units.largeSpacing

        QQC2.ScrollView {
            id: steps
            visible: !term.maximised
            Layout.fillHeight: page.split
            Layout.fillWidth: !page.split
            Layout.preferredWidth: page.split ? Math.min(Kirigami.Units.gridUnit * 18, page.availableWidth * 0.4) : -1
            contentWidth: availableWidth
            QQC2.ScrollBar.horizontal.policy: QQC2.ScrollBar.AlwaysOff

            ColumnLayout {
                width: steps.availableWidth
                spacing: Kirigami.Units.largeSpacing

                QQC2.Label {
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    text: page.events.currentTitle.length > 0
                        ? i18nc("@info %1 step", "%1…", page.events.currentTitle)
                        : i18n("Waiting for permission…")
                }

                QQC2.ProgressBar {
                    Layout.fillWidth: true
                    from: 0
                    to: 1
                    value: page.events.overall
                    indeterminate: page.events.currentStep < 0
                    Accessible.name: i18nc("@info:whatsthis", "Install progress")
                }

                QQC2.Label {
                    Layout.fillWidth: true
                    text: page.events.note
                    elide: Text.ElideRight
                    color: Kirigami.Theme.disabledTextColor
                }

                Repeater {
                    model: page.events
                    delegate: RowLayout {
                        id: stepRow
                        required property string title
                        required property string detail
                        required property string stepState
                        required property real frac
                        Layout.fillWidth: true
                        spacing: Kirigami.Units.largeSpacing

                        StepMark {
                            id: mark
                            Layout.alignment: Qt.AlignTop
                            stepState: stepRow.stepState
                            Accessible.ignored: true
                        }
                        QQC2.Label {
                            Layout.fillWidth: true
                            text: stepRow.title
                            textFormat: Text.PlainText
                            font.family: Kirigami.Theme.fixedWidthFont.family
                            font.bold: stepRow.stepState === "running"
                            elide: Text.ElideRight
                            color: stepRow.stepState === "failed" ? Kirigami.Theme.negativeTextColor
                                 : stepRow.stepState === "pending" || stepRow.stepState === "skipped" ? Kirigami.Theme.disabledTextColor
                                 : Kirigami.Theme.textColor
                            Accessible.name: i18nc("@info:whatsthis %1 step %2 its state in words", "%1: %2", stepRow.title, mark.words)
                        }
                        QQC2.Label {
                            visible: stepRow.stepState === "running" && stepRow.frac >= 0
                            text: i18nc("@info percent", "%1%", Math.round(stepRow.frac * 100))
                            font.family: Kirigami.Theme.fixedWidthFont.family
                        }
                    }
                }

                WarningList {
                    Layout.fillWidth: true
                    source: page.events.warnings
                }
            }
        }

        ConsoleView {
            id: term
            objectName: "console"
            Layout.fillWidth: true
            Layout.fillHeight: page.fullHeight
            Layout.preferredHeight: page.fullHeight ? -1 : Kirigami.Units.gridUnit * 16
            log: page.events.log
            clock: page.clock
            running: Backend.installing && page.events.started
            ended: page.events.status >= 0
            progress: page.events.currentStep < 0 ? -1 : page.events.overall
        }
    }
}
