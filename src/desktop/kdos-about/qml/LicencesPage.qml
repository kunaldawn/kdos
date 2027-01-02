/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   LicencesPage.qml — every installed package, and its licence
 *
 * KDOS's own text is the first row, open from the start where the window has
 * room for both columns.
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami

import org.kdos.about

Kirigami.ScrollablePage {
    id: page

    property Item textPage: null

    title: i18nc("@title", "Licences")

    function open(name: string, title: string, version: string, license: string, homepage: string): void {
        const shown = {
            "packageName": name,
            "title": title,
            "version": version,
            "license": license,
            "homepage": homepage
        };
        const stack = (QQC2.ApplicationWindow.window as Kirigami.ApplicationWindow)?.pageStack;
        if (!stack) {
            return;
        }
        if (stack.depth > 1 && page.textPage) {
            Object.assign(page.textPage, shown);
        } else {
            page.textPage = stack.push(Qt.resolvedUrl("LicencePage.qml"), shown);
        }
        stack.currentIndex = 1;
    }

    function openFirst(): void {
        const stack = (QQC2.ApplicationWindow.window as Kirigami.ApplicationWindow)?.pageStack;
        if (!About.listing && list.count > 0 && page.textPage === null && stack?.wideMode) {
            list.openRow(0);
        }
    }

    Component.onCompleted: {
        About.loadPackages();
        Qt.callLater(openFirst);
    }

    Connections {
        target: About
        function onListingChanged(): void {
            Qt.callLater(page.openFirst);
        }
    }

    header: ColumnLayout {
        spacing: 0

        Kirigami.SearchField {
            id: search

            Layout.fillWidth: true
            Layout.margins: Kirigami.Units.smallSpacing
            placeholderText: i18nc("@info:placeholder", "Name or licence…")
            Accessible.name: i18nc("@label:textbox", "Search the packages by name or licence")
            onTextChanged: About.packages.search = text
            Component.onCompleted: text = About.packages.search
        }
        QQC2.Label {
            Layout.fillWidth: true
            Layout.leftMargin: Kirigami.Units.largeSpacing
            Layout.bottomMargin: Kirigami.Units.smallSpacing
            font: Kirigami.Theme.smallFont
            text: i18ncp("@info", "%1 entry", "%1 entries", list.count)
            visible: !About.listing
        }
        Kirigami.Separator {
            Layout.fillWidth: true
        }
    }

    ListView {
        id: list

        objectName: "packageList"

        function openRow(i: int): void {
            currentIndex = i;
            (itemAtIndex(i) as QQC2.ItemDelegate)?.clicked();
        }

        model: About.packages
        reuseItems: true
        currentIndex: -1
        activeFocusOnTab: true
        keyNavigationEnabled: true
        Keys.onReturnPressed: openRow(currentIndex)
        Keys.onEnterPressed: openRow(currentIndex)
        Keys.onSpacePressed: openRow(currentIndex)

        delegate: QQC2.ItemDelegate {
            id: row

            required property int index
            required property string name
            required property string title
            required property string version
            required property string license
            required property string homepage

            width: ListView.view.width
            highlighted: page.textPage !== null && (page.textPage as LicencePage)?.packageName === name
            Accessible.name: title
            Accessible.description: license
            onClicked: {
                list.currentIndex = index;
                page.open(name, title, version, license, homepage);
            }

            contentItem: Entry {
                selected: row.highlighted || row.down
                title: row.version.length > 0 ? i18nc("@item:inlistbox %1 is a package, %2 its version", "%1 %2", row.title, row.version) : row.title
                subtitle: row.license.length > 0 ? row.license : i18nc("@info", "Licence not recorded")
            }
        }

        Kirigami.PlaceholderMessage {
            anchors.centerIn: parent
            width: parent.width - Kirigami.Units.gridUnit * 2
            visible: list.count === 0 && !About.listing
            icon.name: "edit-none"
            text: i18nc("@info:placeholder", "No package matches")
        }
        QQC2.BusyIndicator {
            anchors.centerIn: parent
            visible: About.listing
            running: visible
            Accessible.name: i18nc("@info:progress", "Reading the package list")
        }
    }
}
