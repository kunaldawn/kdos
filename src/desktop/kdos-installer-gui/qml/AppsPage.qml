/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   AppsPage — which applications the new system gets, and what they bring
 *
 * One tree, Backend.appTree: the native groups (/ports/groups) with their
 * programs, and the catalogue's boxed groups with their applications, every
 * row a tri-state box, filtered by the search field. The tree's picks reach
 * the answers in Backend the moment they change, and each change asks for a
 * resolution (Backend.resolve, `kinstall --dump resolve`): the "Will be
 * installed" panel lists what it gives, each package with why it comes, and
 * the totals; the tree takes from it each row's "+N packages" and the
 * programs a ticked one needs, which stay ticked while it is. Every row's
 * size is the apps dump's, read from the release's package index, before
 * anything is ticked; a resolution fills in one the dump did not give. A
 * size nobody knows, as with no index, says so: never 0.
 *
 * How the native programs arrive is said once, above the tree, from the
 * plan's `binhost`, `network` and `medium`: downloaded ready to run into the
 * new system during the install when the medium names a binary host and the
 * network answers, installed from the medium when it carries that binary
 * host itself (the full offline ISO), and recorded for `kdos update install
 * --pending` otherwise. The binary host is called KDOS's package server in
 * every variant, as the Summary and the terminal installer do: the words a
 * person who has never heard of a binary host reads. The command stands on a
 * line of its own. With no network on a medium that names a package server
 * and does not carry it, a Connect to a Network button under the text opens
 * System Settings' network page (Backend.openNetworkSettings), and the plan
 * is asked for again when that window closes. The page asks for the plan as
 * it opens (Backend.checkPlan): the Disk page asks only on the erase plan,
 * and the Summary's comes after this page. Until the plan answers, the fact
 * is unknown and the text names both routes, since a missing key read as
 * "no binary host" would tell a medium that names one it downloads nothing.
 * Boxed applications are recorded and built after the first login, and the
 * page says so, because a person must not find out at the first login that
 * nothing was installed.
 *
 * THE TREE IS ONE TAB STOP, the row the keyboard is on. Up and Down move
 * between the rows shown, Right expands a group or steps into it, Left
 * collapses it or steps out to its group, Page Up and Page Down move as many
 * rows as the page shows, Home and End go to the ends, and Space ticks. A
 * click on a row gives it the keyboard as well as the tick. Each row's accessible name says what it is, whether it is
 * ticked and why, what it brings and its size. The tree is as tall as its
 * rows and the page scrolls it, so the row with the keyboard is scrolled
 * into view like any other field; a row expanded or collapsed rebuilds the
 * rows, and the keyboard is given back to the row it was on.
 *
 * THE PACKAGE LIST IS ONE TAB STOP too, framed while it holds the keyboard:
 * the package the keyboard is on holds the focus, so a screen reader says
 * it and the page scrolls to it. Up and Down move a package at a time, Page
 * Up and Page Down a list's height, Home and End to the ends. Beside the
 * tree the panel fills the view's height and stays in it while the tree
 * scrolls, its list giving way down to 4 grid units; a panel that needs
 * more than the view scrolls with the page until its bottom meets the
 * view's, and stays there. Under the tree the list is kept to 16 grid
 * units. Either way the totals under the list can always be brought into
 * sight, and stay in sight with it.
 */

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kdos.installer

