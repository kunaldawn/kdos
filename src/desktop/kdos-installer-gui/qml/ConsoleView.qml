/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   ConsoleView — the install's lines as they come, as a terminal shows them
 *
 * One row per line of the event stream's LogModel, in the fixed-width font
 * with its ligatures off, as the Konsole profiles have it, so `==>` and `->`
 * read as typed, each kind in its colour role: a command in the text colour, what it
 * printed dimmed, a note and a warning in the neutral colour, a step begun
 * in bold and the failure in the negative colour. Nothing here is a colour
 * of its own; the session's scheme decides them all.
 *
 * FOLLOWING. The view keeps to the newest line while `follow` holds. Any
 * move the reader makes away from the end (a drag, the wheel, the scroll
 * bar, Up, Page Up, Home) stops that, so a line read is not pulled away; a
 * move that ends at the bottom, End, Follow, or the log cleared for an
 * install run again starts it again, so a run that fails ends on its
 * failure wherever the reader left the last one. The jump is
 * instant: there is no scrolling animation to turn off for reduced motion.
 *
 * SPEAKING. The stream is static text a screen reader reads when it is
 * navigated to, never as it arrives: a copy sends lines faster than speech.
 * The view itself, the Tab stop, is a named panel whose description gives
 * its keys, and it keeps the focus itself: it has no current row, since a
 * list view hands its focus on to its current row, and the focus event
 * would then name that row, the log's first line, in the static-text role,
 * which a reader passes over in silence.
 * A step begun, a warning and the failure are announced, one at least
 * `gap` ms after the last, since Orca drops an announcement that comes close
 * behind another; a step waiting its turn gives way to the step after it,
 * and once the install has `ended` a step still waiting is dropped, since
 * it would be spoken after the Done page's heading.
 * With a `clock`, an object whose `last` the window's other announcements
 * also keep, the gap is measured from whichever announcement went out last
 * and this view's own are written there, so the page headings and the
 * console wait for each other; the clock's `queued` is how many this view
 * holds waiting, and a page heading waits until none is, so the failure
 * goes out before the Done page's heading and not after it.
 * Only the console with `speaks` announces, so two views of one log never
 * say a line twice.
 */

import QtCore
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Dialogs
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kdos.installer

