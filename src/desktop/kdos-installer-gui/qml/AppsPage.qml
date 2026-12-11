/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   AppsPage — which applications the new system gets, and how
 *
 * Two kinds, as kinstall reads them. The native groups (/ports/groups) are
 * downloaded ready to run into the new system during the install when the
 * medium names a binary host and the network answers, or installed from the
 * medium when it carries that binary host itself (the full offline ISO), and
 * recorded for `kdos update install --pending` otherwise; the header and each
 * row's accessible name say which, from the plan's `binhost`, `network` and
 * `medium`, and call the binary host KDOS's package server in every variant,
 * as the Summary and the terminal installer do: the words a person who has
 * never heard of a binary host reads. The header puts the command on a line
 * of its own. With no network on a medium that names a package server and
 * does not carry it, a Connect to a Network button under the header opens
 * System Settings' network page (Backend.openNetworkSettings), and the plan
 * is asked for again when that window closes. The page
 * asks for the plan as it opens (Backend.checkPlan): the Disk page asks only
 * on the erase plan, and the Summary's comes after this page. Until the plan
 * answers, the fact is unknown and the text names both routes, since a
 * missing key read as "no binary host" would tell a medium that names one it
 * downloads nothing. The language group the keyboard or the time zone points
 * at starts ticked, and says so; each names how many ports it installs, a
 * meta-port member counted by kinstall as the ports it depends on. The
 * catalogue's groups are boxed applications, recorded and offered by the
 * first login, which builds them. The page says how each arrives, because a
 * person must not find out at the first login that nothing was installed.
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
    readonly property var groups: Backend.apps.groups || []
    readonly property var nativeGroups: Backend.apps.native || []

    /* true, false, or undefined while the plan has not said. */
    readonly property var binhost: Backend.plan.binhost
    /* The binary host is on this medium: no network is needed. */
    readonly property bool fromMedium: binhost === true && Backend.plan.medium === true
    /* A binary host named, not on this medium, and no network to reach it
     * over: the groups are recorded and installed after the first boot. */
    readonly property bool offline: binhost === true && !fromMedium && Backend.plan.network === false
    /* The command that installs recorded groups, in the form the new
     * system's first account can run: the Account page comes before this
     * one, so its answer stands; sudo for an administrator, which the
     * setup wizard's account always is, root's password otherwise. */
    readonly property string pendingCommand: answers.admin || answers.oem
        ? "sudo kdos update install --pending"
        : "su -c 'kdos update install --pending'"

    onEntered: {
        Backend.refreshApps();
        Backend.checkPlan();
    }

    Kirigami.Heading {
        level: 3
        visible: page.nativeGroups.length > 0
        text: i18nc("@title:group", "KDOS applications")
    }

    QQC2.Label {
        Layout.fillWidth: true
        visible: page.nativeGroups.length > 0
        wrapMode: Text.Wrap
        /* With no binary host named, or no network, nothing is downloaded
         * during the install: the header says what the Summary page says,
         * before the choice. The command stands on a line of its own, so the label's
         * wrapping never splits it at a space. */
        text: page.fromMedium
            ? i18n("Native programs, installed ready to run into the new system during the install from this medium, with no network needed.")
            : page.offline
            ? i18n("Native programs. No network was found, so the install only records the groups chosen here, and this installs them after the first boot once there is a network:\n%1", page.pendingCommand)
            : page.binhost === true
            ? i18n("Native programs, downloaded ready to run into the new system during the install. This needs a network; without one the choice is kept, and this installs it later:\n%1", page.pendingCommand)
            : page.binhost === false
            ? i18n("Native programs. This system names no package server to download them from, so the install only records the groups chosen here, and this installs them once one answers:\n%1", page.pendingCommand)
            : i18n("Native programs, downloaded ready to run into the new system during the install when KDOS's package server answers over the network; otherwise the choice is kept, and this installs it later:\n%1", page.pendingCommand)
    }

    /* Only where the plan found no network and a package server may be
     * named and is not on this medium: joining one here lets the install
     * download the groups rather than record them. With no package server,
     * or with it on the medium, a network changes nothing. */
    QQC2.Button {
        visible: page.nativeGroups.length > 0 && page.binhost !== false && !page.fromMedium && Backend.plan.network === false
        enabled: !Backend.networkSettingsRunning
        icon.name: "network-wireless"
        text: i18nc("@action:button", "Connect to a Network…")
        Accessible.description: i18nc("@info:whatsthis", "Opens the network settings; the page checks for a network again when they close")
        onClicked: Backend.openNetworkSettings()
    }

    Repeater {
        model: page.nativeGroups
        delegate: QQC2.CheckDelegate {
            id: nativeGroup
            required property var modelData
            Layout.fillWidth: true
            /* A delegate takes no focus by default, which leaves a
             * keyboard no way to tick the group. */
            focusPolicy: Qt.StrongFocus
            /* The keyboard's place, framed: the delegate's own focus is a
             * faint shade beside the tick, which a ticked row hides. */
            Rectangle {
                anchors.fill: parent
                z: 1
                visible: nativeGroup.visualFocus
                color: "transparent"
                border.color: Kirigami.Theme.focusColor
                border.width: 2
                radius: Kirigami.Units.cornerRadius
            }
            text: modelData.title || modelData.id
            checked: page.answers.groups.indexOf(modelData.id) >= 0
            /* Why a language group is ticked nobody ticked: the
             * keyboard or the time zone chosen earlier points at it. */
            readonly property string why: modelData.why
                ? (checked ? i18nc("@info %1 the Japanese keyboard", "Ticked for %1", modelData.why)
                           : i18nc("@info %1 the Japanese keyboard", "Suggested for %1", modelData.why))
                : ""
            /* With no binary host named, or no network, the install only
             * records the group. */
            readonly property string fate: page.fromMedium
                ? i18n("installed from this medium during the install")
                : page.offline
                ? i18n("recorded; installed after the first boot once there is a network")
                : page.binhost === true
                ? i18n("downloaded during the install")
                : page.binhost === false
                ? i18n("recorded; %1 installs it once a package server answers", page.pendingCommand)
                : i18n("downloaded during the install when the package server answers, recorded otherwise")
            Accessible.name: why
                ? i18ncp("@info:whatsthis %2 group %1 count %3 fate %4 reason", "%2, %1 port, %3; %4",
                         "%2, %1 ports, %3; %4", modelData.ports || 0, text, fate, why)
                : i18ncp("@info:whatsthis %2 group %1 count %3 fate", "%2, %1 port, %3",
                         "%2, %1 ports, %3", modelData.ports || 0, text, fate)
            onToggled: {
                page.answers.setGroupChosen(modelData.id, checked);
                Backend.refreshApps();
            }
            contentItem: RowLayout {
                spacing: Kirigami.Units.largeSpacing
                QQC2.Label {
                    Layout.fillWidth: true
                    text: nativeGroup.text
                    elide: Text.ElideRight
                }
                QQC2.Label {
                    visible: nativeGroup.why.length > 0
                    text: nativeGroup.why
                    color: Kirigami.Theme.disabledTextColor
                }
                QQC2.Label {
                    visible: nativeGroup.modelData.ports !== undefined
                    text: i18ncp("@info", "%1 port", "%1 ports", nativeGroup.modelData.ports || 0)
                    color: Kirigami.Theme.disabledTextColor
                }
            }
        }
    }

    Kirigami.Heading {
        level: 3
        visible: page.groups.length > 0
        text: i18nc("@title:group", "Boxed applications")
    }

    QQC2.Label {
        Layout.fillWidth: true
        wrapMode: Text.Wrap
        text: page.groups.length > 0
            ? i18n("Applications KDOS does not port, or ports at an older version, built from the catalogue, each in a box of its own, after the install.")
            : i18n("This medium carries no application catalogue. Applications are installed later from Discover.")
    }

    Repeater {
        model: page.groups
        delegate: QQC2.CheckDelegate {
            id: group
            required property var modelData
            Layout.fillWidth: true
            /* A delegate takes no focus by default, which leaves a
             * keyboard no way to tick the group. */
            focusPolicy: Qt.StrongFocus
            /* The keyboard's place, framed: the delegate's own focus is a
             * faint shade beside the tick, which a ticked row hides. */
            Rectangle {
                anchors.fill: parent
                z: 1
                visible: group.visualFocus
                color: "transparent"
                border.color: Kirigami.Theme.focusColor
                border.width: 2
                radius: Kirigami.Units.cornerRadius
            }
            text: modelData.desc || modelData.id
            checked: page.answers.apps.indexOf(modelData.id) >= 0
            Accessible.name: i18ncp("@info:whatsthis %1 count %2 group %3 size", "%2, %1 application, about %3",
                                    "%2, %1 applications, about %3", modelData.apps, text, Backend.formatSize(modelData.bytes))
            onToggled: {
                page.answers.setAppChosen(modelData.id, checked);
                Backend.refreshApps();
            }
            contentItem: RowLayout {
                spacing: Kirigami.Units.largeSpacing
                QQC2.Label {
                    Layout.fillWidth: true
                    text: group.text
                    elide: Text.ElideRight
                }
                QQC2.Label {
                    text: i18ncp("@info", "%1 app", "%1 apps", group.modelData.apps)
                    color: Kirigami.Theme.disabledTextColor
                }
                QQC2.Label {
                    text: i18nc("@info an estimate", "~%1", Backend.formatSize(group.modelData.bytes))
                    color: Kirigami.Theme.disabledTextColor
                }
            }
        }
    }

    Kirigami.InlineMessage {
        Layout.fillWidth: true
        visible: page.groups.length > 0
        type: Kirigami.MessageType.Information
        text: Backend.apps.route === "pending"
            ? i18n("The choice is recorded on the new disk, and the first login offers to build them; that needs a network and takes minutes per application. Nothing is built during the install.")
            : i18n("No group is chosen; Discover installs applications later.")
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
        text: i18n("The container images the live session pulled or built, usually none: the medium ships no ready-made images.")
    }
}
