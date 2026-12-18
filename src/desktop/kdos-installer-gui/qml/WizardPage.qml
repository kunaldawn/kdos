/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   WizardPage — what every page tells the wizard
 *
 * `complete` is whether Next may leave the page, and `problem` is the one
 * sentence that says why not, shown beside the button. `entered` fires each
 * time the page is shown, which is when a page that depends on another's
 * answers asks the backend again.
 *
 * Whatever takes the keyboard focus inside the page is scrolled into view,
 * with a spacing to spare: Tab onto a field below the fold would otherwise
 * leave the field being typed into hidden under the page's bottom edge.
 *
 * Every Kirigami.Heading in the page, a form's labels and section titles
 * among them (Kirigami.FormLayout draws both as headings), is set in the
 * fixed-width font, so the page's headings wear the terminal look without
 * each page asking for it. The heading over the page is the
 * window's, a prompt drawn by Main from `heading`. The font is set when the
 * page is made and again each time it is shown, which reaches a heading
 * made since, such as one a Repeater or a Loader added.
 */

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

QQC2.ScrollView {
    id: page

    property string heading
    property bool complete: true
    property string problem
    default property alias content: column.data

    signal entered()

    contentWidth: availableWidth
    QQC2.ScrollBar.horizontal.policy: QQC2.ScrollBar.AlwaysOff

    /* Scroll so that item, a descendant of the page's column, lies wholly
     * inside the viewport; an item taller than the viewport shows its top. */
    function ensureVisible(item) {
        const flick = page.contentItem as Flickable;
        if (!item || !flick) {
            return;
        }
        let up = item;
        while (up && up !== column) {
            up = up.parent;
        }
        if (!up) {
            return;
        }
        const r = item.mapToItem(flick.contentItem, 0, 0, item.width, item.height);
        const spare = Kirigami.Units.largeSpacing;
        let y = flick.contentY;
        if (r.y + r.height + spare > y + flick.height) {
            y = r.y + r.height + spare - flick.height;
        }
        if (r.y - spare < y) {
            y = r.y - spare;
        }
        flick.contentY = Math.max(0, Math.min(y, flick.contentHeight - flick.height));
    }

    /* Every Kirigami.Heading under `item` in the fixed-width font. */
    function terminalHeadings(item) {
        const kids = item.children;
        for (let i = 0; i < kids.length; i++) {
            if (kids[i] instanceof Kirigami.Heading) {
                kids[i].font.family = Kirigami.Theme.fixedWidthFont.family;
            }
            terminalHeadings(kids[i]);
        }
    }

    Component.onCompleted: terminalHeadings(column)

    Connections {
        target: page
        function onEntered() {
            page.terminalHeadings(column);
        }
    }

    Connections {
        target: page.Window.window
        enabled: page.visible
        function onActiveFocusItemChanged() {
            const item = page.Window.activeFocusItem;
            Qt.callLater(page.ensureVisible, item);
        }
    }

    ColumnLayout {
        id: column
        width: page.availableWidth
        spacing: Kirigami.Units.largeSpacing
    }
}
