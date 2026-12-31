/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   DonePage — how it ended, and what next
 *
 * A finished install offers the restart; the warnings, things the installed
 * system will lack though it installed, are listed with it as WarningList
 * sets them out, the same list the Install page shows. A failed one
 * says why in kinstall's words, keeps the Install page's console under it
 * (the same log, ending with the failure, at its last line) and goes back
 * to the summary, where the answers can be changed and the install run
 * again. The console, Save Log (every line the console received, however
 * the install ended) and the log file are offered only when kinstall ran:
 * an install refused permission never wrote a line.
 *
 * The message, what to do now or why it failed and where the log is, is
 * drawn as Kirigami's placeholder draws one, and not with
 * Kirigami.PlaceholderMessage, which announces its text the moment it is
 * shown: that would land on the Install console's last announcement and on
 * the page's heading, and Orca drops an announcement that comes close
 * behind another. Main announces `announcement`, the message and its
 * explanation together, on the window's clock, after the page's heading.
 */

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kdos.installer

WizardPage {
    id: page

    signal retry()

    readonly property var events: Backend.events
    readonly property bool ok: events.status === 0
    readonly property bool repair: Backend.answers.plan === "repair"
    heading: repair ? (ok ? i18nc("@title", "KDOS is repaired") : i18nc("@title", "The repair did not finish"))
        : ok ? i18nc("@title", "KDOS is installed") : i18nc("@title", "The install did not finish")
    complete: false

    readonly property string message: page.ok ? i18n("Restart into KDOS, and take the install medium out when the screen goes dark.") : page.events.failure
    readonly property string explanation: page.ok && repair ? ""
        : page.ok
        ? (Backend.answers.oem
           ? i18n("The first start runs the setup wizard, which makes the account.")
           : Backend.answers.autologin && Backend.answers.luks
             ? (Backend.answers.autologinLock
                ? i18n("After the disk passphrase, the session starts locked; your password unlocks it.")
                : i18n("After the disk passphrase, the session starts by itself."))
             : i18n("Log in with the account you made."))
        : page.events.started ? i18n("The full log is %1 on this live system.", Backend.logPath) : ""
    /* The message and its explanation as one announcement: kinstall's
     * reason ends without a full stop, which is added before the
     * explanation. */
    readonly property string announcement: {
        if (explanation.length === 0) {
            return message;
        }
        if (message.length === 0) {
            return explanation;
        }
        return (/[.!?…]$/.test(message) ? message : message + ".") + " " + explanation;
    }

    ColumnLayout {
        objectName: "message"
        Layout.fillWidth: true
        spacing: Kirigami.Units.largeSpacing

        Kirigami.Icon {
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: Math.round(Kirigami.Units.iconSizes.huge * 1.5)
            Layout.preferredHeight: Math.round(Kirigami.Units.iconSizes.huge * 1.5)
            source: page.ok ? "data-success" : "data-error"
            opacity: 0.75
            Accessible.ignored: true
        }
        Kirigami.Heading {
            Layout.fillWidth: true
            visible: text.length > 0
            type: Kirigami.Heading.Primary
            text: page.message
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            opacity: 0.75
        }
        Kirigami.SelectableLabel {
            Layout.fillWidth: true
            visible: text.length > 0
            text: page.explanation
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            opacity: 0.75
        }
    }

    WarningList {
        Layout.fillWidth: true
        source: page.events.warnings
        lead: page.repair ? i18n("Repaired, with these exceptions:") : i18n("Installed, with these exceptions:")
    }

    RowLayout {
        Layout.alignment: Qt.AlignHCenter
        spacing: Kirigami.Units.largeSpacing

        QQC2.Button {
            visible: page.ok
            text: i18nc("@action:button", "Restart Now")
            icon.name: "system-reboot"
            onClicked: Backend.reboot()
        }
        QQC2.Button {
            visible: !page.ok
            text: page.repair ? i18nc("@action:button", "Back to the Repair") : i18nc("@action:button", "Back to the Summary")
            icon.name: "go-previous"
            onClicked: page.retry()
        }
        QQC2.Button {
            objectName: "saveLog"
            visible: page.events.started
            text: i18nc("@action:button", "Save Log…")
            icon.name: "document-save"
            onClicked: term.save()
        }
        QQC2.Button {
            visible: page.events.started && Backend.logReadable()
            text: i18nc("@action:button", "Open the Log")
            icon.name: "text-x-log"
            onClicked: Backend.openLog()
        }
        QQC2.Button {
            text: i18nc("@action:button", "Close")
            icon.name: "window-close"
            onClicked: Qt.quit()
        }
    }

    /* Its saving dialog serves the Save Log button whether it is shown
     * or not. */
    ConsoleView {
        id: term
        objectName: "console"
        visible: !page.ok && page.events.started
        Layout.fillWidth: true
        Layout.preferredHeight: Kirigami.Units.gridUnit * 14
        log: page.events.log
        canMaximise: false
        canSave: false
        speaks: false
    }
}
