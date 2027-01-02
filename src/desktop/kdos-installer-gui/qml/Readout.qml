/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   Readout — facts as a system-information tool prints them
 *
 * A title over a rule of dashes as long as it, then one row per fact: the
 * key in the accent, padded with spaces to `keyChars` characters, and
 * the value after it in the text colour, everything in the fixed-width font
 * with its ligatures off, so a command or a path reads as typed. The padding
 * is spaces, not a column, so the keys line up because the face is
 * fixed-width, and several readouts on one page line up with each other when
 * given one `keyChars`, the longest key among them. A value too long for its
 * line wraps under itself, never under the key.
 *
 * Each row is { key, value, name }: `name` is the key as a screen reader
 * says it, the key itself when absent, and is read with the value as
 * "name: value".
 */

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

ColumnLayout {
    id: readout

    property string title
    property var rows: []
    /* The longest key, in characters. */
    readonly property int longestKey: {
        let n = 0;
        for (let i = 0; i < rows.length; i++) {
            n = Math.max(n, (rows[i].key || "").length);
        }
        return n;
    }
    property int keyChars: longestKey

    spacing: 0

    QQC2.Label {
        Layout.fillWidth: true
        visible: readout.title.length > 0
        text: readout.title
        textFormat: Text.PlainText
        font.family: Kirigami.Theme.fixedWidthFont.family
        font.bold: true
        color: Kirigami.Theme.activeTextColor
        elide: Text.ElideRight
        Accessible.role: Accessible.Heading
    }
    QQC2.Label {
        Layout.fillWidth: true
        Layout.bottomMargin: Kirigami.Units.smallSpacing
        visible: readout.title.length > 0
        text: "-".repeat(readout.title.length)
        textFormat: Text.PlainText
        font.family: Kirigami.Theme.fixedWidthFont.family
        color: Kirigami.Theme.disabledTextColor
        elide: Text.ElideRight
        Accessible.ignored: true
    }

    Repeater {
        model: readout.rows
        delegate: RowLayout {
            id: row
            required property var modelData
            Layout.fillWidth: true
            spacing: 0

            QQC2.Label {
                Layout.alignment: Qt.AlignTop
                text: (row.modelData.key || "") + " ".repeat(Math.max(0, readout.keyChars - (row.modelData.key || "").length) + 2)
                textFormat: Text.PlainText
                font.family: Kirigami.Theme.fixedWidthFont.family
                font.features: ({ "liga": 0, "calt": 0 })
                color: Kirigami.Theme.activeTextColor
                Accessible.ignored: true
            }
            QQC2.Label {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                text: row.modelData.value || ""
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                font.family: Kirigami.Theme.fixedWidthFont.family
                font.features: ({ "liga": 0, "calt": 0 })
                color: Kirigami.Theme.textColor
                Accessible.name: i18nc("@info:whatsthis %1 what a fact is, %2 the fact", "%1: %2",
                                       row.modelData.name || row.modelData.key || "", text)
            }
        }
    }
}
