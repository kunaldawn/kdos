/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   EncryptionPage — LUKS2 under the system, and its passphrase
 *
 * One passphrase at every boot opens all of it: with the two system slots the
 * whole volume group is inside the one container. There is no recovery key,
 * which the page says before anyone types one.
 *
 * The boot prompt types with the console keymap libkbase's table gives the
 * Keyboard page's layout (EFI/kdos/keymap, loaded by the initramfs), which
 * the page names. A passphrase holding a character that keymap types on
 * another key, or cannot type, and any passphrase on a layout that is not
 * Latin, is taken only with the person's word that it can be typed there
 * (luks_console_ack), which kinstall otherwise refuses the install without:
 * a passphrase the prompt cannot type locks the machine for good.
 */

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kdos.installer

WizardPage {
    id: page

    heading: i18nc("@title", "Encryption")
    readonly property var answers: Backend.answers

    /* A swap partition beside one root lies outside the container, where
     * the memory paged out to it, the disk's key among it, is written
     * unencrypted; kinstall refuses the pair, and the page says so first.
     * On two slots the swap is a volume inside the container. */
    readonly property bool plainSwap: answers.luks && answers.plan !== "reuse" && answers.swap === "partition"
                                      && Backend.plan.ab !== true
    /* The boot prompt's keymap for the layout; until kinstall has named
     * it, nothing can be judged and the person's word is asked for. */
    readonly property var bootKeymap: Backend.consoleKeymap
    readonly property bool judged: bootKeymap.judged === true
    readonly property string misses: judged ? Backend.consoleMisses(pass.text) : ""
    readonly property bool needsWord: answers.luks && pass.text.length > 0 && (!judged || misses.length > 0)

    Component.onCompleted: Backend.refreshConsoleKeymap()

    complete: !answers.luks
              || (pass.text.length > 0 && pass.text === again.text && page.answers.fitsAnswerFile(pass.text)
                  && page.answers.secretFits(pass.text) && !plainSwap
                  && (!needsWord || page.answers.luksConsoleAck))
    problem: !answers.luks ? ""
           : plainSwap ? i18n("An encrypted disk cannot have a swap partition, which would hold memory unencrypted: choose a swap file or none on the Disk page.")
           : pass.text.length === 0 ? i18n("Type a passphrase, or turn encryption off.")
           : again.text.length === 0 ? i18n("Type the passphrase again.")
           : pass.text !== again.text ? i18n("The two passphrases do not match.")
           : !page.answers.secretFits(pass.text) ? i18n("A passphrase can be at most 127 bytes long: 127 letters a–z, fewer in other scripts.")
           : needsWord && !page.answers.luksConsoleAck ? i18n("Change the passphrase, or confirm that you can type it at the boot prompt.")
           : i18n("A passphrase cannot start or end with a space here.")

    /* A check box, not a switch: Breeze draws a switch's track the same
     * on and off but for a faint tint, and this choice must read at a
     * glance. */
    QQC2.CheckBox {
        text: i18nc("@option:check", "Encrypt the system disk")
        checked: page.answers.luks
        onToggled: {
            page.answers.luks = checked;
            if (!checked) {
                page.answers.autologin = false;
            }
        }
    }

    QQC2.Label {
        Layout.fillWidth: true
        wrapMode: Text.Wrap
        text: i18n("Everything KDOS writes — the system, your files and the swap — is kept in a LUKS2 container, opened with a passphrase at every start. A lost or stolen disk then gives none of it away.")
    }

    Kirigami.InlineMessage {
        Layout.fillWidth: true
        type: Kirigami.MessageType.Warning
        visible: page.answers.luks
        text: i18n("There is no recovery key. Without the passphrase, nothing KDOS keeps on this disk can be read again — not by you, not by anyone.")
    }

    Kirigami.InlineMessage {
        Layout.fillWidth: true
        type: Kirigami.MessageType.Information
        visible: page.answers.luks
        text: page.bootKeymap.keymap
              ? i18n("At every start the passphrase is typed on the text console, with its keymap %1 for the layout chosen on the Keyboard page. A character that keymap puts on another key, or has no key for, cannot be typed the same way there.", page.bootKeymap.keymap)
              : i18n("At every start the passphrase is typed on the text console, with its keymap for the layout chosen on the Keyboard page. A character that keymap puts on another key, or has no key for, cannot be typed the same way there.")
    }

    Kirigami.InlineMessage {
        Layout.fillWidth: true
        type: Kirigami.MessageType.Information
        visible: page.answers.luks && page.answers.plan === "reuse"
        text: i18n("The root partition you chose is encrypted, which erases what is on it; the other partitions are not touched.")
    }

    Kirigami.FormLayout {
        Layout.fillWidth: true
        visible: page.answers.luks

        Kirigami.PasswordField {
            id: pass
            Kirigami.FormData.label: i18nc("@label:textbox", "Passphrase:")
            Layout.fillWidth: true
            placeholderText: i18nc("@info:placeholder", "Passphrase")
            Accessible.name: i18nc("@label:textbox", "Disk passphrase")
            /* Tab goes to the second field, past this field's reveal
             * button, so what is typed after one Tab is the confirmation;
             * Shift+Tab from the second field reaches the reveal button
             * (the second field's backtab handler). */
            KeyNavigation.tab: again
            onTextChanged: {
                page.answers.luksPassphrase = text;
                page.answers.luksConsoleAck = false;
            }
        }
        StrengthLabel {
            visible: page.answers.luks
            secret: pass.text
            field: pass
            available: page.availableWidth
        }
        Kirigami.PasswordField {
            id: again
            Kirigami.FormData.label: i18nc("@label:textbox", "Again:")
            Layout.fillWidth: true
            placeholderText: i18nc("@info:placeholder", "Passphrase, again")
            Accessible.name: i18nc("@label:textbox", "Disk passphrase, again")
            /* Shift+Tab goes to the first field's reveal button, which Tab
             * from the first field passes over; the backtab the first
             * field's KeyNavigation.tab sets here lands in the field itself.
             * This handler takes the key first, KeyNavigation coming after
             * the field's own handling, and the first field is the stop
             * when it has no reveal button. */
            KeyNavigation.backtab: pass
            KeyNavigation.priority: KeyNavigation.AfterItem
            Keys.onBacktabPressed: event => {
                const reveal = pass.nextItemInFocusChain(true);
                let inside = false;
                for (let up = reveal; up && !inside; up = up.parent) {
                    inside = up === pass;
                }
                (inside ? reveal : pass).forceActiveFocus(Qt.BacktabFocusReason);
                event.accepted = true;
            }
        }
    }

    Kirigami.InlineMessage {
        Layout.fillWidth: true
        type: Kirigami.MessageType.Warning
        visible: page.needsWord
        text: page.bootKeymap.latin === false
              ? i18n("The layout chosen on the Keyboard page types a script the installer cannot check against the boot prompt, where the passphrase is typed with the console keymap %1. Choose a passphrase you know you can type on that keymap.", page.bootKeymap.keymap)
              : !page.judged
              ? i18n("The installer cannot tell whether the boot prompt types this passphrase the way this layout does. Make sure you can type it there.")
              : i18n("At the boot prompt the console keymap %1 types %2 on other keys than this layout, or cannot type it at all. Leave it out of the passphrase, or make sure you can type it there.", page.bootKeymap.keymap, Array.from(page.misses).join(" "))
    }

    QQC2.CheckBox {
        visible: page.needsWord
        text: i18nc("@option:check", "I can type this passphrase at the boot prompt")
        checked: page.answers.luksConsoleAck
        onToggled: page.answers.luksConsoleAck = checked
    }
}
