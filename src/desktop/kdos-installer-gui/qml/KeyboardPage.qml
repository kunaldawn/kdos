/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   KeyboardPage — the layout the login screen and every session start with
 *
 * An XKB layout and variant, which the installed machine's login screen reads
 * through locale1 and the Keyboard page of System Settings shows; the text
 * consoles get its console map from libkbase's table, which the Encryption
 * page judges the disk passphrase against. On the live medium the choice is
 * also this session's layout from that moment (Backend.applyLiveLayout), so
 * the full name and the passwords typed on the later pages hold the
 * characters the same keys type at the installed machine's greeter. The
 * test field under the form is for trying the keys; nothing typed in it is
 * kept.
 *
 * The list opens on the chosen layout, centred, and comes back to it when
 * the search is emptied. A search that matches no layout says so in the
 * list's place. Tab or a click on a row gives the list the keyboard; Up,
 * Down, Page Up, Page Down, Home and End then choose as they move.
 *
 * The form under the list is one fixed width, so its labels stay put as the
 * layout changes: a field as wide as its text would move them with every
 * layout whose longest variant differs.
 */

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kitemmodels as KItemModels
import org.kdos.installer

WizardPage {
    id: page

    heading: i18nc("@title", "Keyboard")
    complete: Backend.answers.xkbLayout.length > 0
    problem: i18n("Choose a keyboard layout.")

    /* The chosen layout's row in the filtered list, or -1 when the filter
     * hides it: the row whose layout it is, read through the proxy as
     * choose() reads one. */
    function chosenRow() {
        for (let row = 0; row < proxy.count; ++row) {
            if (proxy.data(proxy.index(row, 0), KeyboardModel.LayoutRole) === Backend.answers.xkbLayout) {
                return row;
            }
        }
        return -1;
    }
    function showChosen() {
        const row = chosenRow();
        list.currentIndex = row;
        if (row >= 0) {
            list.positionViewAtIndex(row, ListView.Center);
        }
    }
    function choose(row) {
        const layout = proxy.data(proxy.index(row, 0), KeyboardModel.LayoutRole);
        if (layout && layout !== Backend.answers.xkbLayout) {
            Backend.answers.xkbLayout = layout;
            Backend.answers.xkbVariant = "";
            Backend.applyLiveLayout(layout, "");
        }
    }

    onEntered: Qt.callLater(showChosen)

    Kirigami.SearchField {
        id: search
        Layout.fillWidth: true
        placeholderText: i18nc("@info:placeholder", "Search layouts…")
        Accessible.name: i18nc("@label:textbox", "Search keyboard layouts")
        /* Alt with a printable key types nothing here: Alt+letter is a
         * shortcut chord everywhere else, and a stray "q" would empty the
         * list. Only Alt alone counts. Under xkb's default level-3 key
         * (lv3:ralt_switch) AltGr reaches Qt as a level-3 shift, not as
         * Qt.AltModifier, so AltGr+Q still types "@" on German; an option
         * that maps right Alt to Alt (lv3:ralt_alt) would make AltGr type
         * nothing here.
         * The Test field and the password fields keep every key. */
        Keys.onPressed: event => {
            if (event.modifiers === Qt.AltModifier && event.text.length > 0 && event.text.charCodeAt(0) >= 0x20) {
                event.accepted = true;
            }
        }
        /* After the proxy has filtered, which the same change drives. The
         * list's current row follows the chosen layout among the matches,
         * none when the filter hides it: a row kept from before the filter
         * would be framed when Tab enters the list without being chosen. */
        onTextChanged: Qt.callLater(() => {
            if (search.text.length === 0) {
                page.showChosen();
            } else {
                list.currentIndex = page.chosenRow();
                list.positionViewAtBeginning();
            }
        })
    }

    QQC2.Frame {
        Layout.fillWidth: true
        Layout.preferredHeight: Kirigami.Units.gridUnit * 16
        padding: 0

        QQC2.ScrollView {
            anchors.fill: parent

            ListView {
                id: list
                objectName: "layouts"
                clip: true
                activeFocusOnTab: true
                keyNavigationEnabled: true
                Accessible.name: i18nc("@label:listbox", "Keyboard layouts")
                Accessible.role: Accessible.List
                onCurrentIndexChanged: {
                    if (activeFocus && currentIndex >= 0) {
                        page.choose(currentIndex);
                    }
                }
                /* Entering, the frame lands on the chosen layout, or on
                 * the first match, which it chooses, when the filter hides
                 * the chosen one: the framed row is always the chosen one,
                 * so End on the last match chooses it like any other key. */
                onActiveFocusChanged: {
                    if (!activeFocus || count === 0) {
                        return;
                    }
                    const row = page.chosenRow();
                    currentIndex = row >= 0 ? row : 0;
                    page.choose(currentIndex);
                }
                /* Up and Down are the view's own; a page is as many
                 * layouts as the list shows whole. */
                Keys.onPressed: event => {
                    const step = Math.max(1, Math.floor(height / (currentItem ? currentItem.height : height)));
                    let to = currentIndex;
                    if (event.key === Qt.Key_PageUp) {
                        to -= step;
                    } else if (event.key === Qt.Key_PageDown) {
                        to += step;
                    } else if (event.key === Qt.Key_Home) {
                        to = 0;
                    } else if (event.key === Qt.Key_End) {
                        to = count - 1;
                    } else {
                        return;
                    }
                    currentIndex = Math.max(0, Math.min(to, count - 1));
                    page.choose(currentIndex);
                    positionViewAtIndex(currentIndex, ListView.Contain);
                    event.accepted = true;
                }
                model: KItemModels.KSortFilterProxyModel {
                    id: proxy
                    sourceModel: Backend.keyboards
                    filterRoleName: "description"
                    filterString: search.text
                    filterCaseSensitivity: Qt.CaseInsensitive
                }
                delegate: QQC2.ItemDelegate {
                    id: layoutRow
                    required property string layout
                    required property string description
                    required property int index
                    width: ListView.view.width
                    text: description
                    highlighted: layout === Backend.answers.xkbLayout
                    Accessible.name: highlighted
                        ? i18nc("@info:whatsthis %1 is a keyboard layout", "%1, chosen", description)
                        : description
                    /* The choice first, then the keyboard: the list given
                     * the keyboard puts its current row on the chosen
                     * layout. */
                    onClicked: {
                        page.choose(index);
                        list.currentIndex = index;
                        list.forceActiveFocus(Qt.MouseFocusReason);
                    }
                    /* The list's current row, framed while the list has
                     * the keyboard: the delegates take no focus of their
                     * own, so nothing else shows where Up and Down start. */
                    Rectangle {
                        anchors.fill: parent
                        z: 1
                        visible: layoutRow.ListView.isCurrentItem && list.activeFocus
                        color: "transparent"
                        border.color: Kirigami.Theme.focusColor
                        border.width: 2
                        radius: Kirigami.Units.cornerRadius
                    }
                }
            }
        }

        Kirigami.PlaceholderMessage {
            objectName: "noMatch"
            anchors.centerIn: parent
            width: parent.width - Kirigami.Units.gridUnit * 4
            visible: list.count === 0 && search.text.length > 0
            text: i18nc("@info:placeholder %1 is the search text", "No layout matches “%1”", search.text)
            explanation: i18nc("@info:placeholder", "Search by the layout's English name, such as German or French.")
        }
    }

    Kirigami.FormLayout {
        id: form
        Layout.fillWidth: true

        readonly property real fieldWidth: Kirigami.Units.gridUnit * 20

        QQC2.Label {
            Kirigami.FormData.label: i18nc("@label", "Layout:")
            Layout.preferredWidth: form.fieldWidth
            Layout.maximumWidth: form.fieldWidth
            elide: Text.ElideRight
            text: Backend.keyboards.description(Backend.answers.xkbLayout)
            Accessible.name: i18nc("@info:whatsthis", "Layout: %1", text)
        }

        QQC2.ComboBox {
            id: variant
            Kirigami.FormData.label: i18nc("@label:listbox", "Variant:")
            Layout.preferredWidth: form.fieldWidth
            Layout.maximumWidth: form.fieldWidth
            readonly property var pairs: Backend.keyboards.variants(Backend.answers.xkbLayout)
            model: {
                const names = [];
                for (let i = 1; i < pairs.length; i += 2) {
                    names.push(pairs[i]);
                }
                return names;
            }
            currentIndex: {
                for (let i = 0; i < pairs.length; i += 2) {
                    if (pairs[i] === Backend.answers.xkbVariant) {
                        return i / 2;
                    }
                }
                return 0;
            }
            popup.width: width
            Accessible.name: i18nc("@label:listbox", "Keyboard variant")
            onActivated: index => {
                Backend.answers.xkbVariant = pairs[index * 2];
                Backend.applyLiveLayout(Backend.answers.xkbLayout, Backend.answers.xkbVariant);
            }
        }

        QQC2.TextField {
            Kirigami.FormData.label: i18nc("@label:textbox", "Test:")
            Layout.preferredWidth: form.fieldWidth
            Layout.maximumWidth: form.fieldWidth
            placeholderText: i18nc("@info:placeholder", "Type here to try the layout")
            Accessible.name: i18nc("@label:textbox", "Type here to try the layout")
        }
    }
}
