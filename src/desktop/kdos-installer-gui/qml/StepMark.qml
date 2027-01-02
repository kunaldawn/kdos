/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   StepMark — a step's state as a boot log marks it
 *
 * `[ OK ]` done, `[ .. ]` running, `[FAIL]` failed, `[SKIP]` skipped, and
 * `[    ]` for a step still waiting and for any state the event stream does
 * not send, so a new state reads as not yet rather than as done. Every mark
 * is six cells wide in the fixed-width font, so the titles after a column of
 * marks start in one column. The mark is in a colour role: done in the link
 * colour, the accent held to the text floor; running in the neutral colour;
 * failed in the negative colour; skipped and waiting dimmed; on the
 * selection, all in the selection's text colour.
 *
 * A screen reader hears `words`, the state in words, never the brackets.
 */

import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

QQC2.Label {
    id: mark

    /* The state, as EventStream's step rows name it. */
    property string stepState
    /* Drawn on the selection, where the selection's text colour is the
     * one that reads. */
    property bool highlighted: false

    readonly property string words: stepState === "done" ? i18nc("@info:whatsthis a step's state", "done")
                                  : stepState === "running" ? i18nc("@info:whatsthis a step's state", "running")
                                  : stepState === "failed" ? i18nc("@info:whatsthis a step's state", "failed")
                                  : stepState === "skipped" ? i18nc("@info:whatsthis a step's state", "skipped")
                                  : i18nc("@info:whatsthis a step's state", "waiting")

    text: stepState === "done" ? "[ OK ]"
        : stepState === "running" ? "[ .. ]"
        : stepState === "failed" ? "[FAIL]"
        : stepState === "skipped" ? "[SKIP]"
        : "[    ]"
    textFormat: Text.PlainText
    font.family: Kirigami.Theme.fixedWidthFont.family
    font.features: ({ "liga": 0, "calt": 0 })
    font.bold: stepState === "running" || stepState === "failed"
    color: highlighted ? Kirigami.Theme.highlightedTextColor
         : stepState === "done" ? Kirigami.Theme.activeTextColor
         : stepState === "running" ? Kirigami.Theme.neutralTextColor
         : stepState === "failed" ? Kirigami.Theme.negativeTextColor
         : Kirigami.Theme.disabledTextColor
    Accessible.role: Accessible.StaticText
    Accessible.name: words
}
