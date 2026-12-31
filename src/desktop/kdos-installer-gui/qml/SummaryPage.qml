/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   SummaryPage — what kinstall says these answers will do
 *
 * Read from `kinstall --dump plan --json` over the same answer file the
 * install is given, so what is shown is what will run, skipped steps
 * included. Answers the backend refuses are shown as its refusal, and the
 * install cannot be started from here until they are changed. A disk that
 * gets one system slot where two were asked for is a warning above the
 * list. The KDOS applications are the native groups by title and the
 * ports picked alone by name; the boxed ones are each group by its
 * description and each application by its name, with the applications
 * they hold counted. The disk is named by model, size and node, and the
 * erase banner lists what it destroys, partition by partition, in the
 * Disk page's words.
 *
 * The answers are two Readouts, the disk and the person, their keys
 * padded to one width: each value wraps under itself, so a long one never
 * pushes the keys out of line. The steps are StepMark lines, `[    ]` for a
 * step that will run and `[SKIP]` for one that will not.
 */

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kdos.installer

WizardPage {
    id: page

    heading: i18nc("@title", "Summary")
    readonly property var plan: Backend.plan
    readonly property var answers: Backend.answers
    readonly property bool fresh: plan.disk !== undefined && plan.disk === answers.disk
    readonly property string refused: plan.refused || ""
    /* The command that installs recorded groups, in the form the new
     * system's first account can run: sudo for an administrator, which
     * the setup wizard's account always is, root's password otherwise. */
    readonly property string pendingCommand: plan.wheel || plan.oem
        ? "sudo kdos update install --pending"
        : "su -c 'kdos update install --pending'"

    /* The planned disk as the Disk page names it, and what erasing it
     * destroys; Backend.probe is read so a new probe names it again. */
    readonly property string diskName: Backend.probe && plan.disk ? Backend.diskName(plan.disk) : ""
    readonly property string diskErased: Backend.probe && plan.disk ? Backend.diskErased(plan.disk) : ""
    /* The reuse plan's root and ESP by node and contents, each of which
     * the banner names when the install formats it. */
    readonly property string rootName: Backend.probe && plan.root ? Backend.partitionName(plan.root) : ""
    readonly property string espName: Backend.probe && plan.esp ? Backend.partitionName(plan.esp) : ""

    complete: fresh && refused.length === 0 && !Backend.busy
    problem: Backend.busy || !fresh ? i18n("Asking the installer what it will do…") : refused

    onEntered: Backend.refreshPlan()

    /* A native group by its title on the Applications page; the id where
     * the page has none. */
    function groupTitle(id) {
        const native = Backend.apps.native || [];
        for (let i = 0; i < native.length; i++) {
            if (native[i].id === id) {
                return native[i].title || id;
            }
        }
        return id;
    }

    /* A boxed pick of the plan's `apps` by the Applications page's words:
     * a group by its description, an application by its name, the id
     * where the page has neither. */
    function boxedTitle(id) {
        const groups = Backend.apps.groups || [];
        for (let i = 0; i < groups.length; i++) {
            if (groups[i].id === id) {
                return groups[i].desc || id;
            }
        }
        for (let i = 0; i < groups.length; i++) {
            const members = groups[i].members || [];
            for (let m = 0; m < members.length; m++) {
                if (members[m].id === id) {
                    return members[m].name || id;
                }
            }
        }
        return id;
    }

    /* The plan's boxed picks, each a group or one application, and how many
     * applications they hold: the core's count, which takes an application
     * in two picks once; a sum over the picks would take it twice. */
    readonly property var boxedPicks: plan.apps || []
    readonly property int boxedCount: plan.apps_count || 0
    /* The native groups by title, then the ports the tree picked alone by
     * name: what the Packs step installs or records. */
    readonly property var nativePicks: (plan.groups || []).map(g => groupTitle(g)).concat(plan.ports || [])

    Kirigami.InlineMessage {
        Layout.fillWidth: true
        type: Kirigami.MessageType.Error
        visible: page.fresh && page.refused.length > 0
        text: i18n("The installer refuses these answers: %1", page.refused)
    }

    Kirigami.InlineMessage {
        Layout.fillWidth: true
        type: Kirigami.MessageType.Warning
        visible: page.fresh && page.refused.length === 0
        text: page.plan.plan === "wipe"
            ? (page.diskErased
               ? i18n("Everything on %1 is erased when the install starts: %2.", page.diskName, page.diskErased)
               : i18n("Everything on %1 is erased when the install starts.", page.diskName))
            : page.plan.plan === "beside"
              ? i18n("KDOS is added in the unallocated space of %1 when the install starts; the partitions already on it are kept.", page.diskName)
            : page.plan.format_esp
              ? i18n("%1 and the EFI system partition %2 are formatted when the install starts; the other partitions are kept.",
                     page.rootName, page.espName)
              : i18n("%1 is formatted when the install starts; the other partitions are kept.", page.rootName)
    }

    Kirigami.InlineMessage {
        Layout.fillWidth: true
        type: Kirigami.MessageType.Warning
        visible: page.fresh && page.refused.length === 0 && !page.plan.ab && !!page.plan.lvm
        text: page.plan.plan === "beside"
            ? i18n("The unallocated space has no room for a second system slot, so an update cannot be undone.")
            : i18n("This disk has no room for a second system slot, so an update cannot be undone.")
    }

    /* kinstall's figure for what the one root keeps free after the copy
     * and a swap file in it, null on the A/B layout, and its own
     * threshold: the page keeps no size of its own. */
    readonly property bool rootTight: typeof plan.root_free_bytes === "number"
                                      && plan.root_free_bytes < (plan.root_low_bytes || 0)
    Kirigami.InlineMessage {
        Layout.fillWidth: true
        type: Kirigami.MessageType.Warning
        visible: page.fresh && page.refused.length === 0 && page.rootTight
        text: i18n("The system will have %1 free after the install: too little for application groups or boxed apps.",
                   Backend.formatSize(page.plan.root_free_bytes || 0))
    }

    /* The disk and the person, each a Readout, their keys padded to one
     * width so the two line up. */
    readonly property int keyChars: Math.max(diskFacts.longestKey, youFacts.longestKey)

    Readout {
        id: diskFacts
        Layout.fillWidth: true
        visible: page.fresh
        title: i18nc("@title:group", "Disk")
        keyChars: page.keyChars
        rows: [
            { key: i18nc("@label", "Disk"), value: page.diskName },
            {
                key: i18nc("@label", "System"),
                value: page.plan.ab
                    ? i18n("Two system slots of %1 each, so an update can be undone; /home and the swap shared",
                           Backend.formatSize((page.plan.lvm ? page.plan.lvm.slot_mb : 0) * 1048576))
                    : page.plan.lvm ? i18n("One system slot")
                    : i18n("One system on %1", page.plan.root || "")
            },
            { key: i18nc("@label", "Filesystem"), value: page.plan.fstype || "" },
            {
                key: i18nc("@label", "Encryption"),
                value: page.plan.luks ? i18n("LUKS2, a passphrase at every start") : i18n("None")
            },
            /* The size as kinstall's refusal writes it ("4096 MiB"), with
             * no digit grouping, and the kind the plan makes. */
            { key: i18nc("@label", "Swap"), value: Backend.planSwapText(page.plan) },
            {
                key: i18nc("@label", "Starts on"),
                value: page.plan.bios_boot === null ? i18n("UEFI only") : i18n("UEFI and legacy BIOS")
            }
        ]
    }

    Readout {
        id: youFacts
        Layout.fillWidth: true
        Layout.topMargin: Kirigami.Units.largeSpacing
        visible: page.fresh
        title: i18nc("@title:group", "You")
        keyChars: page.keyChars
        rows: [
            {
                key: i18nc("@label", "Account"),
                value: page.plan.oem ? i18n("None — the first start runs the setup wizard")
                    : i18n("%1 (%2)%3", page.plan.fullname || "", page.plan.username || "",
                           page.plan.wheel ? i18n(", administrator") : "")
            },
            {
                key: i18nc("@label", "Login"),
                value: page.plan.oem ? i18n("The setup wizard")
                    : !page.plan.autologin ? i18n("The login screen")
                    : page.plan.autologin_lock ? i18n("Automatic, into a locked session")
                    : i18n("Automatic, no password after the disk's")
            },
            { key: i18nc("@label", "Root"), value: page.plan.root_locked ? i18n("Locked") : i18n("A password is set") },
            { key: i18nc("@label", "Computer's name"), value: page.plan.hostname || "" },
            {
                key: i18nc("@label", "Keyboard"),
                value: Backend.keyboards.description(page.plan.xkb_layout || "us")
                       + (page.plan.xkb_variant
                          ? " — " + Backend.keyboards.variantDescription(page.plan.xkb_layout || "us", page.plan.xkb_variant) : "")
            },
            { key: i18nc("@label", "Time zone"), value: page.plan.timezone_label || "" },
            {
                key: i18nc("@label", "Look"),
                value: i18nc("@info %1 accent %2 desk", "%1 accent, %2 desk",
                             Backend.accentLabel(page.plan.theme || ""), Backend.deskTitle(page.plan.desk || ""))
            },
            {
                key: i18nc("@label", "Applications"),
                value: page.boxedPicks.length === 0 ? i18n("None")
                    /* The picks by name, then one sentence in one i18np, so
                     * the pronoun agrees with the count in every language. */
                    : page.boxedPicks.map(a => page.boxedTitle(a.id)).join(", ") + " — "
                      + i18np("%1 application, about %2, recorded; the first login offers to build it",
                              "%1 applications, about %2, recorded; the first login offers to build them",
                              page.boxedCount, Backend.formatSize(page.plan.apps_bytes))
            },
            {
                key: i18nc("@label", "KDOS applications"),
                value: page.nativePicks.length === 0 ? i18n("None")
                    : page.nativePicks.join(", ") + " — "
                      /* From a medium that carries this release's packages they
                       * install with no network. With no binary host named,
                       * or no network to one elsewhere, the install only
                       * records them; the Done page's warning says the
                       * same. The command stands on a line of its own, so a
                       * long list of picks never wraps it at a space. */
                      + (page.plan.binhost && page.plan.medium === true
                         ? i18n("installed during the install from a medium attached to this computer")
                         : page.plan.binhost && page.plan.network === false
                         ? i18n("recorded; installed after the first boot once there is a network")
                         : page.plan.binhost ? i18n("downloaded during the install")
                         : i18np("recorded; this installs it once a package server answers:\n%2",
                                 "recorded; this installs them once a package server answers:\n%2",
                                 page.nativePicks.length, page.pendingCommand))
            },
            { key: i18nc("@label", "Box images"), value: page.plan.appbox ? i18n("Kept from this live session") : i18n("Not copied") }
        ]
    }

    /* The steps that will run, as the Install page will list them: each a
     * StepMark, waiting or skipped, and its number, title and what it
     * does. */
    Readout {
        Layout.fillWidth: true
        Layout.topMargin: Kirigami.Units.largeSpacing
        visible: page.fresh
        title: i18nc("@title:group", "Steps")
    }
    Repeater {
        model: page.fresh ? (page.plan.steps || []) : []
        delegate: RowLayout {
            id: stepRow
            required property var modelData
            readonly property bool skipped: modelData.state === "skipped"
            Layout.fillWidth: true
            spacing: Kirigami.Units.largeSpacing

            StepMark {
                id: mark
                Layout.alignment: Qt.AlignTop
                stepState: stepRow.skipped ? "skipped" : "pending"
                Accessible.ignored: true
            }
            QQC2.Label {
                Layout.fillWidth: true
                text: stepRow.skipped
                    ? i18nc("@info %1 number %2 step", "%1. %2", stepRow.modelData.index, stepRow.modelData.title)
                    : i18nc("@info %1 number %2 step %3 what it does", "%1. %2 — %3",
                            stepRow.modelData.index, stepRow.modelData.title, stepRow.modelData.detail)
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                font.family: Kirigami.Theme.fixedWidthFont.family
                color: stepRow.skipped ? Kirigami.Theme.disabledTextColor : Kirigami.Theme.textColor
                Accessible.name: stepRow.skipped
                    ? i18nc("@info:whatsthis %1 number %2 step", "%1. %2 — skipped", stepRow.modelData.index, stepRow.modelData.title)
                    : text
            }
        }
    }

    QQC2.BusyIndicator {
        Layout.alignment: Qt.AlignHCenter
        running: !page.fresh
        visible: running
        Accessible.name: i18nc("@info:whatsthis", "Asking the installer what it will do")
    }
}
