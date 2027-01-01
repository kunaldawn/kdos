/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   WelcomePage — what this machine is, and where it is
 *
 * The language is English: the image carries no other (the English-only
 * ruling), and the formats for dates, numbers and money are a person's own
 * choice in System Settings afterwards. The time zone is asked here because
 * it is the machine's, not a person's: tzdata's zone1970.tab, which a typed
 * filter narrows, with the zone's local time beside it. A filter that
 * matches nothing leaves the chosen zone shown and chosen.
 *
 * The firmware row says when Secure Boot is on, and a warning says what it
 * costs: the installed machine does not start until it is off. Under the
 * probe's `memory_low_kb`, the line the boot splash fails its MEMORY stage
 * at, a warning says the machine is under the 4 GB KDOS needs; neither
 * warning stops the page.
 *
 * A line names the release this medium installs (Backend.release), in
 * the form the splash, `kdos version` and the greeter give it.
 *
 * The page opens as a system-information tool's screen: the KDOS banner
 * with the release's name (TerminalBanner) and beside it the machine as a
 * Readout, its processor, memory, disks, how it boots and the install size.
 * A page with less than 24 grid units beside the banner puts the readout
 * under it, and a window too narrow for the banner shows the readout alone.
 *
 * Under them a second readout says what works here before the disk is
 * touched: `kdos hardware`, a row for each kind of device that works and one
 * for each device that does not (Backend.hardwareRows). Missing firmware
 * adds how to get it. Neither stops the page, and neither is shown when the
 * report could not be read.
 */

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kdos.installer

