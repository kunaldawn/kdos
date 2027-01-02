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
 * The steps to a new box: what it starts from, its name and colour, what it
 * may reach, a summary, and then the making of it.
 *
 * NOTHING IS WRITTEN BEFORE THE LAST STEP. What is chosen is NewBox's, so going
 * back loses nothing, and the step shown is only which part of it is edited.
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kdos.boxes


Kirigami.ScrollablePage {
    id: page

    readonly property NewBox draft: Boxes.newBox
    readonly property bool making: draft.job.state !== CreateJob.Idle
    property int step: 0

    readonly property list<string> names: [
        i18nc("@title a step of making a box", "What It Starts From"),
        i18nc("@title a step of making a box", "Name and Colour"),
        i18nc("@title a step of making a box", "What It May Reach"),
        i18nc("@title a step of making a box", "Summary")
    ]
    readonly property bool canGoOn: step === 0 ? draft.sourceReady : step === 1 ? draft.nameReady : step === 2 ? true : draft.canCreate

    signal leaveRequested
    signal boxOpened(box: string, tab: int, terminal: bool)

    objectName: "newBoxPage"
    title: i18nc("@title", "New Box")

    /* A problem's own way out of it (CreateProblem::action). */
    function follow(action: string): void {
        if (action === "resume") {
            draft.job.resume();
        } else if (action === "retry" && making) {
            draft.retry();
        } else if (action === "retry") {
            draft.check();
        } else if (action === "store") {
            Boxes.openDiscover();
        } else if (action === "") {
            leaveRequested();
        } else {
            draft.job.reset();
            step = action === "source" ? 0 : action === "name" ? 1 : 2;
        }
    }

    function checkSummary(): void {
        if (step === 3 && !making) {
            draft.check();
        }
    }

    onStepChanged: {
        checkSummary();
        page.flickable.contentY = 0;
    }
    /* Back at the summary after a job ended: the machine is not as it was
     * when the last answer was given. */
    onMakingChanged: checkSummary()

    header: Kirigami.Heading {
        id: stepHeading

        visible: !page.making
        padding: Kirigami.Units.largeSpacing
        level: 2
        text: i18nc("@title %1 the step's number, %2 how many, %3 its name", "Step %1 of %2: %3", page.step + 1, page.names.length, page.names[page.step])
        wrapMode: Text.Wrap
        onTextChanged: stepHeading.Accessible.announce(stepHeading.text)
    }

    Loader {
        sourceComponent: page.making ? progressStep : [sourceStep, nameStep, reachStep, summaryStep][page.step]
    }

    Component {
        id: sourceStep
        SourcePane {
            draft: page.draft
        }
    }
    Component {
        id: nameStep
        NamePane {
            draft: page.draft
            onGoOn: if (page.canGoOn) page.step = 2
        }
    }
    Component {
        id: reachStep
        ReachPane {
            draft: page.draft
        }
    }
    Component {
        id: summaryStep
        SummaryPane {
            draft: page.draft
            onFollowed: action => page.follow(action)
        }
    }
    Component {
        id: progressStep
        ProgressPane {
            draft: page.draft
            onFollowed: action => page.follow(action)
            onLeaveRequested: page.leaveRequested()
            onBoxOpened: (box, tab, terminal) => page.boxOpened(box, tab, terminal)
        }
    }

    footer: QQC2.ToolBar {
        visible: !page.making

        contentItem: RowLayout {
            spacing: Kirigami.Units.smallSpacing

            QQC2.Button {
                text: i18nc("@action:button", "Cancel")
                icon.name: "dialog-cancel"
                onClicked: page.leaveRequested()
            }
            Item {
                Layout.fillWidth: true
            }
            QQC2.Button {
                visible: page.step > 0
                text: i18nc("@action:button", "Back")
                icon.name: "go-previous"
                onClicked: --page.step
            }
            QQC2.Button {
                objectName: "nextButton"
                enabled: page.canGoOn
                highlighted: true
                text: page.step < 3 ? i18nc("@action:button", "Next") : i18nc("@action:button", "Create")
                icon.name: page.step < 3 ? "go-next" : "dialog-ok-apply"
                onClicked: {
                    if (page.step < 3) {
                        ++page.step;
                    } else {
                        page.draft.create();
                    }
                }
            }
        }
    }
}
