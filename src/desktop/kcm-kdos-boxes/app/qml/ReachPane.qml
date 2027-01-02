/*
 * ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   KD's Homebrew Linux Distro
 * ---------------------------------
 *
 * What the new box may reach: the few settings worth deciding before it is
 * made. Every other one is on its page in System Settings afterwards.
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kdos.boxes


ColumnLayout {
    id: pane

    required property NewBox draft
    readonly property var values: draft.values
    readonly property var settings: draft.settings

    spacing: Kirigami.Units.largeSpacing

    Component.onCompleted: Qt.callLater(takeFocus)

    function takeFocus(): void {
        sharedHome.forceActiveFocus();
    }

    /* Controls write from onCheckedChanged, not from toggled: a screen
     * reader's Toggle action changes `checked` without emitting `toggled`. */
    function setValue(key: string, value: var): void {
        if (pane.values[key] !== value) {
            pane.values[key] = value;
        }
    }

    /* The desktop style's SpinBox assigns `value` itself as text is typed,
     * which ends a `value:` binding. */
    function setLimit(box: QQC2.SpinBox, key: string): void {
        pane.values[key] = box.value;
        box.value = Qt.binding(() => pane.values[key] ?? 0);
    }

    Kirigami.InlineMessage {
        objectName: "developmentMessage"
        Layout.fillWidth: true
        visible: pane.draft.development
        type: Kirigami.MessageType.Information
        text: i18nc("@info", "A box of this kind shares your session: its programs use the desktop as your own do. It keeps other software apart from this system. It is not a barrier against a program you do not trust.")
    }

    QQC2.ButtonGroup {
        id: homeGroup
    }
    QQC2.ButtonGroup {
        id: networkGroup
    }

    Kirigami.FormLayout {
        Layout.fillWidth: true

        QQC2.RadioButton {
            id: sharedHome
            Kirigami.FormData.label: i18nc("@label", "Home folder:")
            QQC2.ButtonGroup.group: homeGroup
            text: i18nc("@option:radio", "Your home folder, with your files")
            checked: pane.values.home === "shared"
            onCheckedChanged: if (checked) pane.setValue("home", "shared")
        }
        QQC2.RadioButton {
            QQC2.ButtonGroup.group: homeGroup
            text: i18nc("@option:radio", "A home folder of its own")
            checked: pane.values.home === "private"
            onCheckedChanged: if (checked) pane.setValue("home", "private")
        }
        QQC2.RadioButton {
            Kirigami.FormData.label: i18nc("@label", "Network:")
            QQC2.ButtonGroup.group: networkGroup
            text: i18nc("@option:radio box network", "Shared with this computer")
            checked: pane.values.network === "host"
            onCheckedChanged: if (checked) pane.setValue("network", "host")
        }
        QQC2.RadioButton {
            QQC2.ButtonGroup.group: networkGroup
            text: i18nc("@option:radio box network", "Its own network, with internet access")
            checked: pane.values.network === "private"
            onCheckedChanged: if (checked) pane.setValue("network", "private")
        }
        QQC2.RadioButton {
            QQC2.ButtonGroup.group: networkGroup
            text: i18nc("@option:radio box network", "No network")
            checked: pane.values.network === "none"
            onCheckedChanged: if (checked) pane.setValue("network", "none")
        }
        QQC2.Label {
            Layout.fillWidth: true
            Layout.maximumWidth: Kirigami.Units.gridUnit * 24
            visible: pane.values.network === "none"
            text: i18nc("@info", "Nothing can be installed in it from the network, and a distribution that installs its first packages there cannot finish its setup.")
            wrapMode: Text.Wrap
            font: Kirigami.Theme.smallFont
            color: Kirigami.Theme.neutralTextColor
        }
        QQC2.CheckBox {
            Kirigami.FormData.label: i18nc("@label", "Devices:")
            text: i18nc("@option:check", "This computer's devices")
            checked: pane.values.devices === "shared"
            onCheckedChanged: pane.setValue("devices", checked ? "shared" : "private")
        }
        QQC2.CheckBox {
            text: i18nc("@option:check", "Graphics card")
            checked: pane.values.gpu === "yes"
            onCheckedChanged: pane.setValue("gpu", checked ? "yes" : "no")
        }
        QQC2.CheckBox {
            text: i18nc("@option:check", "Sound")
            checked: pane.values.audio === "yes"
            onCheckedChanged: pane.setValue("audio", checked ? "yes" : "no")
        }
        QQC2.Button {
            id: limits
            Kirigami.FormData.label: i18nc("@label", "Limits:")
            text: checked ? i18nc("@action:button", "Hide Limits") : i18nc("@action:button", "Set Limits")
            icon.name: checked ? "arrow-up" : "arrow-down"
            checkable: true
            checked: pane.values.memory > 0 || pane.values.cpus > 0 || pane.values.pids > 0
        }
        QQC2.SpinBox {
            id: memoryBox
            visible: limits.checked
            wheelEnabled: false
            Kirigami.FormData.label: i18nc("@label:spinbox", "Memory:")
            Accessible.name: i18nc("@label:spinbox", "Memory limit")
            from: 0
            to: 1048576
            stepSize: 256
            editable: true
            value: pane.values.memory ?? 0
            validator: pane.settings.limitValidator("memory")
            textFromValue: (v, locale) => pane.settings.formatMemory(v)
            valueFromText: (text, locale) => pane.settings.memoryFromText(text)
            onValueModified: pane.setLimit(memoryBox, "memory")
        }
        QQC2.SpinBox {
            id: cpusBox
            visible: limits.checked
            wheelEnabled: false
            Kirigami.FormData.label: i18nc("@label:spinbox", "Processor:")
            Accessible.name: i18nc("@label:spinbox", "Processor limit")
            from: 0
            to: pane.settings.cpuCount * 10
            stepSize: 5
            editable: true
            value: pane.values.cpus ?? 0
            validator: pane.settings.limitValidator("cpus")
            textFromValue: (v, locale) => pane.settings.formatCpus(v)
            valueFromText: (text, locale) => pane.settings.cpusFromText(text)
            onValueModified: pane.setLimit(cpusBox, "cpus")
        }
        QQC2.SpinBox {
            id: pidsBox
            visible: limits.checked
            wheelEnabled: false
            Kirigami.FormData.label: i18nc("@label:spinbox", "Processes:")
            Accessible.name: i18nc("@label:spinbox", "Process limit")
            from: 0
            to: 65536
            stepSize: 64
            editable: true
            value: pane.values.pids ?? 0
            validator: pane.settings.limitValidator("pids")
            textFromValue: (v, locale) => pane.settings.formatPids(v)
            valueFromText: (text, locale) => pane.settings.pidsFromText(text)
            onValueModified: pane.setLimit(pidsBox, "pids")
        }
    }

    QQC2.Label {
        Layout.fillWidth: true
        text: i18nc("@info", "More is on the box's page in System Settings once it is made.")
        wrapMode: Text.Wrap
        color: Kirigami.Theme.disabledTextColor
    }
}