WizardPage {
    id: page

    heading: i18nc("@title", "Applications")
    readonly property var answers: Backend.answers
    readonly property var tree: Backend.appTree
    readonly property var resolution: Backend.resolution
    readonly property var packages: resolution.packages || []
    readonly property var boxedPicks: resolution.boxed || []
    readonly property var refused: resolution.refused || []
    readonly property var nativeGroups: Backend.apps.native || []
    readonly property var groups: Backend.apps.groups || []
    readonly property var nativeIds: nativeGroups.map(g => g.id)

    /* true, false, or undefined while the plan has not said. */
    readonly property var binhost: Backend.plan.binhost
    /* The binary host is on this medium: no network is needed. */
    readonly property bool fromMedium: binhost === true && Backend.plan.medium === true
    /* A binary host named, not on this medium, and no network to reach it
     * over: the programs are recorded and installed after the first boot. */
    readonly property bool offline: binhost === true && !fromMedium && Backend.plan.network === false
    /* The command that installs recorded programs, in the form the new
     * system's first account can run: the Account page comes before this
     * one, so its answer stands; sudo for an administrator, which the
     * setup wizard's account always is, root's password otherwise. */
    readonly property string pendingCommand: answers.admin || answers.oem
        ? "sudo kdos update install --pending"
        : "su -c 'kdos update install --pending'"

    /* The panel beside the tree when the tree keeps about 30 grid units
     * beside it, below the tree otherwise: a page under 46 grid units, a
     * window under about 1,060 pixels at the shipped font. A 1024 x 768
     * screen and the window's opening size of 58 grid units put it below,
     * where the tree's descriptions are not cut short. */
    readonly property bool wide: availableWidth >= Kirigami.Units.gridUnit * 46
    /* The page's scrolling view, which the panel keeps to. */
    readonly property Flickable view: contentItem as Flickable
    /* The tree's row the keyboard is on, its one Tab stop. */
    property int currentRow: 0

    onEntered: {
        Backend.refreshApps();
        Backend.checkPlan();
        Backend.resolve();
    }

    /* A plan that changes while the page is shown asks for the apps dump
     * and the resolution again, which read the package index if the first
     * root probe's fetch, which runs on detached, has written it since:
     * the rows then take the index's sizes and the resolution its
     * packages. Only a root probe fetches the index, so a network joined
     * after it brings none to this page. */
    Connections {
        target: Backend
        enabled: page.visible
        function onPlanChanged() {
            Backend.refreshApps();
            Backend.resolve();
        }
    }

    /* A new filter, or a dump with other rows, starts the tree again: the
     * two branches open, and every group too while a filter narrows them. */
    Connections {
        target: page.tree
        function onModelReset() {
            Qt.callLater(page.openTree);
        }
    }
    Component.onCompleted: openTree()

    function openTree() {
        if (search.text.trim().length > 0) {
            treeView.expandRecursively();
        } else {
            for (let r = treeView.rows - 1; r >= 0; --r) {
                if (treeView.depth(r) === 0) {
                    treeView.expand(r);
                }
            }
        }
        currentRow = Math.max(0, Math.min(currentRow, treeView.rows - 1));
    }

    /* The keyboard onto row `r`, built first if a rebuild is pending. */
    function focusRow(r) {
        if (r < 0 || r >= treeView.rows) {
            return;
        }
        treeView.forceLayout();
        const item = treeView.itemAtCell(Qt.point(0, r));
        /* The row takes the keyboard and then becomes the current one: the
         * row that had it may not leave the Tab chain while it holds it. */
        if (item) {
            item.forceActiveFocus(Qt.TabFocusReason);
        } else {
            currentRow = r;
        }
    }

    function parentRow(r) {
        const d = treeView.depth(r);
        for (let i = r - 1; i >= 0; --i) {
            if (treeView.depth(i) < d) {
                return i;
            }
        }
        return r;
    }

    /* A row's size, or that it is not known; a boxed one is the
     * catalogue's estimate. */
    function sizeText(bytes, estimate) {
        if (bytes === undefined || bytes === null || bytes < 0) {
            return i18nc("@info a size not known", "size unknown");
        }
        return estimate ? i18nc("@info an estimate", "~%1", Backend.formatSize(bytes)) : Backend.formatSize(bytes);
    }

    /* A total of the resolution, or that it is not known. */
    function totalText(bytes) {
        if (bytes === undefined || bytes === null) {
            return i18nc("@info a total not known", "unknown");
        }
        return bytes < 0 ? i18nc("@info %1 a size", "%1 short", Backend.formatSize(-bytes)) : Backend.formatSize(bytes);
    }

    /* Whether a row is ticked, and why when nobody ticked it. */
    function stateText(row) {
        if (row.present) {
            return i18nc("@info", "already in the system");
        }
        if (row.locked) {
            return i18nc("@info %1 the ticked programs that need it", "ticked, needed by %1", row.neededBy.join(", "));
        }
        if (row.why.length > 0) {
            return row.tickState === Qt.Checked ? i18nc("@info %1 the Japanese keyboard", "ticked for %1", row.why)
                 : row.tickState === Qt.PartiallyChecked ? i18nc("@info %1 the Japanese keyboard", "partly ticked, suggested for %1", row.why)
                 : i18nc("@info %1 the Japanese keyboard", "not ticked, suggested for %1", row.why);
        }
        return row.tickState === Qt.Checked ? i18nc("@info", "ticked")
             : row.tickState === Qt.PartiallyChecked ? i18nc("@info", "partly ticked")
             : i18nc("@info", "not ticked");
    }

    /* A row as a screen reader says it. */
    function rowName(row) {
        const parts = [row.name];
        if (row.depth === 1) {
            parts.push(i18nc("@info a row of the tree", "group"));
        }
        parts.push(stateText(row));
        if (row.extraCount > 0 && !row.locked) {
            parts.push(i18ncp("@info", "%1 more package", "%1 more packages", row.extraCount));
        }
        if (row.runtime.length > 0) {
            parts.push(i18nc("@info %1 a runtime", "comes with %1", row.runtime));
        }
        if (!row.present) {
            parts.push(sizeText(row.size, row.kind === "boxed" || row.itemId === "boxed"));
        }
        if (row.hasChildren) {
            parts.push(row.expanded ? i18nc("@info a group of the tree", "expanded") : i18nc("@info a group of the tree", "collapsed"));
        }
        return parts.join(", ");
    }

    /* Why a package of the resolution comes: picked, singly or in the
     * groups named, and needed by the other picks named. kinstall names
     * only ports in `needed_by` and says `picked` for a chosen group's
     * member, so the groups a picked package comes in are the chosen ones
     * whose members hold it; a group id in `needed_by` is read as one too. */
    function reason(p) {
        const by = p.needed_by || [];
        if (!p.picked) {
            return i18nc("@info %1 what needs it", "needed by %1", by.join(", "));
        }
        const inGroups = (page.answers.groups || []).filter(id => {
            const g = page.nativeGroups.find(n => n.id === id);
            return by.indexOf(id) >= 0 || (g !== undefined && (g.members || []).some(m => m.name === p.name));
        });
        const others = by.filter(id => page.nativeIds.indexOf(id) < 0);
        const picked = inGroups.length > 0 ? i18nc("@info %1 groups", "picked in %1", inGroups.join(", ")) : i18nc("@info", "picked");
        return others.length > 0 ? i18nc("@info %1 picked %2 what else needs it", "%1; needed by %2", picked, others.join(", ")) : picked;
    }

    /* A boxed application's name, from the apps dump. */
    function appName(id) {
        for (const g of page.groups) {
            for (const m of g.members || []) {
                if (m.id === id) {
                    return m.name || id;
                }
            }
        }
        return id;
    }

    QQC2.Label {
        Layout.fillWidth: true
        visible: page.nativeGroups.length > 0
        wrapMode: Text.Wrap
        /* With no binary host named, or no network, nothing is downloaded
         * during the install: the text says what the Summary page says,
         * before the choice. The command stands on a line of its own, so the
         * label's wrapping never splits it at a space. */
        text: page.fromMedium
            ? i18n("KDOS applications are installed ready to run into the new system during the install from a medium attached to this computer, with no network needed.")
            : page.offline
            ? i18n("No network was found, so the install only records the KDOS applications chosen here, and this installs them after the first boot once there is a network:\n%1", page.pendingCommand)
            : page.binhost === true
            ? i18n("KDOS applications are downloaded ready to run into the new system during the install. This needs a network; without one the choice is kept, and this installs it later:\n%1", page.pendingCommand)
            : page.binhost === false
            ? i18n("This system names no package server to download KDOS applications from, so the install only records the ones chosen here, and this installs them once one answers:\n%1", page.pendingCommand)
            : i18n("KDOS applications are downloaded ready to run into the new system during the install when KDOS's package server answers over the network; otherwise the choice is kept, and this installs it later:\n%1", page.pendingCommand)
    }

    /* Only where the plan found no network and a package server may be
     * named and is not on this medium: joining one here lets the install
     * download the programs rather than record them. With no package
     * server, or with it on the medium, a network changes nothing. */
    QQC2.Button {
        visible: page.nativeGroups.length > 0 && page.binhost !== false && !page.fromMedium && Backend.plan.network === false
        enabled: !Backend.networkSettingsRunning
        icon.name: "network-wireless"
        text: i18nc("@action:button", "Connect to a Network…")
        Accessible.description: i18nc("@info:whatsthis", "Opens the network settings; the page checks for a network again when they close")
        onClicked: Backend.openNetworkSettings()
    }

    QQC2.Label {
        Layout.fillWidth: true
        visible: page.groups.length === 0
        wrapMode: Text.Wrap
        text: i18n("This medium carries no application catalogue. Boxed applications are installed later from Discover.")
    }

    Kirigami.SearchField {
        id: search
        objectName: "search"
        Layout.fillWidth: true
        visible: page.nativeGroups.length > 0 || page.groups.length > 0
        placeholderText: i18nc("@info:placeholder", "Search applications…")
        Accessible.name: i18nc("@info:whatsthis", "Search applications by name or description")
        onTextChanged: page.tree.setFilter(text)
        Keys.onDownPressed: page.focusRow(page.currentRow)
    }

    GridLayout {
        id: split
        Layout.fillWidth: true
        columns: page.wide ? 2 : 1
        columnSpacing: Kirigami.Units.largeSpacing
        rowSpacing: Kirigami.Units.largeSpacing

        ColumnLayout {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignTop
            spacing: 0

            QQC2.Label {
                Layout.fillWidth: true
                visible: treeView.rows === 0 && search.text.trim().length > 0
                wrapMode: Text.Wrap
                color: Kirigami.Theme.disabledTextColor
                text: i18nc("@info %1 what was typed", "No application matches “%1”.", search.text.trim())
            }

            TreeView {
                id: treeView
                objectName: "tree"
                Layout.fillWidth: true
                Layout.preferredHeight: contentHeight
                model: page.tree
                /* The page scrolls; the tree is as tall as its rows. */
                interactive: false
                clip: true
                /* A delegate holds the keyboard; one reused for another
                 * row would take it there. */
                reuseItems: false
                /* The current row is the tree's one Tab stop: a TreeView that
                 * took Tab itself would hold the keyboard with no row to
                 * frame and no key that moves or ticks. */
                activeFocusOnTab: false
                keyNavigationEnabled: false
                pointerNavigationEnabled: false
                columnWidthProvider: function () {
                    return treeView.width;
                }
                onWidthChanged: forceLayout()
                onRowsChanged: page.currentRow = Math.max(0, Math.min(page.currentRow, rows - 1))
                Accessible.role: Accessible.Tree
                Accessible.name: i18nc("@info:whatsthis", "Applications")

                delegate: QQC2.CheckDelegate {
                    id: node
                    required property TreeView treeView
                    required property bool expanded
                    required property bool hasChildren
                    required property int depth
                    required property int row
                    required property string name
                    required property string description
                    required property real size
                    required property int tickState
                    required property bool locked
                    required property var neededBy
                    required property string why
                    required property string kind
                    required property int extraCount
                    required property string itemId
                    required property string runtime
                    required property bool present

                    objectName: "row:" + node.kind + ":" + node.itemId
                    implicitWidth: node.treeView.width
                    /* The indicator sits at the start of the padding: each
                     * level steps it in, after the expander's room. */
                    horizontalPadding: Kirigami.Units.smallSpacing + node.depth * Kirigami.Units.gridUnit + expander.width
                    rightPadding: Kirigami.Units.largeSpacing
                    focusPolicy: node.row === page.currentRow ? Qt.StrongFocus : Qt.ClickFocus
                    onActiveFocusChanged: {
                        if (activeFocus) {
                            page.currentRow = node.row;
                        }
                    }
                    text: node.name
                    tristate: true
                    checkState: node.tickState
                    /* The tick is the tree's: a locked or present row
                     * refuses it, and a group ticks its programs. */
                    nextCheckState: function () {
                        page.tree.toggle(node.treeView.index(node.row, 0));
                        return node.tickState;
                    }
                    Accessible.name: page.rowName(node)
                    Accessible.description: node.description

                    Keys.onPressed: event => {
                        const forward = node.mirrored ? Qt.Key_Left : Qt.Key_Right;
                        const back = node.mirrored ? Qt.Key_Right : Qt.Key_Left;
                        if (event.key === Qt.Key_Up) {
                            page.focusRow(node.row - 1);
                        } else if (event.key === Qt.Key_Down) {
                            page.focusRow(node.row + 1);
                        } else if (event.key === Qt.Key_Home) {
                            page.focusRow(0);
                        } else if (event.key === Qt.Key_End) {
                            page.focusRow(node.treeView.rows - 1);
                        } else if (event.key === Qt.Key_PageUp || event.key === Qt.Key_PageDown) {
                            const step = Math.max(1, Math.floor(page.availableHeight / node.height));
                            const to = node.row + (event.key === Qt.Key_PageUp ? -step : step);
                            page.focusRow(Math.max(0, Math.min(to, node.treeView.rows - 1)));
                        } else if (event.key === forward && node.hasChildren) {
                            if (node.expanded) {
                                page.focusRow(node.row + 1);
                            } else {
                                node.treeView.expand(node.row);
                                Qt.callLater(page.focusRow, node.row);
                            }
                        } else if (event.key === back) {
                            if (node.hasChildren && node.expanded) {
                                node.treeView.collapse(node.row);
                                Qt.callLater(page.focusRow, node.row);
                            } else if (node.depth > 0) {
                                page.focusRow(page.parentRow(node.row));
                            }
                        } else {
                            return;
                        }
                        event.accepted = true;
                    }

                    /* The keyboard's place, framed: the delegate's own focus
                     * is a faint shade beside the tick, which a ticked row
                     * hides. */
                    Rectangle {
                        anchors.fill: parent
                        z: 1
                        visible: node.visualFocus
                        color: "transparent"
                        border.color: Kirigami.Theme.focusColor
                        border.width: 2
                        radius: Kirigami.Units.cornerRadius
                    }

                    QQC2.ToolButton {
                        id: expander
                        x: node.mirrored ? node.width - width - Kirigami.Units.smallSpacing - node.depth * Kirigami.Units.gridUnit
                                         : Kirigami.Units.smallSpacing + node.depth * Kirigami.Units.gridUnit
                        anchors.verticalCenter: parent.verticalCenter
                        width: Kirigami.Units.iconSizes.small + Kirigami.Units.smallSpacing * 2
                        height: width
                        padding: 0
                        opacity: node.hasChildren ? 1 : 0
                        enabled: node.hasChildren
                        focusPolicy: Qt.NoFocus
                        display: QQC2.AbstractButton.IconOnly
                        icon.name: node.expanded ? "go-down-symbolic" : node.mirrored ? "go-previous-symbolic" : "go-next-symbolic"
                        icon.width: Kirigami.Units.iconSizes.small
                        icon.height: Kirigami.Units.iconSizes.small
                        text: node.expanded ? i18nc("@action:button", "Collapse") : i18nc("@action:button", "Expand")
                        Accessible.ignored: true
                        onClicked: node.treeView.toggleExpanded(node.row)
                    }

                    contentItem: RowLayout {
                        spacing: Kirigami.Units.largeSpacing
                        /* The name keeps its width; the description takes
                         * what is left and gives way first. */
                        QQC2.Label {
                            text: node.name
                            font.bold: node.depth === 0
                            elide: Text.ElideRight
                            Layout.preferredWidth: implicitWidth
                            Layout.minimumWidth: Math.min(implicitWidth, Kirigami.Units.gridUnit * 5)
                        }
                        QQC2.Label {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 0
                            text: node.description
                            elide: Text.ElideRight
                            color: Kirigami.Theme.disabledTextColor
                        }
                        QQC2.Label {
                            readonly property string status: node.present ? i18nc("@info", "already in the system")
                                : node.locked ? i18nc("@info %1 the ticked programs that need it", "needed by %1", node.neededBy.join(", "))
                                : node.why.length > 0 ? (node.tickState === Qt.Unchecked ? i18nc("@info %1 the Japanese keyboard", "Suggested for %1", node.why)
                                                                                       : i18nc("@info %1 the Japanese keyboard", "Ticked for %1", node.why))
                                : node.extraCount > 0 ? i18ncp("@info more packages a program brings", "+%1 package", "+%1 packages", node.extraCount)
                                : node.runtime.length > 0 ? i18nc("@info %1 a runtime", "with %1", node.runtime)
                                : ""
                            visible: status.length > 0
                            text: status
                            elide: Text.ElideRight
                            Layout.maximumWidth: Kirigami.Units.gridUnit * 12
                            color: node.locked ? Kirigami.Theme.neutralTextColor : Kirigami.Theme.disabledTextColor
                        }
                        QQC2.Label {
                            visible: !node.present
                            text: page.sizeText(node.size, node.kind === "boxed" || node.itemId === "boxed")
                            color: Kirigami.Theme.disabledTextColor
                            font.family: Kirigami.Theme.fixedWidthFont.family
                        }
                    }
                }
            }
        }

        /* Beside the tree the panel is as tall as the part of the split the
         * view shows, and is drawn over that part as the page scrolls the
         * tree under it: its slot in the split holds its place at a height
         * that does not move with the scroll, so scrolling never changes
         * what there is to scroll. Its list takes what the rest of the
         * panel leaves, down to 4 grid units. The rest is never squeezed:
         * a panel whose rest and that floor need more than the view shows
         * is as tall as they need, and the scroll takes it down with its
         * bottom kept to the view's, so the totals come into view and stay
         * there. Under the tree it is as tall as it needs, the list kept to
         * 16 grid units so the totals follow close below. */
        Item {
            id: panelSlot
            Layout.alignment: Qt.AlignTop
            Layout.fillWidth: !page.wide
            Layout.preferredWidth: page.wide ? Kirigami.Units.gridUnit * 16 : -1
            Layout.preferredHeight: page.wide ? Math.max(panel.leastHeight, Math.min(panel.implicitHeight, page.availableHeight - Kirigami.Units.largeSpacing)) : panel.implicitHeight

            QQC2.Frame {
                id: panel
                objectName: "willInstall"
                /* What of the split the view shows, in the page's content. */
                readonly property real scrolled: page.view ? page.view.contentY : 0
                readonly property real shownTop: Math.max(scrolled, split.y)
                readonly property real shownBottom: Math.min(scrolled + page.availableHeight - Kirigami.Units.largeSpacing, split.y + split.height)
                /* The panel with its list at the list's floor. */
                readonly property real leastHeight: implicitHeight - (packageList.visible ? Math.max(0, packageList.Layout.preferredHeight - packageList.Layout.minimumHeight) : 0)
                width: parent.width
                height: page.wide ? Math.max(leastHeight, Math.min(implicitHeight, Math.max(shownBottom - shownTop, Kirigami.Units.gridUnit * 8))) : parent.height
                y: !page.wide ? 0 : Math.max(0, Math.min(height <= shownBottom - shownTop ? shownTop - split.y : shownBottom - split.y - height, split.height - height))
                Accessible.role: Accessible.Grouping
                Accessible.name: i18nc("@title", "Will be installed")

                ColumnLayout {
                    anchors.fill: parent
                    spacing: Kirigami.Units.smallSpacing

                    RowLayout {
                        Layout.fillWidth: true
                        Kirigami.Heading {
                            Layout.fillWidth: true
                            level: 4
                            text: i18nc("@title", "Will be installed")
                        }
                        QQC2.BusyIndicator {
                            visible: Backend.resolving
                            running: visible
                            implicitWidth: Kirigami.Units.iconSizes.smallMedium
                            implicitHeight: Kirigami.Units.iconSizes.smallMedium
                            Accessible.name: i18nc("@info:status", "Working out what the choice needs")
                        }
                    }

                    QQC2.Label {
                        objectName: "resolveError"
                        Layout.fillWidth: true
                        visible: (page.resolution.error || "").length > 0
                        wrapMode: Text.Wrap
                        color: Kirigami.Theme.negativeTextColor
                        text: i18n("What the chosen applications need could not be worked out: %1 They are still installed with what they need.", page.resolution.error || "")
                    }

                    QQC2.Label {
                        objectName: "sourceNote"
                        Layout.fillWidth: true
                        visible: page.resolution.source === "recipes"
                        wrapMode: Text.Wrap
                        color: Kirigami.Theme.disabledTextColor
                        text: i18n("No package index could be read, so this comes from the recipes on this medium, and no size is known.")
                    }

                    QQC2.Label {
                        Layout.fillWidth: true
                        visible: !Backend.resolving && page.packages.length === 0 && page.boxedPicks.length === 0 && page.refused.length === 0 && !page.resolution.error
                        wrapMode: Text.Wrap
                        color: Kirigami.Theme.disabledTextColor
                        text: i18n("Nothing beyond the base system.")
                    }

                    ListView {
                        id: packageList
                        objectName: "packages"
                        Layout.fillWidth: true
                        Layout.fillHeight: page.wide
                        Layout.minimumHeight: Math.min(contentHeight, Kirigami.Units.gridUnit * 4)
                        Layout.preferredHeight: page.wide ? contentHeight : Math.min(contentHeight, Kirigami.Units.gridUnit * 16)
                        visible: count > 0
                        clip: true
                        model: page.packages
                        boundsBehavior: Flickable.StopAtBounds
                        activeFocusOnTab: true
                        keyNavigationEnabled: true
                        highlightMoveDuration: 0
                        highlightResizeDuration: 0
                        Accessible.role: Accessible.List
                        Accessible.name: i18ncp("@info:whatsthis", "%1 package", "%1 packages", count)
                        QQC2.ScrollBar.vertical: QQC2.ScrollBar {
                            id: packageBar
                        }
                        /* The keyboard's place, framed over the package. */
                        highlight: Rectangle {
                            z: 2
                            visible: packageList.activeFocus
                            color: "transparent"
                            border.color: Kirigami.Theme.focusColor
                            border.width: 2
                            radius: Kirigami.Units.cornerRadius
                        }

                        /* Up and Down are the view's own; a page is as many
                         * packages as the list shows whole. */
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
                            positionViewAtIndex(currentIndex, ListView.Contain);
                            event.accepted = true;
                        }

                        delegate: ColumnLayout {
                            id: pkg
                            required property var modelData
                            /* Clear of the scroll bar, which lies over the list. */
                            width: ListView.view.width - (packageBar.visible ? packageBar.width + Kirigami.Units.smallSpacing : 0)
                            spacing: 0
                            /* The current package takes the list's keyboard. */
                            focus: pkg.ListView.isCurrentItem
                            Accessible.role: Accessible.ListItem
                            Accessible.focusable: true
                            Accessible.focused: pkg.activeFocus
                            Accessible.name: i18nc("@info:whatsthis %1 package %2 why %3 size", "%1, %2, %3",
                                                   pkg.modelData.name + " " + (pkg.modelData.version || ""), page.reason(pkg.modelData),
                                                   page.sizeText(pkg.modelData.installed, false))
                            RowLayout {
                                Layout.fillWidth: true
                                QQC2.Label {
                                    Layout.fillWidth: true
                                    text: pkg.modelData.name + " " + (pkg.modelData.version || "")
                                    elide: Text.ElideRight
                                    font.family: Kirigami.Theme.fixedWidthFont.family
                                }
                                QQC2.Label {
                                    text: page.sizeText(pkg.modelData.installed, false)
                                    color: Kirigami.Theme.disabledTextColor
                                    font.family: Kirigami.Theme.fixedWidthFont.family
                                }
                            }
                            QQC2.Label {
                                Layout.fillWidth: true
                                Layout.bottomMargin: Kirigami.Units.smallSpacing
                                text: page.reason(pkg.modelData)
                                elide: Text.ElideRight
                                color: Kirigami.Theme.disabledTextColor
                            }
                        }
                    }

                    /* A pick the release's solver refused (the package server
                     * does not hold it) is not installed with the rest: the
                     * Packs step warns and records it for `kdos update install
                     * --pending`. The solver's own line says why. */
                    Kirigami.Heading {
                        objectName: "refusedHeading"
                        level: 5
                        visible: page.refused.length > 0
                        text: i18nc("@title", "Not installed now")
                    }
                    Repeater {
                        model: page.refused
                        delegate: ColumnLayout {
                            id: refusal
                            required property var modelData
                            objectName: "refused:" + refusal.modelData.name
                            Layout.fillWidth: true
                            spacing: 0
                            Accessible.role: Accessible.StaticText
                            Accessible.name: i18nc("@info:whatsthis %1 program %2 why", "%1, not installed now: %2", refusal.modelData.name, refusal.modelData.why)
                            QQC2.Label {
                                Layout.fillWidth: true
                                text: refusal.modelData.name
                                elide: Text.ElideRight
                                color: Kirigami.Theme.neutralTextColor
                                font.family: Kirigami.Theme.fixedWidthFont.family
                            }
                            QQC2.Label {
                                Layout.fillWidth: true
                                Layout.bottomMargin: Kirigami.Units.smallSpacing
                                text: refusal.modelData.why
                                wrapMode: Text.Wrap
                                color: Kirigami.Theme.disabledTextColor
                            }
                        }
                    }
                    QQC2.Label {
                        Layout.fillWidth: true
                        visible: page.refused.length > 0
                        wrapMode: Text.Wrap
                        color: Kirigami.Theme.disabledTextColor
                        text: i18n("The install warns about each and records it for %1.", "kdos update install --pending")
                    }

                    Kirigami.Heading {
                        level: 5
                        visible: page.boxedPicks.length > 0
                        text: i18nc("@title", "Built after the first login")
                    }
                    Repeater {
                        model: page.boxedPicks
                        delegate: RowLayout {
                            id: boxed
                            required property var modelData
                            Layout.fillWidth: true
                            Accessible.role: Accessible.StaticText
                            Accessible.name: i18nc("@info:whatsthis %1 application %2 runtime %3 size", "%1, comes with %2, %3",
                                                   page.appName(boxed.modelData.id), boxed.modelData.runtime, page.sizeText(boxed.modelData.bytes, true))
                            QQC2.Label {
                                Layout.fillWidth: true
                                text: page.appName(boxed.modelData.id)
                                elide: Text.ElideRight
                            }
                            QQC2.Label {
                                text: i18nc("@info %1 a runtime", "with %1", boxed.modelData.runtime)
                                color: Kirigami.Theme.disabledTextColor
                            }
                            QQC2.Label {
                                text: page.sizeText(boxed.modelData.bytes, true)
                                color: Kirigami.Theme.disabledTextColor
                                font.family: Kirigami.Theme.fixedWidthFont.family
                            }
                        }
                    }

                    Kirigami.Separator {
                        Layout.fillWidth: true
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        columnSpacing: Kirigami.Units.largeSpacing
                        rowSpacing: 0
                        QQC2.Label {
                            text: i18nc("@label", "Download:")
                        }
                        QQC2.Label {
                            objectName: "download"
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignRight
                            font.family: Kirigami.Theme.fixedWidthFont.family
                            text: page.totalText(page.resolution.download)
                        }
                        QQC2.Label {
                            text: i18nc("@label", "On disk:")
                        }
                        QQC2.Label {
                            objectName: "installed"
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignRight
                            font.family: Kirigami.Theme.fixedWidthFont.family
                            text: page.totalText(page.resolution.installed)
                        }
                        QQC2.Label {
                            text: i18nc("@label free space on the new disk", "Free after:")
                        }
                        QQC2.Label {
                            objectName: "freeAfter"
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignRight
                            font.family: Kirigami.Theme.fixedWidthFont.family
                            color: page.resolution.free_after < 0 ? Kirigami.Theme.negativeTextColor : Kirigami.Theme.textColor
                            text: page.totalText(page.resolution.free_after)
                        }
                    }
                }
            }
        }
    }

    /* The tree's boxed picks as they stand: the apps dump's route is the
     * answers' as the page was entered, and a tick since does not ask for
     * the dump again. */
    Kirigami.InlineMessage {
        objectName: "boxedNote"
        Layout.fillWidth: true
        visible: page.groups.length > 0
        type: Kirigami.MessageType.Information
        text: (page.answers.apps || []).length > 0
            ? i18n("Boxed applications are recorded on the new disk, and the first login offers to build them; that needs a network and takes minutes per application. Nothing is built during the install.")
            : i18n("No boxed application is chosen; Discover installs applications later.")
    }

    QQC2.CheckBox {
        text: i18nc("@option:check", "Keep the box images this live session has")
        checked: page.answers.alienApps
        onToggled: page.answers.alienApps = checked
    }
    QQC2.Label {
        Layout.fillWidth: true
        Layout.leftMargin: Kirigami.Units.gridUnit * 2
        wrapMode: Text.Wrap
        color: Kirigami.Theme.disabledTextColor
        text: i18n("The container images the live session pulled or built, usually none: the medium ships no ready-made images. Its boxes are made for the account kdos, so they are kept only when the account keeps that name, never on an OEM install.")
    }
}
