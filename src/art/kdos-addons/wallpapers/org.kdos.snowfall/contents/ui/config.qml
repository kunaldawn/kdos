/*
 * Snowfall's settings: which accent's winter picture, how much snow and how
 * fast. The pictures are the ones winters.js lists, which the build writes
 * from libkcolor's accents, so a new accent is offered here without an edit.
 *
 * SPDX-License-Identifier: MIT
 */

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

import "winters.js" as Winters

ColumnLayout {
    id: page

    property string cfg_Image
    property alias cfg_Density: density.value
    property alias cfg_Speed: speed.value

    readonly property int picked: {
        const want = page.cfg_Image.replace(/^file:\/\//, "").replace(/\/+$/, "");
        for (let i = 0; i < Winters.list.length; ++i) {
            if (Winters.list[i].path === want) {
                return i;
            }
        }
        return -1;
    }

    Kirigami.FormLayout {
        QQC2.ComboBox {
            Kirigami.FormData.label: i18nc("@label:listbox", "Picture:")
            Accessible.name: i18nc("@label:listbox accessible", "The winter picture under the snow")
            model: [i18nc("@item:inlistbox", "The default accent's")].concat(Winters.list.map(w => w.name))
            currentIndex: page.picked + 1
            onActivated: index => page.cfg_Image = index === 0 ? "" : Winters.list[index - 1].path
        }
        QQC2.Slider {
            id: density
            Kirigami.FormData.label: i18nc("@label:slider", "Snow:")
            Accessible.name: i18nc("@label:slider accessible", "How many flakes fall")
            from: 2
            to: 40
            stepSize: 1
        }
        QQC2.Slider {
            id: speed
            Kirigami.FormData.label: i18nc("@label:slider", "Speed:")
            Accessible.name: i18nc("@label:slider accessible", "How fast the flakes fall")
            from: 20
            to: 200
            stepSize: 5
        }
        QQC2.Label {
            Layout.fillWidth: true
            text: i18nc("@info", "With reduced motion on, the picture stands still, and the snow stops while a maximised window covers the desktop.")
            wrapMode: Text.WordWrap
            font: Kirigami.Theme.smallFont
        }
    }
}
