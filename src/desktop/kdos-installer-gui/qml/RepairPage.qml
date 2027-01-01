/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   RepairPage — an installed KDOS, put right
 *
 * Reached from Welcome's Repair button. The systems come from `kinstall
 * --dump repair`, run as root because finding one means mounting its root;
 * an encrypted one is listed as locked until its passphrase opens it, which
 * asks again with the passphrase. What is chosen is the answer file's
 * `plan = repair`, and the Install page runs it.
 *
 * The page borrows the account's and the encryption's answers. begin() keeps
 * what those pages had set and clear() puts it back, so a repair looked at
 * and left alone costs the install nothing that was typed.
 */

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kdos.installer

WizardPage {
    id: page

    heading: i18nc("@title", "Repair an installed KDOS")
    readonly property var answers: Backend.answers
    readonly property var systems: Backend.repair.systems || []
    readonly property var locked: Backend.repair.locked || []
    readonly property var system: {
        for (let i = 0; i < systems.length; i++) {
            if (systems[i].root === answers.root) {
                return systems[i];
            }
        }
        return null;
    }
    readonly property var users: system ? (system.users || []) : []

    /* The passphrase Unlock handed to the search that runs, with how many
     * disks were locked then, and the one the last search found to open
     * none of them. Only a search that answered decides: one that failed
     * says nothing about the passphrase. */
    property string given: ""
    property int lockedBefore: 0
    property string refused: ""
    readonly property string wrongPassphrase: refused.length > 0 && refused === passphrase.text && locked.length > 0 && !Backend.busy
        ? i18nc("@info %1 a device", "That passphrase does not open %1.", locked[0]) : ""
    Connections {
        target: Backend
        function onRepairChanged() {
            const left = (Backend.repair.locked || []).length;
            page.refused = page.given.length > 0 && left >= page.lockedBefore ? page.given : "";
            page.given = "";
        }
    }

    property var kept: null
    onEntered: {
        if (kept === null) {
            kept = {
                root: answers.root, username: answers.username, password: answers.password, luksPassphrase: answers.luksPassphrase
            };
            answers.root = "";
            answers.username = "";
            answers.password = "";
            answers.luksPassphrase = "";
            Backend.refreshRepair();
        }
        page.collect();
    }
    function clear() {
        if (kept === null) {
            return;
        }
        /* The fields write the answers as they empty, and a chosen system
         * its first account while `kept` is held, so both come first. */
        const before = kept;
        kept = null;
        passphrase.clear();
        given = "";
        refused = "";
        password.clear();
        again.clear();
        for (const key in before) {
            answers[key] = before[key];
        }
    }
    /* The page's choices as the answers. */
    function collect() {
        const what = [];
        if (bootCheck.checked) {
            what.push("boot");
        }
        if (fsCheck.checked) {
            what.push("check");
        }
        if (passwordCheck.checked) {
            what.push("password");
        }
        answers.repair = what;
    }
    /* The first system, and its first account, stand chosen. */
    onSystemsChanged: {
        if (kept !== null && system === null) {
            answers.root = systems.length > 0 ? systems[0].root : "";
        }
    }
    onUsersChanged: {
        if (kept !== null && users.indexOf(answers.username) < 0) {
            answers.username = users.length > 0 ? users[0] : "";
        }
    }

    complete: system !== null && problem.length === 0
    problem: {
        if (Backend.busy && systems.length === 0) {
            return i18n("Looking for installed systems…");
        }
        if (system === null) {
            return wrongPassphrase.length > 0 ? wrongPassphrase
                : locked.length > 0 ? i18n("Unlock the encrypted disk to see what is on it.")
                                     : i18n("No KDOS system was found on this computer's disks.");
        }
        if (!bootCheck.checked && !fsCheck.checked && !passwordCheck.checked) {
            return i18n("Choose what to repair.");
        }
        if (!passwordCheck.checked) {
            return "";
        }
        if (users.length === 0) {
            return i18n("This system has no account to give a password.");
        }
        if (password.text.length === 0) {
            return i18n("Choose a password.");
        }
        if (!answers.secretFits(password.text)) {
            return i18n("A password can be at most 127 bytes long: 127 letters a–z, fewer in other scripts.");
        }
        if (!answers.fitsAnswerFile(password.text)) {
            return i18n("A password cannot start or end with a space here.");
        }
        if (password.text !== again.text) {
            return again.text.length === 0 ? i18n("Type the password again.") : i18n("The two passwords do not match.");
        }
        return "";
    }

    QQC2.Label {
        Layout.fillWidth: true
        wrapMode: Text.Wrap
        text: i18n("Your files, applications and settings stay as they are. Other systems on the disk are not touched.")
    }

    Kirigami.Heading {
        level: 3
        text: i18nc("@title:group", "The system")
    }
    QQC2.ButtonGroup {
        id: systemGroup
    }
    Repeater {
        model: page.systems
        QQC2.RadioButton {
            required property var modelData
            objectName: "system"
            QQC2.ButtonGroup.group: systemGroup
            Layout.fillWidth: true
            text: modelData.hostname
                ? i18nc("@option:radio %1 system, %2 host name, %3 root device", "%1, %2 (%3)", modelData.name, modelData.hostname, modelData.root)
                : i18nc("@option:radio %1 system, %2 root device", "%1 (%2)", modelData.name, modelData.root)
            checked: page.answers.root === modelData.root
            onToggled: page.answers.root = modelData.root
        }
    }
    RowLayout {
        Layout.fillWidth: true
        visible: page.locked.length > 0
        spacing: Kirigami.Units.largeSpacing
        QQC2.Label {
            text: i18nc("@label:textbox %1 a device", "Passphrase of %1:", page.locked[0] || "")
        }
        Kirigami.PasswordField {
            id: passphrase
            objectName: "passphrase"
            Layout.fillWidth: true
            Layout.maximumWidth: Kirigami.Units.gridUnit * 18
            placeholderText: i18nc("@info:placeholder", "Passphrase")
            Accessible.name: i18nc("@label:textbox", "Disk passphrase")
            onTextChanged: page.answers.luksPassphrase = text
            onAccepted: unlock.clicked()
        }
        QQC2.Button {
            id: unlock
            objectName: "unlock"
            text: i18nc("@action:button", "Unlock")
            icon.name: "unlock"
            enabled: passphrase.text.length > 0 && !Backend.busy
            onClicked: {
                page.given = passphrase.text;
                page.lockedBefore = page.locked.length;
                Backend.refreshRepair();
            }
        }
    }
    /* With a system already chosen the line beside Quit is about that one,
     * so a passphrase that opens no other disk is answered here. */
    QQC2.Label {
        objectName: "wrongPassphrase"
        Layout.fillWidth: true
        visible: page.system !== null && page.wrongPassphrase.length > 0
        wrapMode: Text.Wrap
        color: Kirigami.Theme.negativeTextColor
        text: page.wrongPassphrase
    }

    Kirigami.Heading {
        level: 3
        text: i18nc("@title:group", "What to do")
    }
    QQC2.CheckBox {
        id: bootCheck
        objectName: "bootCheck"
        checked: true
        text: i18nc("@option:check", "Make it start again")
        Accessible.description: bootNote.text
        onToggled: page.collect()
    }
    QQC2.Label {
        id: bootNote
        Layout.fillWidth: true
        Layout.leftMargin: Kirigami.Units.gridUnit * 2
        wrapMode: Text.Wrap
        opacity: 0.75
        text: i18n("Puts back the boot loader, its menu, the boot state and the kernels.")
        Accessible.ignored: true
    }
    QQC2.CheckBox {
        id: fsCheck
        objectName: "fsCheck"
        text: i18nc("@option:check", "Check and repair its file systems")
        onToggled: page.collect()
    }
    QQC2.CheckBox {
        id: passwordCheck
        objectName: "passwordCheck"
        text: i18nc("@option:check", "Set a new password")
        onToggled: page.collect()
    }
    GridLayout {
        Layout.leftMargin: Kirigami.Units.gridUnit * 2
        visible: passwordCheck.checked && page.users.length > 0
        columns: 2
        QQC2.Label {
            text: i18nc("@label:listbox", "Account:")
        }
        QQC2.ComboBox {
            objectName: "account"
            Accessible.name: i18nc("@label:listbox", "Account")
            model: page.users
            currentIndex: page.users.indexOf(page.answers.username)
            onActivated: page.answers.username = currentText
        }
        QQC2.Label {
            text: i18nc("@label:textbox", "New password:")
        }
        Kirigami.PasswordField {
            id: password
            objectName: "password"
            Accessible.name: i18nc("@label:textbox", "New password")
            onTextChanged: page.answers.password = text
        }
        QQC2.Label {
            text: i18nc("@label:textbox", "Again:")
        }
        Kirigami.PasswordField {
            id: again
            objectName: "again"
            Accessible.name: i18nc("@label:textbox", "New password, again")
        }
    }
}
