/*
 * ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   05-Season.qml — the holiday look, offered in December
 *
 * In December alone, and only as an offer: the page shows in the twelfth
 * month of the machine's local date, and nothing on it, nor anything
 * anywhere else, turns the look on by date. One switch runs the command
 * that owns the look, with its two options as they are set when it turns
 * on:
 *
 *   the look        kdos season on [--snow] [--splash] | off; read with
 *                   kdos season status --json
 *   falling snow    --snow: the Snowfall wallpaper over the winter picture
 *   the boot        --splash: snow on the boot splash and the winter
 *                   picture on the login screen, the machine's half,
 *                   through kdos-powerd
 *
 * An option changed while the look is on runs `on` again with the new set,
 * which `kdos season` takes off and puts back on, so what it put back at
 * `off` is still what the person had before the first `on`. With reduced
 * motion on, the falling snow stands still (the wallpaper honours it), so
 * the option is offered all the same and says so. On a software renderer
 * `kdos season on --snow` is refused (status says "snow_supported": false),
 * so the option is off and says why; the look without it is offered still.
 *
 * The status is read whenever the page is shown and whenever the Welcome
 * Center window comes back to the front, so a switch made in a terminal
 * while the tour is open is shown as it is.
 * ---------------------------------
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami

import org.kde.plasma.welcome as Welcome

import "kdos" as Kdos

Welcome.ScrollablePage {
    id: page

    show: new Date().getMonth() === 11

    heading: i18ndc("kdos-welcome", "@title:window", "Holiday Look")
    description: i18ndc("kdos-welcome", "@info:usagetip", "For December, KDOS has a winter set: a snowy night in your accent, sleigh bells for the login and notifications, and snow that falls on the desktop. It is off until you turn it on here, and the switch puts back everything it changed.")

    Kdos.Run {
        id: run
    }

    // `kdos season status --json`: {"on", "snow", "splash", "desktops",
    // "accent", "snow_supported"}. A field of another type is read as absent.
    property var season: null
    property bool reducedMotion: false
    property string failure: ""

    readonly property bool seasonOn: season !== null && season.on === true
    readonly property bool snowRefused: season !== null && season.snow_supported === false
    property bool wantSnow: false
    property bool wantSplash: false

    function refresh(): void {
        run.readJson(["kdos", "season", "status", "--json"], (code, value) => {
            page.season = value;
            if (page.seasonOn) {
                page.wantSnow = value.snow === true;
                page.wantSplash = value.splash === true;
            }
        });
        run.config("kdeglobals", "KDE", "AnimationDurationFactor", "", value => page.reducedMotion = value.length > 0 && parseFloat(value) === 0);
    }

    function apply(on: bool): void {
        const argv = ["kdos", "season", on ? "on" : "off"];
        if (on && page.wantSnow && !page.snowRefused) {
            argv.push("--snow");
        }
        if (on && page.wantSplash) {
            argv.push("--splash");
        }
        run.run(argv, (code, text) => {
            page.failure = code === 0 ? "" : text;
            page.refresh();
        });
    }

    readonly property bool shown: page.isCurrentPage && Window.active
    onShownChanged: if (shown) refresh()

    Component.onCompleted: refresh()

    view: Kdos.Flick {
        Kirigami.InlineMessage {
            Layout.fillWidth: true
            type: Kirigami.MessageType.Error
            visible: page.failure.length > 0
            text: page.failure
            showCloseButton: true
            onVisibleChanged: if (!visible) page.failure = ""
        }

        Kirigami.FormLayout {
            Layout.fillWidth: true

            QQC2.Switch {
                id: seasonSwitch
                Kirigami.FormData.label: i18ndc("kdos-welcome", "@label", "Holiday look:")
                enabled: page.season !== null && !run.busy
                checked: page.seasonOn
                text: page.seasonOn ? i18ndc("kdos-welcome", "@option:check", "On") : i18ndc("kdos-welcome", "@option:check", "Off")
                onToggled: page.apply(checked)
                Accessible.name: i18ndc("kdos-welcome", "@option:check accessible", "The holiday look")
            }
            QQC2.CheckBox {
                enabled: page.season !== null && !run.busy && !page.snowRefused
                text: i18ndc("kdos-welcome", "@option:check", "Falling snow on the desktop")
                checked: page.wantSnow && !page.snowRefused
                onToggled: {
                    page.wantSnow = checked;
                    if (page.seasonOn) {
                        page.apply(true);
                    }
                }
                Accessible.name: i18ndc("kdos-welcome", "@option:check accessible", "Let snow fall over the winter wallpaper")
                Accessible.description: page.snowRefused
                    ? i18ndc("kdos-welcome", "@info accessible", "Falling snow needs GPU rendering, and this session renders in software")
                    : page.reducedMotion
                    ? i18ndc("kdos-welcome", "@info accessible", "Reduced motion is on, so the snow stands still")
                    : i18ndc("kdos-welcome", "@info accessible", "The snow stops while a maximised window covers the desktop")
            }
            QQC2.CheckBox {
                enabled: page.season !== null && !run.busy
                text: i18ndc("kdos-welcome", "@option:check", "Snow when the computer starts, and on the login screen")
                checked: page.wantSplash
                onToggled: {
                    page.wantSplash = checked;
                    if (page.seasonOn) {
                        page.apply(true);
                    }
                }
                Accessible.name: i18ndc("kdos-welcome", "@option:check accessible", "Snow on the boot screen and the winter picture on the login screen")
            }
            QQC2.Label {
                Layout.fillWidth: true
                Layout.maximumWidth: Kirigami.Units.gridUnit * 24
                wrapMode: Text.WordWrap
                visible: page.reducedMotion && !page.snowRefused
                text: i18ndc("kdos-welcome", "@info", "Reduced motion is on, so the snow on the desktop stands still.")
            }
            QQC2.Label {
                Layout.fillWidth: true
                Layout.maximumWidth: Kirigami.Units.gridUnit * 24
                wrapMode: Text.WordWrap
                visible: page.snowRefused
                text: i18ndc("kdos-welcome", "@info", "Falling snow needs GPU rendering. This session draws the desktop in software, where the snow would keep several processor cores busy, so the winter picture stands still instead.")
            }
        }

        Kdos.Point {
            icon: "preferences-desktop-wallpaper"
            title: i18ndc("kdos-welcome", "@title", "Only what is KDOS's")
            text: i18ndc("kdos-welcome", "@info", "A wallpaper, lock screen or sound theme you chose yourself is left as it is. Switching the look off, here or with kdos season off, puts back exactly what was there. After the season, KDOS asks once whether to put it away; it never does so by itself.")
        }
    }
}