ColumnLayout {
    id: term

    /* The LogModel shown. */
    property var log
    property bool follow: true
    property bool maximised: false
    property bool canMaximise: true
    property bool canSave: true
    property bool speaks: true
    /* The install still runs: the cursor stands after the last line. */
    property bool running: false
    /* The whole install's progress, 0..1, shown in the header while
     * maximised hides the page's own bar; below 0 shows none. */
    property real progress: -1
    readonly property bool reducedMotion: Kirigami.Units.longDuration <= 1
    readonly property int gap: 1500
    /* The announcements waiting their turn, oldest first, and when this
     * view's last went out (Date.now()). */
    property var pending: []
    property real lastSpoken: 0
    /* The announcement clock shared with the window, or null. */
    property var clock: null
    /* The install has ended, however it ended; false again when a retry
     * starts the next run, whose steps are announced. */
    property bool ended: false

    onEndedChanged: {
        if (ended) {
            pending = pending.filter(p => p.kind !== "step");
        }
    }
    onPendingChanged: {
        if (clock) {
            clock.queued = pending.length;
        }
    }

    /* Ask where to save the whole log, and save it there. */
    function save() {
        saveDialog.open();
    }

    function toEnd() {
        follow = true;
        lines.positionViewAtEnd();
    }

    /* Deferred to the next turn of the event loop, after the rows have
     * their heights, and only while still following then: a move made in
     * between wins. */
    function pin() {
        if (follow) {
            lines.positionViewAtEnd();
        }
    }

    /* After a move of the reader's: following again only at the end. */
    function moved() {
        follow = lines.atYEnd;
    }

    function scrollBy(dy) {
        follow = false;
        const top = lines.originY;
        const bottom = Math.max(top, lines.originY + lines.contentHeight - lines.height);
        lines.contentY = Math.max(top, Math.min(bottom, lines.contentY + dy));
        if (dy > 0) {
            moved();
        }
    }

    spacing: Kirigami.Units.smallSpacing

    RowLayout {
        Layout.fillWidth: true
        spacing: Kirigami.Units.smallSpacing

        Kirigami.Heading {
            Layout.fillWidth: true
            level: 4
            text: i18nc("@title:group", "Console")
            font.family: Kirigami.Theme.fixedWidthFont.family
            elide: Text.ElideRight
        }
        QQC2.ToolButton {
            objectName: "follow"
            text: i18nc("@action:button keep to the newest line", "Follow")
            icon.name: "go-bottom"
            display: term.width < Kirigami.Units.gridUnit * 20 ? QQC2.AbstractButton.IconOnly : QQC2.AbstractButton.TextBesideIcon
            enabled: !term.follow
            onClicked: term.toEnd()
            QQC2.ToolTip.text: i18nc("@info:tooltip", "Keep to the newest line")
            QQC2.ToolTip.visible: hovered
            QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
        }
        QQC2.ToolButton {
            objectName: "maximise"
            visible: term.canMaximise
            checkable: true
            checked: term.maximised
            text: term.maximised ? i18nc("@action:button", "Restore") : i18nc("@action:button", "Maximise")
            icon.name: term.maximised ? "view-restore" : "view-fullscreen"
            display: term.width < Kirigami.Units.gridUnit * 20 ? QQC2.AbstractButton.IconOnly : QQC2.AbstractButton.TextBesideIcon
            onToggled: term.maximised = checked
            QQC2.ToolTip.text: term.maximised ? i18nc("@info:tooltip", "Show the steps again") : i18nc("@info:tooltip", "Let the console fill the page")
            QQC2.ToolTip.visible: hovered
            QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
        }
        QQC2.ToolButton {
            objectName: "save"
            visible: term.canSave
            enabled: term.log !== null && term.log !== undefined && term.log.total > 0
            text: i18nc("@action:button", "Save Log…")
            icon.name: "document-save"
            display: term.width < Kirigami.Units.gridUnit * 20 ? QQC2.AbstractButton.IconOnly : QQC2.AbstractButton.TextBesideIcon
            onClicked: term.save()
            QQC2.ToolTip.text: i18nc("@info:tooltip", "Save every line of the install to a file")
            QQC2.ToolTip.visible: hovered
            QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
        }
    }

    QQC2.ProgressBar {
        Layout.fillWidth: true
        visible: term.maximised && term.progress >= 0
        from: 0
        to: 1
        value: Math.max(0, term.progress)
        Accessible.name: i18nc("@info:whatsthis", "Install progress")
    }

    QQC2.Frame {
        Layout.fillWidth: true
        Layout.fillHeight: true
        padding: Kirigami.Units.smallSpacing
        Kirigami.Theme.colorSet: Kirigami.Theme.View
        Kirigami.Theme.inherit: false
        background: Rectangle {
            color: Kirigami.Theme.backgroundColor
            border.color: lines.activeFocus ? Kirigami.Theme.focusColor : Kirigami.Theme.disabledTextColor
            border.width: 1
            radius: Kirigami.Units.cornerRadius
        }

        ListView {
            id: lines
            objectName: "lines"
            anchors.fill: parent
            clip: true
            model: term.log
            boundsBehavior: Flickable.StopAtBounds
            activeFocusOnTab: true
            currentIndex: -1
            reuseItems: true
            Accessible.role: Accessible.Grouping
            Accessible.name: i18nc("@label", "Install console")
            Accessible.description: i18nc("@info accessible description of the install console",
                                          "The install's output. Up, Down, Page Up and Page Down scroll it, Home goes to the first line and End to the newest.")

            QQC2.ScrollBar.vertical: QQC2.ScrollBar {
                id: bar
                onPressedChanged: {
                    if (pressed) {
                        term.follow = false;
                    } else {
                        term.moved();
                    }
                }
            }

            delegate: Text {
                required property string line
                required property string kind
                width: ListView.view.width - bar.width
                text: line
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                font.family: Kirigami.Theme.fixedWidthFont.family
                font.pointSize: Kirigami.Theme.fixedWidthFont.pointSize
                font.features: ({ "liga": 0, "calt": 0 })
                font.bold: kind === "step" || kind === "fail"
                color: kind === "fail" ? Kirigami.Theme.negativeTextColor
                     : kind === "warn" || kind === "note" ? Kirigami.Theme.neutralTextColor
                     : kind === "out" ? Kirigami.Theme.disabledTextColor
                     : Kirigami.Theme.textColor
                Accessible.role: Accessible.StaticText
                Accessible.name: text
            }

            /* The cursor, a block after the last line while the install
             * runs: steady under reduced motion, else blinking. */
            footer: Text {
                text: "█"
                visible: term.running
                font: Kirigami.Theme.fixedWidthFont
                color: Kirigami.Theme.textColor
                opacity: term.reducedMotion || blink.on ? 1 : 0
                Accessible.ignored: true
                Timer {
                    id: blink
                    property bool on: true
                    interval: 530
                    repeat: true
                    running: term.running && !term.reducedMotion && term.visible
                    onTriggered: on = !on
                    onRunningChanged: on = true
                }
            }

            onMovementStarted: term.follow = false
            onMovementEnded: term.moved()
            onContentHeightChanged: Qt.callLater(term.pin)
            onHeightChanged: Qt.callLater(term.pin)

            Keys.onPressed: event => {
                const line = metrics.height;
                switch (event.key) {
                case Qt.Key_Up:
                    term.scrollBy(-line);
                    break;
                case Qt.Key_Down:
                    term.scrollBy(line);
                    break;
                case Qt.Key_PageUp:
                    term.scrollBy(-lines.height);
                    break;
                case Qt.Key_PageDown:
                    term.scrollBy(lines.height);
                    break;
                case Qt.Key_Home:
                    term.follow = false;
                    lines.positionViewAtBeginning();
                    break;
                case Qt.Key_End:
                    term.toEnd();
                    break;
                default:
                    return;
                }
                event.accepted = true;
            }
        }
    }

    function speakNext() {
        if (pending.length === 0) {
            return;
        }
        const wait = Math.max(lastSpoken, clock ? clock.last : 0) + gap - Date.now();
        if (wait > 0) {
            spacer.interval = wait;
            spacer.restart();
            return;
        }
        /* The clock is written before the queue shrinks: an announcement
         * waiting for the queue to empty measures its gap from this one. */
        const next = pending[0];
        lastSpoken = Date.now();
        if (clock) {
            clock.last = lastSpoken;
        }
        pending = pending.slice(1);
        lines.Accessible.announce(next.text);
        if (pending.length > 0) {
            spacer.interval = gap;
            spacer.restart();
        }
    }

    FontMetrics {
        id: metrics
        font: Kirigami.Theme.fixedWidthFont
    }

    Timer {
        id: spacer
        onTriggered: term.speakNext()
    }

    /* Pinned on every line the model adds, which its countChanged reports
     * past the display cap too, and not on the view's count: past the cap a
     * line is one row out at the top and one in at the bottom, so the view's
     * count, and with rows that wrap its content height, stand still while
     * the newest line moves on. */
    Connections {
        target: term.log
        function onCountChanged() {
            Qt.callLater(term.pin);
        }
        function onModelReset() {
            term.toEnd();
        }
    }

    Connections {
        target: term.log
        enabled: term.speaks
        function onAnnounce(kind, text) {
            if (kind === "step" && term.ended) {
                return;
            }
            const words = kind === "step" ? i18nc("@info:status %1 is an install step", "%1 started", text)
                        : kind === "warn" ? i18nc("@info:status", "Warning: %1", text)
                        : i18nc("@info:status", "The install failed: %1", text);
            const queue = kind === "step" ? term.pending.filter(p => p.kind !== "step") : term.pending.slice();
            queue.push({ kind: kind, text: words });
            term.pending = queue;
            if (!spacer.running) {
                term.speakNext();
            }
        }
    }

    FileDialog {
        id: saveDialog
        title: i18nc("@title:window", "Save the Install Log")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "log"
        nameFilters: [i18nc("@item:inlistbox", "Log files (*.log)"), i18nc("@item:inlistbox", "All files (*)")]
        currentFolder: StandardPaths.writableLocation(StandardPaths.HomeLocation)
        selectedFile: StandardPaths.writableLocation(StandardPaths.HomeLocation) + "/kinstall.log"
        onAccepted: Backend.saveLog(selectedFile)
    }
}