WizardPage {
    id: page

    /* The way to the Repair page. */
    signal repair()

    heading: i18nc("@title", "Welcome to KDOS")
    readonly property var disks: Backend.probe.disks || []
    /* The disks kinstall says can take the install. */
    readonly property int usableDisks: {
        let n = 0;
        for (let i = 0; i < disks.length; i++) {
            if (disks[i].fits === true) {
                n++;
            }
        }
        return n;
    }
    readonly property var zones: {
        const f = zoneFilter.text.trim().toLowerCase();
        if (f.length === 0) {
            return Backend.timeZones;
        }
        return Backend.timeZones.filter(z => z.toLowerCase().indexOf(f) >= 0);
    }
    /* The chosen zone's row among the matches, -1 when the filter leaves
     * it out. */
    readonly property int zoneRow: zones.indexOf(Backend.answers.timezone)
    /* One match is the answer: typing "Kolk" chooses Asia/Kolkata. */
    onZonesChanged: {
        if (zoneFilter.text.length > 0 && zones.length === 1) {
            Backend.answers.timezone = zones[0];
        }
    }
    property string clock: Backend.localTime(Backend.answers.timezone)
    /* A probe that read no MemTotal warns of nothing. */
    readonly property bool memoryLow: (Backend.probe.memory_kb || 0) > 0
                                      && Backend.probe.memory_kb < (Backend.probe.memory_low_kb || 0)
    /* kinstall's refusal of the first disk it refuses, as a sentence: its
     * clauses start in lower case to follow a front end's own words. */
    readonly property string firstRefusal: {
        for (let i = 0; i < disks.length; i++) {
            const t = disks[i].problem || "";
            if (t.length > 0) {
                return t.charAt(0).toUpperCase() + t.slice(1) + ".";
            }
        }
        return "";
    }
    /* Welcome stops when no disk can take the install, as on a laptop
     * whose only disk in sight is the stick it runs from: the Disk page
     * would offer nothing to choose. */
    complete: usableDisks > 0 && Backend.answers.timezone.length > 0
    problem: Backend.busy && disks.length === 0
        ? i18n("Looking at this computer's disks…")
        : disks.length === 0 ? i18n("No disk was found to install on.")
        : usableDisks === 0 && firstRefusal.length > 0
        ? i18nc("@info %1 why the first disk is refused", "No disk here can take the install: %1", firstRefusal)
        : usableDisks === 0 ? i18n("No disk here can take the install.") : ""

    GridLayout {
        Layout.fillWidth: true
        columns: page.availableWidth >= banner.implicitWidth + Kirigami.Units.gridUnit * 24 ? 2 : 1
        columnSpacing: Kirigami.Units.gridUnit * 2
        rowSpacing: Kirigami.Units.largeSpacing

        TerminalBanner {
            id: banner
            objectName: "banner"
            Layout.alignment: Qt.AlignTop
        }
        Readout {
            objectName: "machine"
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignTop
            title: i18nc("@title:group", "This computer")
            rows: [
                {
                    key: i18nc("@label the processor", "CPU"),
                    name: i18nc("@label", "Processor"),
                    value: Backend.probe.cpu
                        ? i18np("%2 (%1 thread)", "%2 (%1 threads)", Backend.probe.cores, Backend.probe.cpu)
                        : "—"
                },
                {
                    key: i18nc("@label", "Memory"),
                    value: Backend.probe.memory_kb ? Backend.formatSize(Backend.probe.memory_kb * 1024) : "—"
                },
                {
                    key: i18nc("@label", "Disks"),
                    value: Backend.busy && page.disks.length === 0 ? i18nc("@info probing the disks", "Looking…")
                        : i18ncp("@info %2 every disk found", "%1 of %2 can take the install", "%1 of %2 can take the install",
                                 page.usableDisks, page.disks.length)
                },
                {
                    key: i18nc("@label how the computer starts", "Boot"),
                    name: i18nc("@label", "Firmware"),
                    value: Backend.probe.firmware === "uefi"
                        ? (Backend.probe.firmware_bits === 32 ? i18n("UEFI (32-bit)") : i18n("UEFI"))
                          + (Backend.probe.secure_boot === true ? i18nc("@info after the firmware", ", Secure Boot on") : "")
                        : Backend.probe.firmware === "bios" ? i18n("Legacy BIOS") : "—"
                },
                {
                    key: i18nc("@label", "Install size"),
                    value: Backend.installSizeText(Backend.probe)
                }
            ]
        }
    }

    Readout {
        objectName: "hardware"
        Layout.fillWidth: true
        visible: rows.length > 0
        title: i18nc("@title:group", "What works on this computer")
        rows: Backend.hardware
    }
    Kirigami.InlineMessage {
        objectName: "hardwareAdvice"
        Layout.fillWidth: true
        type: Kirigami.MessageType.Warning
        visible: Backend.hardwareAdvice.length > 0
        text: Backend.hardwareAdvice
    }

    QQC2.Label {
        Layout.fillWidth: true
        wrapMode: Text.Wrap
        text: i18n("This puts KDOS on a disk of this computer. Nothing is written until the last page, which shows everything that will happen and asks before it starts.")
    }

    RowLayout {
        Layout.fillWidth: true
        QQC2.Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            text: i18n("KDOS is already here and does not start, or its password is lost? Nothing needs installing again.")
        }
        QQC2.Button {
            objectName: "repairButton"
            text: i18nc("@action:button", "Repair…")
            icon.name: "tools-wizard"
            onClicked: page.repair()
        }
    }

    Kirigami.InlineMessage {
        Layout.fillWidth: true
        type: Kirigami.MessageType.Warning
        visible: Backend.probe.live === false
        text: i18n("This is not the live medium. Installing from a running system copies this system, and any disk chosen later is erased; the disk this system runs from is not offered.")
    }

    /* Limine's EFI loader is unsigned and KDOS enrols no keys, so the
     * install completes and the installed machine does not start until
     * Secure Boot is off. Said before a disk is chosen, not after. */
    Kirigami.InlineMessage {
        Layout.fillWidth: true
        type: Kirigami.MessageType.Warning
        visible: Backend.probe.secure_boot === true
        text: i18n("Secure Boot is on. KDOS installs, but the installed computer will not start until Secure Boot is turned off in the firmware setup.")
    }

    Kirigami.InlineMessage {
        objectName: "memoryLow"
        Layout.fillWidth: true
        type: Kirigami.MessageType.Warning
        visible: page.memoryLow
        text: i18nc("@info %1 the memory, such as 1.9 GiB", "This computer has %1 of memory, less than the 4 GB KDOS needs. When memory runs out, KDOS closes the largest application.", Backend.formatSize(Backend.probe.memory_kb * 1024))
    }

    /* The release in the form `kdos version`, the splash and the greeter
     * give, so a person knows which KDOS goes on the disk. */
    QQC2.Label {
        Layout.fillWidth: true
        wrapMode: Text.Wrap
        visible: Backend.release.length > 0
        text: i18nc("@info %1 the release, such as 0.2.1", "This installs KDOS %1.", Backend.release)
    }

    Kirigami.FormLayout {
        Layout.fillWidth: true

        QQC2.Label {
            Kirigami.FormData.label: i18nc("@label", "Language:")
            text: i18nc("@info", "English")
            Accessible.name: i18nc("@info:whatsthis", "Language: English")
        }

        Kirigami.SearchField {
            id: zoneFilter
            objectName: "zoneFilter"
            Kirigami.FormData.label: i18nc("@label:textbox", "Time zone:")
            Layout.fillWidth: true
            placeholderText: i18nc("@info:placeholder", "Filter zones…")
            Accessible.name: i18nc("@label:textbox", "Filter time zones")
        }
        /* The combo shows the chosen zone alone, and what the filter did
         * is a wrapped line under it: the combo is as wide as its longest
         * zone, and a sentence in its box is cut off at that width. A new
         * model with no current row makes a ComboBox take its first row,
         * so the row is put back to zoneRow: a matching zone shown, or
         * highlighted, while another stays chosen reads as the choice.
         * Its accessible name carries the chosen zone: a screen reader
         * reads a combo by its name and role, and the name replaces the
         * shown text it would otherwise read. */
        QQC2.ComboBox {
            id: zone
            objectName: "zone"
            Layout.fillWidth: true
            model: page.zones
            currentIndex: page.zoneRow
            onCurrentIndexChanged: {
                if (currentIndex !== page.zoneRow) {
                    currentIndex = Qt.binding(() => page.zoneRow);
                }
            }
            displayText: Backend.answers.timezone
            enabled: page.zones.length > 0
            popup.width: width
            Accessible.name: i18nc("@label:listbox %1 the chosen zone", "Time zone: %1", Backend.answers.timezone)
            Accessible.description: zoneHint.visible ? zoneHint.text : ""
            onActivated: index => Backend.answers.timezone = page.zones[index]
        }
        QQC2.Label {
            id: zoneHint
            objectName: "zoneHint"
            Layout.fillWidth: true
            visible: page.zoneRow < 0
            wrapMode: Text.Wrap
            color: Kirigami.Theme.disabledTextColor
            text: page.zones.length === 0
                ? i18nc("@info %1 the chosen zone", "No zone matches the filter; %1 stays chosen.", Backend.answers.timezone)
                : i18nc("@info %1 the chosen zone", "%1 is not among the matches; choose one to change it.", Backend.answers.timezone)
        }
        QQC2.Label {
            Kirigami.FormData.label: i18nc("@label", "Local time:")
            text: page.clock || "—"
            Accessible.name: i18nc("@info:whatsthis", "Local time in %1: %2", Backend.answers.timezone, text)
            Timer {
                interval: 15000
                running: page.visible
                repeat: true
                triggeredOnStart: true
                onTriggered: page.clock = Backend.localTime(Backend.answers.timezone)
            }
            Connections {
                target: Backend.answers
                function onChanged() {
                    page.clock = Backend.localTime(Backend.answers.timezone);
                }
            }
        }
    }

    QQC2.BusyIndicator {
        Layout.alignment: Qt.AlignHCenter
        running: Backend.busy && page.disks.length === 0
        visible: running
        Accessible.name: i18nc("@info:whatsthis", "Looking at this computer")
    }
}
