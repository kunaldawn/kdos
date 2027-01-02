/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   Main — the wizard: the steps down the side, one page, Back and Next
 *
 * The window wears KDOS's terminal look: the steps down the side are
 * StepMark lines, the page's heading is a prompt, and both are in the
 * fixed-width font; the colours are the session's scheme's roles.
 *
 * Every page answers into Backend.answers and says whether Next may leave it
 * (`complete`) and, when not, why (`problem`). The pages after Summary take
 * the navigation away: an install that has started has no Back.
 *
 * Alt+Left and Alt+Right (and the Back and Forward keys) are Back and Next,
 * taken by main.cpp's key filter and handed to stepBack() and stepNext();
 * Alt+Right never starts the install, which only the button's dialog does.
 * Return is left to the page, where it belongs to the field being typed in.
 */

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kdos.installer

Kirigami.ApplicationWindow {
    id: root

    title: i18nc("@title:window", "Install KDOS")
    width: Kirigami.Units.gridUnit * 58
    height: Kirigami.Units.gridUnit * 40
    // TerminalBanner hides below this same width.
    minimumWidth: Kirigami.Units.gridUnit * 40
    minimumHeight: Kirigami.Units.gridUnit * 30

    readonly property var steps: [
        { id: "welcome",    title: i18nc("@title wizard step", "Welcome"),      page: welcomePage }
    ].concat(repairing ? [
        { id: "repair",     title: i18nc("@title wizard step", "Repair"),       page: repairPage },
        { id: "install",    title: i18nc("@title wizard step", "Repairing"),    page: installPage },
        { id: "done",       title: i18nc("@title wizard step", "Done"),         page: donePage }
    ] : [
        { id: "keyboard",   title: i18nc("@title wizard step", "Keyboard"),     page: keyboardPage },
        { id: "disk",       title: i18nc("@title wizard step", "Disk"),         page: diskPage },
        { id: "encryption", title: i18nc("@title wizard step", "Encryption"),   page: encryptionPage },
        { id: "account",    title: i18nc("@title wizard step", "Account"),      page: accountPage },
        { id: "look",       title: i18nc("@title wizard step", "Look"),         page: lookPage },
        { id: "apps",       title: i18nc("@title wizard step", "Applications"), page: appsPage },
        { id: "summary",    title: i18nc("@title wizard step", "Summary"),      page: summaryPage },
        { id: "install",    title: i18nc("@title wizard step", "Install"),      page: installPage },
        { id: "done",       title: i18nc("@title wizard step", "Done"),         page: donePage }
    ])
    /* Welcome's Repair button turns the wizard into the repair's four steps;
     * Back to Welcome turns it back. `plan` is what the Disk page had set. */
    property bool repairing: false
    property string installPlan
    function setRepairing(on) {
        if (on === repairing) {
            return;
        }
        if (on) {
            installPlan = Backend.answers.plan;
            Backend.answers.plan = "repair";
        } else {
            repairPage.clear();
            Backend.answers.plan = installPlan;
        }
        repairing = on;
    }
    property int current: 0
    /* A button described by `live`, the reason Next is disabled as problem
     * shows it. While the button has the focus its description holds
     * still: Orca speaks a change to the focused object's description the
     * moment it comes, which would say every half-way reason and a probe's
     * passing text ahead of problem's own settled, spaced announcement, and
     * say the settled one twice. It catches up once the focus has gone,
     * after the focus event, when Orca no longer takes it for the focused
     * object's. */
    component ReasonButton: QQC2.Button {
        id: reasonButton
        property string live
        property string reason
        Accessible.description: reason
        Component.onCompleted: reason = live
        onLiveChanged: {
            if (!activeFocus) {
                reason = live;
            }
        }
        onActiveFocusChanged: {
            if (!activeFocus) {
                Qt.callLater(() => {
                    if (!reasonButton.activeFocus) {
                        reasonButton.reason = reasonButton.live;
                    }
                });
            }
        }
    }
    /* When the window last announced anything (Date.now()), the problem
     * label's headings and reasons and the install console's steps alike:
     * Orca drops an announcement that comes close behind another, whoever
     * spoke it, so each waits out the gap after this one. `queued` is how
     * many the install console holds waiting their turn; a page change
     * waits behind them. */
    readonly property var speech: QtObject {
        property real last: 0
        property int queued: 0
    }
    /* The furthest step shown: a page past Welcome once reached holds
     * answers, even after Back returns to Welcome. */
    property int reached: 0
    readonly property var currentPage: steps[current].page
    readonly property bool locked: steps[current].id === "install" || steps[current].id === "done"
    /* The install ran and ended without success: its side step is failed. */
    readonly property bool installFailed: steps[current].id === "done" && Backend.events.status !== undefined
                                          && Backend.events.status !== 0

    function go(index) {
        if (index < 0 || index >= steps.length) {
            return;
        }
        current = index;
        reached = Math.max(reached, index);
        steps[index].page.entered();
        if (active) {
            problem.announceStep(i18nc("@info:status %1 the page's heading, %2 its step, %3 the steps", "%1, step %2 of %3",
                                       currentPage.heading || steps[index].title, index + 1, steps.length),
                                 currentPage.announcement || "");
        }
    }
    /* Next, as the button and Alt+Right both take it: not off the Summary,
     * whose next step is the install and is the button's alone. */
    readonly property bool canGoNext: !locked && currentPage.complete && !Backend.busy
                                      && steps[current].id !== "summary" && steps[current].id !== "repair"
    function stepBack() {
        if (!locked && current > 0) {
            go(current - 1);
            if (current === 0) {
                setRepairing(false);
            }
        }
    }
    function stepNext() {
        if (canGoNext) {
            go(current + 1);
        }
    }
    function indexOf(id) {
        for (let i = 0; i < steps.length; i++) {
            if (steps[i].id === id) {
                return i;
            }
        }
        return -1;
    }

    Component.onCompleted: {
        Backend.refreshProbe();
        Backend.refreshHardware();
        Backend.refreshLook();
        Backend.refreshApps();
        go(0);
    }

    Connections {
        target: Backend
        function onInstallFinished(ok) {
            quitDialog.close();
            root.go(root.indexOf("done"));
        }
    }

    /* Once the install has started the window stays open until it ends:
     * closing it would orphan nothing — kinstall runs to its end as root —
     * but would hide how it ended. While pkexec still waits for permission
     * nothing has been written, and the window may go: closing it ends
     * pkexec, and the request with it. Before the install, once any page
     * past Welcome has been reached the window holds answers that closing
     * loses, so it asks first, Back on Welcome included; a window that has
     * shown only Welcome holds only the time zone, chosen again in a
     * moment, and Done has nothing left to lose. */
    property bool closeAnyway: false
    readonly property bool hasAnswers: !locked && reached > 0
    onClosing: close => {
        if (closeAnyway) {
            return;
        }
        if (Backend.installing) {
            close.accepted = false;
            quitDialog.open();
        } else if (hasAnswers) {
            close.accepted = false;
            leaveDialog.open();
        }
    }

    /* Both prompts dim the page under them, in the window's own background
     * colour, so the page's text does not read through at the sheet's edges. */
    Kirigami.PromptDialog {
        id: quitDialog
        objectName: "quitDialog"
        QQC2.Overlay.modal: Rectangle {
            color: Qt.alpha(Kirigami.Theme.backgroundColor, 0.75)

            /* The popup sets the dim's opacity as it opens and closes. */
            Behavior on opacity {
                OpacityAnimator {
                    duration: Kirigami.Units.longDuration
                    easing.type: Easing.InOutQuad
                }
            }
        }
        readonly property bool started: Backend.events.started
        title: started ? i18nc("@title:dialog", "The install is still running")
                       : i18nc("@title:dialog", "The install is waiting for permission")
        subtitle: started
            ? i18n("The window stays open until the install ends: the disk is still being written, and its log is %1.", Backend.logPath)
            : i18n("The install has not started and nothing has been written. Closing the window now cancels it.")
        standardButtons: Kirigami.Dialog.NoButton
        customFooterActions: [
            Kirigami.Action {
                text: i18nc("@action:button", "Keep Watching")
                icon.name: "dialog-ok"
                onTriggered: quitDialog.close()
            },
            Kirigami.Action {
                visible: !quitDialog.started
                text: i18nc("@action:button", "Close Anyway")
                icon.name: "window-close"
                onTriggered: {
                    quitDialog.close();
                    root.closeAnyway = true;
                    root.close();
                }
            }
        ]
    }

    Kirigami.PromptDialog {
        id: leaveDialog
        objectName: "leaveDialog"
        QQC2.Overlay.modal: Rectangle {
            color: Qt.alpha(Kirigami.Theme.backgroundColor, 0.75)

            /* The popup sets the dim's opacity as it opens and closes. */
            Behavior on opacity {
                OpacityAnimator {
                    duration: Kirigami.Units.longDuration
                    easing.type: Easing.InOutQuad
                }
            }
        }
        title: i18nc("@title:dialog", "Leave the installer?")
        subtitle: i18n("The answers given so far are lost.")
        standardButtons: Kirigami.Dialog.NoButton
        /* The prompt opens on Keep Going, so Space (or Escape) keeps the
         * window and Quit is reached only by a deliberate Tab. */
        onOpened: leaveDialog.customFooterButton(keepGoing).forceActiveFocus(Qt.TabFocusReason)
        customFooterActions: [
            Kirigami.Action {
                id: keepGoing
                text: i18nc("@action:button", "Keep Going")
                icon.name: "go-next"
                onTriggered: leaveDialog.close()
            },
            Kirigami.Action {
                text: i18nc("@action:button", "Quit")
                icon.name: "application-exit"
                onTriggered: {
                    leaveDialog.close();
                    root.closeAnyway = true;
                    root.close();
                }
            }
        ]
    }

    Kirigami.PromptDialog {
        id: eraseDialog
        objectName: "eraseDialog"
        QQC2.Overlay.modal: Rectangle {
            color: Qt.alpha(Kirigami.Theme.backgroundColor, 0.75)

            /* The popup sets the dim's opacity as it opens and closes. */
            Behavior on opacity {
                OpacityAnimator {
                    duration: Kirigami.Units.longDuration
                    easing.type: Easing.InOutQuad
                }
            }
        }
        /* The disk by model, size and node, and what is on it by type,
         * label and size, in the Summary's words; Backend.probe is read
         * so a new probe names it again. */
        readonly property string disk: Backend.probe && Backend.answers.disk ? Backend.diskName(Backend.answers.disk) : ""
        readonly property string erased: Backend.probe && Backend.answers.disk ? Backend.diskErased(Backend.answers.disk) : ""
        /* On the reuse plan, the partitions formatted, as the Summary's
         * banner names them. */
        readonly property string root: Backend.probe && Backend.answers.root ? Backend.partitionName(Backend.answers.root) : ""
        readonly property string esp: Backend.probe && Backend.answers.esp ? Backend.partitionName(Backend.answers.esp) : ""
        title: i18nc("@title:dialog", "Start the install?")
        subtitle: Backend.answers.plan === "wipe"
            ? (eraseDialog.erased
               ? i18n("Everything on %1 will be erased: %2. There is no undo after this.", eraseDialog.disk, eraseDialog.erased)
               : i18n("Everything on %1 will be erased. There is no undo after this.", eraseDialog.disk))
            : Backend.answers.plan === "beside"
              ? i18n("KDOS is added in the unallocated space of %1. The partitions already on it are kept, but a partition table is about to be changed: have a backup.", eraseDialog.disk)
            : Backend.answers.formatEsp
              ? i18n("The root partition %1 and the EFI system partition %2 will be formatted. Other partitions are kept.",
                     eraseDialog.root, eraseDialog.esp)
              : i18n("The root partition %1 will be formatted. Other partitions are kept.", eraseDialog.root)
        standardButtons: Kirigami.Dialog.Cancel
        /* The prompt opens on Cancel, so Space (or Escape) dismisses it
         * and the erasing Install is reached only by a deliberate Tab.
         * A screen reader names the dialog by its title and then reads the
         * button the focus is on, never the sentence between them, so both
         * buttons carry that sentence, what is erased, as their
         * description. */
        onOpened: {
            const cancel = eraseDialog.standardButton(Kirigami.Dialog.Cancel);
            const install = eraseDialog.customFooterButton(installAction);
            for (const button of [cancel, install]) {
                if (button) {
                    button.Accessible.description = Qt.binding(() => eraseDialog.subtitle);
                }
            }
            cancel.forceActiveFocus(Qt.TabFocusReason);
        }
        customFooterActions: [
            Kirigami.Action {
                id: installAction
                text: i18nc("@action:button", "Install")
                icon.name: "run-install"
                onTriggered: {
                    eraseDialog.close();
                    root.go(root.indexOf("install"));
                }
            }
        ]
    }

    pageStack.initialPage: Kirigami.Page {
        id: wizard
        globalToolBarStyle: Kirigami.ApplicationHeaderStyle.None
        padding: 0

        RowLayout {
            anchors.fill: parent
            spacing: 0

            /* The steps: the done ones can be returned to, the ones ahead
             * cannot, because they have not been answered yet. Every row
             * stays enabled, because a disabled row is drawn greyed: the
             * current step would read as unavailable and the ones ahead
             * would be all but invisible. A click on a row that cannot be
             * returned to does nothing. */
            QQC2.ScrollView {
                Layout.fillHeight: true
                Layout.preferredWidth: Kirigami.Units.gridUnit * 11

                ListView {
                    id: stepList
                    model: root.steps
                    currentIndex: root.current
                    clip: true
                    Accessible.name: i18nc("@info:whatsthis", "Installation steps")
                    Accessible.role: Accessible.List

                    header: ColumnLayout {
                        width: stepList.width
                        spacing: Kirigami.Units.smallSpacing
                        Kirigami.Icon {
                            Layout.alignment: Qt.AlignHCenter
                            Layout.topMargin: Kirigami.Units.largeSpacing * 2
                            Layout.preferredWidth: Kirigami.Units.iconSizes.huge
                            Layout.preferredHeight: Kirigami.Units.iconSizes.huge
                            source: "start-here-kdos"
                            fallback: "system-software-install"
                        }
                        Kirigami.Heading {
                            Layout.alignment: Qt.AlignHCenter
                            Layout.bottomMargin: Kirigami.Units.largeSpacing * 2
                            level: 2
                            text: i18nc("@title", "KDOS")
                            font.family: Kirigami.Theme.fixedWidthFont.family
                        }
                    }

                    /* Each step a StepMark line: done, running for the
                     * page shown, waiting for the ones ahead. On Done the
                     * install and Done itself are both done, or both
                     * failed when the install ended without success. The
                     * shown row is drawn on the selection, so its mark and
                     * title take the selection's text colour. */
                    delegate: QQC2.ItemDelegate {
                        id: stepRow
                        required property var modelData
                        required property int index
                        width: ListView.view.width
                        text: modelData.title
                        readonly property bool outcome: modelData.id === "install" || modelData.id === "done"
                        readonly property string stepState: index > root.current ? "pending"
                            : outcome && root.steps[root.current].id === "done" ? (root.installFailed ? "failed" : "done")
                            : index === root.current ? "running" : "done"
                        readonly property bool reachable: index < root.current && !root.locked
                        highlighted: index === root.current
                        hoverEnabled: reachable
                        down: reachable && pressed
                        contentItem: RowLayout {
                            spacing: Kirigami.Units.largeSpacing
                            StepMark {
                                stepState: stepRow.stepState
                                highlighted: stepRow.highlighted
                                Accessible.ignored: true
                            }
                            QQC2.Label {
                                Layout.fillWidth: true
                                text: stepRow.text
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                                font.family: Kirigami.Theme.fixedWidthFont.family
                                font.bold: stepRow.highlighted
                                color: stepRow.highlighted ? Kirigami.Theme.highlightedTextColor
                                     : stepRow.stepState === "pending" ? Kirigami.Theme.disabledTextColor
                                     : Kirigami.Theme.textColor
                                Accessible.ignored: true
                            }
                        }
                        Accessible.name: stepState === "done"
                            ? i18nc("@info:whatsthis %1 is a step", "%1, done", modelData.title)
                            : stepState === "failed"
                                ? i18nc("@info:whatsthis %1 is a step", "%1, failed", modelData.title)
                            : stepState === "running"
                                ? i18nc("@info:whatsthis %1 is a step", "%1, current step", modelData.title)
                                : i18nc("@info:whatsthis %1 is a step", "%1, not yet", modelData.title)
                        onClicked: {
                            if (reachable) {
                                root.go(index);
                            }
                        }
                    }
                }
            }

            Kirigami.Separator {
                Layout.fillHeight: true
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 0

                /* The page's heading as a prompt: "> " in the link
                 * colour, then the heading, both in the fixed-width
                 * font. A screen reader hears the heading alone. */
                RowLayout {
                    Layout.fillWidth: true
                    Layout.margins: Kirigami.Units.largeSpacing * 2
                    Layout.bottomMargin: Kirigami.Units.largeSpacing
                    spacing: 0

                    Kirigami.Heading {
                        Layout.alignment: Qt.AlignTop
                        level: 1
                        text: "> "
                        font.family: Kirigami.Theme.fixedWidthFont.family
                        color: Kirigami.Theme.activeTextColor
                        Accessible.ignored: true
                    }
                    Kirigami.Heading {
                        objectName: "pageHeading"
                        Layout.fillWidth: true
                        level: 1
                        text: root.currentPage.heading || root.steps[root.current].title
                        font.family: Kirigami.Theme.fixedWidthFont.family
                        wrapMode: Text.Wrap
                    }
                }

                Kirigami.InlineMessage {
                    Layout.fillWidth: true
                    Layout.leftMargin: Kirigami.Units.largeSpacing * 2
                    Layout.rightMargin: Kirigami.Units.largeSpacing * 2
                    type: Kirigami.MessageType.Error
                    text: Backend.error
                    visible: Backend.error.length > 0
                }

                /* Every page stays alive while another is shown, so an
                 * answer survives going Back and Next again. */
                StackLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.leftMargin: Kirigami.Units.largeSpacing * 2
                    Layout.rightMargin: Kirigami.Units.largeSpacing * 2
                    currentIndex: pageIndexes.indexOf(root.steps[root.current].id)
                    readonly property var pageIndexes: ["welcome", "keyboard", "disk", "encryption", "account", "look",
                                                        "apps", "summary", "repair", "install", "done"]

                    WelcomePage {
                        id: welcomePage
                        onRepair: {
                            root.setRepairing(true);
                            root.go(root.indexOf("repair"));
                        }
                    }
                    KeyboardPage { id: keyboardPage }
                    DiskPage { id: diskPage }
                    EncryptionPage { id: encryptionPage }
                    AccountPage { id: accountPage }
                    LookPage { id: lookPage }
                    AppsPage { id: appsPage }
                    SummaryPage { id: summaryPage }
                    RepairPage { id: repairPage }
                    InstallPage {
                        id: installPage
                        clock: root.speech
                    }
                    DonePage {
                        id: donePage
                        onRetry: root.go(root.indexOf(root.repairing ? "repair" : "summary"))
                    }
                }

                Kirigami.Separator {
                    Layout.fillWidth: true
                    visible: !root.locked
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.margins: Kirigami.Units.largeSpacing
                    visible: !root.locked
                    spacing: Kirigami.Units.largeSpacing

                    ReasonButton {
                        objectName: "quitButton"
                        live: problem.text
                        text: i18nc("@action:button", "Quit")
                        icon.name: "application-exit"
                        /* The disabled Next takes no focus, so Quit is where
                         * Tab lands beside it: a screen reader speaks why
                         * the install cannot go on with Quit's name. */
                        /* No Alt+Q: the mnemonic would fire from inside a
                         * text field, and AltGr+Q types "@" on some layouts. */
                        Kirigami.MnemonicData.enabled: false
                        onClicked: root.close()
                    }
                    /* Why Next is disabled. A screen reader is told the
                     * reason 800 ms after the reason and the focused field
                     * have both held still, while the window is in front; a
                     * plain label would be read only when found. Announcing
                     * each change at once would speak the half-way reasons a
                     * page steps through as a field is typed in, and a reason
                     * that holds while a field is typed ("The two passwords
                     * do not match." through the whole of the second one) is
                     * half-way too until typing pauses. Nothing is
                     * announced while Backend is busy, so a probe's passing
                     * "Looking…" is never spoken; the reason it settles on
                     * is announced 800 ms after it ends. Orca drops an announcement that comes
                     * close behind another, so one due within 1500 ms of
                     * the last waits out the rest of that time instead.
                     * The reason just spoken is not spoken again while the
                     * page is unchanged.
                     *
                     * A page change is announced too, as the page's heading
                     * and its step ("Keyboard, step 2 of 10"): Next and
                     * Alt+Right leave the focus where it was, so nothing
                     * else tells a screen reader that the page changed. It
                     * goes out at once, or at the end of the gap after the
                     * last announcement. A page with an `announcement` (the
                     * Done page's message) has it spoken the gap after the
                     * heading, and the new page's reason waits the gap
                     * after both, so they arrive in that order.
                     * The gap is kept on root.speech, the clock the install
                     * console shares, so a heading never lands on the
                     * console's step or failure: the Done page's heading,
                     * which comes in the same turn as the failure, waits
                     * until the console holds nothing waiting, then the
                     * gap behind its last. */
                    QQC2.Label {
                        id: problem
                        objectName: "problem"
                        Layout.fillWidth: true
                        text: root.currentPage.complete ? "" : (root.currentPage.problem || "")
                        color: Kirigami.Theme.neutralTextColor
                        wrapMode: Text.Wrap
                        elide: Text.ElideRight
                        maximumLineCount: 2
                        Accessible.role: Accessible.StatusBar
                        Accessible.name: text
                        /* When this label's last announcement went out
                         * (Date.now()), what it said, and on which step. */
                        property real lastSpoken: 0
                        property string spokenText
                        property int spokenStep: -1
                        readonly property int gap: 1500
                        /* The page change waiting its turn and the page's
                         * announcement after it, and the last of each
                         * spoken. */
                        property string pendingHeading
                        property string spokenHeading
                        property string pendingFollow
                        property string spokenFollow
                        function retime() {
                            holdOff.stop();
                            settle.restart();
                        }
                        function announceStep(words, follow) {
                            pendingHeading = words;
                            pendingFollow = follow;
                            sayStep();
                        }
                        function sayStep() {
                            if (pendingHeading.length === 0 && pendingFollow.length === 0) {
                                return;
                            }
                            if (root.speech.queued > 0) {
                                stepWait.stop();
                                return;
                            }
                            const wait = root.speech.last + gap - Date.now();
                            if (wait > 0) {
                                stepWait.interval = wait;
                                stepWait.restart();
                                return;
                            }
                            lastSpoken = Date.now();
                            root.speech.last = lastSpoken;
                            if (pendingHeading.length > 0) {
                                spokenHeading = pendingHeading;
                                pendingHeading = "";
                                problem.Accessible.announce(spokenHeading);
                            } else {
                                spokenFollow = pendingFollow;
                                pendingFollow = "";
                                problem.Accessible.announce(spokenFollow);
                            }
                            if (pendingFollow.length > 0) {
                                stepWait.interval = gap;
                                stepWait.restart();
                            }
                        }
                        Timer {
                            id: stepWait
                            onTriggered: problem.sayStep()
                        }
                        /* The console's last waiting announcement has
                         * gone out: the page change follows the gap
                         * after it. */
                        Connections {
                            target: root.speech
                            function onQueuedChanged() {
                                if (root.speech.queued === 0) {
                                    problem.sayStep();
                                }
                            }
                        }
                        onTextChanged: retime()
                        Timer {
                            id: settle
                            interval: 800
                            onTriggered: {
                                if (problem.text.length === 0 || !root.active || Backend.busy) {
                                    return;
                                }
                                if (problem.text === problem.spokenText && root.current === problem.spokenStep) {
                                    return;
                                }
                                /* A page change and its announcement still
                                 * waiting go first. */
                                const ahead = (problem.pendingHeading.length > 0 ? 1 : 0) + (problem.pendingFollow.length > 0 ? 1 : 0);
                                const wait = root.speech.last + (1 + ahead) * problem.gap - Date.now();
                                if (wait > 0) {
                                    holdOff.interval = wait;
                                    holdOff.restart();
                                    return;
                                }
                                problem.lastSpoken = Date.now();
                                root.speech.last = problem.lastSpoken;
                                problem.spokenText = problem.text;
                                problem.spokenStep = root.current;
                                problem.Accessible.announce(problem.text);
                            }
                        }
                        /* The rest of the gap after the last announcement. */
                        Timer {
                            id: holdOff
                            onTriggered: settle.triggered()
                        }
                        Connections {
                            target: root
                            function onActiveChanged() {
                                problem.retime();
                            }
                            function onCurrentChanged() {
                                problem.retime();
                            }
                            function onActiveFocusItemChanged() {
                                problem.retime();
                            }
                        }
                        /* Each edit in the focused field restarts the settle. */
                        Connections {
                            target: root.activeFocusItem
                            ignoreUnknownSignals: true
                            function onTextChanged() {
                                problem.retime();
                            }
                        }
                        Connections {
                            target: Backend
                            function onBusyChanged() {
                                problem.retime();
                            }
                        }
                    }
                    QQC2.Button {
                        text: i18nc("@action:button", "Back")
                        icon.name: "go-previous"
                        enabled: root.current > 0
                        onClicked: root.stepBack()
                    }
                    ReasonButton {
                        objectName: "nextButton"
                        live: problem.text
                        readonly property bool last: root.steps[root.current].id === "summary"
                        readonly property bool repair: root.steps[root.current].id === "repair"
                        text: last ? i18nc("@action:button", "Install…")
                            : repair ? i18nc("@action:button", "Repair") : i18nc("@action:button", "Next")
                        icon.name: last ? "run-install" : repair ? "tools-wizard" : "go-next"
                        enabled: root.currentPage.complete && !Backend.busy
                        onClicked: {
                            if (last) {
                                eraseDialog.open();
                            } else {
                                /* A repair erases nothing, so it starts
                                 * with no dialog. */
                                root.go(root.current + 1);
                            }
                        }
                    }
                }
            }
        }
    }
}
