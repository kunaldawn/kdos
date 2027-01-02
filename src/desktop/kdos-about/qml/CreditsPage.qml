/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   CreditsPage.qml — the projects KDOS is made from
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami

import org.kdos.about

Kirigami.ScrollablePage {
    id: page

    title: i18nc("@title", "Credits")

    header: QQC2.Label {
        padding: Kirigami.Units.largeSpacing
        wrapMode: Text.WordWrap
        text: i18nc("@info", "KDOS is put together from the work of other projects. These are the ones it rests on most; the Licences page names every one.")
    }

    ListView {
        id: list

        objectName: "creditList"

        /* A section is read from a role, and a plain list's rows have none. */
        model: ListModel {
            id: rows
            Component.onCompleted: {
                for (const credit of About.credits) {
                    append(credit);
                }
            }
        }
        currentIndex: -1
        activeFocusOnTab: true
        Keys.onReturnPressed: (currentItem as QQC2.ItemDelegate)?.clicked()
        Keys.onEnterPressed: (currentItem as QQC2.ItemDelegate)?.clicked()
        section.property: "section"
        section.delegate: Kirigami.ListSectionHeader {
            required property string section

            width: ListView.view.width
            text: section
        }

        delegate: QQC2.ItemDelegate {
            id: row

            required property string name
            required property string part
            required property string url

            width: ListView.view.width
            highlighted: ListView.isCurrentItem
            Accessible.name: name
            Accessible.description: part
            onClicked: About.openLink(url)

            contentItem: RowLayout {
                spacing: Kirigami.Units.largeSpacing

                Entry {
                    selected: row.highlighted || row.down
                    title: row.name
                    subtitle: row.part
                    subtitleWrap: Text.WordWrap
                }
                Kirigami.Icon {
                    implicitWidth: Kirigami.Units.iconSizes.small
                    implicitHeight: Kirigami.Units.iconSizes.small
                    source: "open-link-symbolic"
                }
            }
        }

        Kirigami.PlaceholderMessage {
            anchors.centerIn: parent
            width: parent.width - Kirigami.Units.gridUnit * 2
            visible: list.count === 0
            icon.name: "user-identity"
            text: i18nc("@info:placeholder", "The credits are missing from this machine")
        }
    }
}
