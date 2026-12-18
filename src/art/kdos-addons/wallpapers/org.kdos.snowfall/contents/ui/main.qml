/*
 * ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   Snowfall: flakes falling over an accent's winter picture.
 *
 * The picture is one of kdos-addons' winter wallpaper packages, named by its
 * directory in the Image key (`kdos season on` writes the accent in force;
 * the settings page lists all eight), drawn from its images_dark/ SVG when
 * the colour scheme's ground is dark and from images/ when it is light, the
 * way Plasma's own image wallpaper picks between the two. An empty or
 * missing Image falls back to Default, the default accent's package, which
 * the build writes into this package's main.xml.
 *
 * The flakes are QtQuick.Particles points tinted from Kirigami.Theme: the
 * text colour on a dark ground, where it is the lightest thing on screen,
 * and the highlight (the accent) on a light one, where text would fall as
 * dark specks. Nothing here names a colour.
 *
 * MOTION FOLLOWS THE ONE SWITCH, AnimationDurationFactor. With reduced
 * motion the particle system is stopped and the picture stands alone: it
 * carries its own flakes, so the still wallpaper is still a snow scene, and
 * nothing flickers. Plasma's units floor every duration at 1 ms (an animator
 * of 0 does not fire), so reduced motion reads as a longDuration of 1, never
 * 0; a test for 0 would let the snow fall at every factor. The units follow
 * the key as it changes, so the snow stops and starts with it.
 *
 * NOTHING FALLS BEHIND A COVERING WINDOW. A maximised or full-screen window
 * on this screen, desktop and activity hides the wallpaper, and a particle
 * system animating under it would spend a frame's work per frame for a
 * picture nobody sees; on a software renderer that is most of the session's
 * budget. The task manager's model is asked which windows are on this
 * screen, and the system is paused while any of them covers it, so the
 * flakes resume where they stopped when it is restored or minimised.
 *
 * SPDX-License-Identifier: MIT
 * ---------------------------------
 */

import QtQuick
import QtQuick.Window
import QtQuick.Particles
import org.kde.kirigami as Kirigami
import org.kde.plasma.plasmoid
import org.kde.taskmanager as TaskManager

WallpaperItem {
    id: root

    // The settings, held as var: libplasma's type information describes the
    // wallpaper's configuration as an opaque KConfigPropertyMap with no
    // members, so a setting read through that type is a member qmllint
    // cannot find. As var it is the same QQmlPropertyMap, whose properties
    // are the settings.
    readonly property var settings: root.configuration
    readonly property string pack: {
        const chosen = String(root.settings.Image || "");
        return (chosen.length > 0 ? chosen : String(root.settings.Default)).replace(/^file:\/\//, "").replace(/\/+$/, "");
    }
    readonly property bool darkGround: Kirigami.ColorUtils.brightnessForColor(Kirigami.Theme.backgroundColor) === Kirigami.ColorUtils.Dark
    readonly property bool moving: Kirigami.Units.longDuration > 1
    property bool covered: false
    readonly property rect screenRect: Qt.rect(Screen.virtualX, Screen.virtualY, Screen.width, Screen.height)

    // The one fixed picture size the packages carry: their SVGs are drawn
    // at 3840x2160 and rendered here at the screen's size.
    readonly property real artWidth: 3840
    readonly property real artHeight: 2160

    function recount(): void {
        let hidden = false;
        for (let i = 0; i < tasks.count && !hidden; ++i) {
            const idx = tasks.makeModelIndex(i);
            const big = tasks.data(idx, TaskManager.AbstractTasksModel.IsMaximized) === true
                || tasks.data(idx, TaskManager.AbstractTasksModel.IsFullScreen) === true;
            hidden = big && tasks.data(idx, TaskManager.AbstractTasksModel.IsMinimized) !== true;
        }
        root.covered = hidden;
    }

    Rectangle {
        anchors.fill: parent
        color: Kirigami.Theme.backgroundColor
    }

    Image {
        id: picture
        anchors.fill: parent
        asynchronous: true
        fillMode: Image.PreserveAspectCrop
        // Covering the screen with the aspect kept: the SVG is rendered at
        // the size it is shown, never scaled up from a smaller raster.
        readonly property real cover: Math.max(width / root.artWidth, height / root.artHeight)
        sourceSize: Qt.size(Math.ceil(root.artWidth * cover), Math.ceil(root.artHeight * cover))
        source: root.pack.length > 0
            ? "file://" + root.pack + "/contents/" + (root.darkGround ? "images_dark" : "images") + "/3840x2160.svg"
            : ""
    }

    ParticleSystem {
        id: snow
        anchors.fill: parent
        running: root.moving
        paused: root.covered
        visible: root.moving
    }

    // Hidden with the system: a system stopped while it runs keeps its
    // last particles, which would stay on the picture as frozen flakes.
    ImageParticle {
        system: snow
        anchors.fill: parent
        visible: root.moving
        source: "qrc:///particleresources/fuzzydot.png"
        color: root.darkGround ? Kirigami.Theme.textColor : Kirigami.Theme.highlightColor
        alpha: 0.8
        alphaVariation: 0.2
        entryEffect: ImageParticle.Fade
    }

    Emitter {
        id: cloud
        system: snow
        x: -root.width * 0.05
        y: -Kirigami.Units.gridUnit
        width: root.width * 1.1
        height: 1
        readonly property real speed: Math.max(10, root.settings.Speed)
        emitRate: Math.max(1, root.settings.Density) * root.width / 1000
        lifeSpan: (root.height + 2 * Kirigami.Units.gridUnit) / speed * 1000
        // Born a whole fall in the past, so the screen is full of snow from
        // the first frame rather than filling from the top.
        startTime: lifeSpan
        size: Kirigami.Units.smallSpacing * 2
        sizeVariation: Kirigami.Units.smallSpacing
        velocity: AngleDirection {
            angle: 90
            angleVariation: 8
            magnitude: cloud.speed
            magnitudeVariation: cloud.speed * 0.4
        }
    }

    Wander {
        system: snow
        anchors.fill: parent
        affectedParameter: Wander.Position
        xVariance: Kirigami.Units.gridUnit * 2
        pace: Kirigami.Units.gridUnit * 2
    }

    TaskManager.VirtualDesktopInfo {
        id: desktops
    }

    TaskManager.ActivityInfo {
        id: activities
    }

    TaskManager.TasksModel {
        id: tasks
        groupMode: TaskManager.TasksModel.GroupDisabled
        filterByVirtualDesktop: true
        filterByActivity: true
        filterByScreen: true
        virtualDesktop: desktops.currentDesktop
        activity: activities.currentActivity
        screenGeometry: root.screenRect
        onCountChanged: root.recount()
        onDataChanged: root.recount()
        onModelReset: root.recount()
    }

    Component.onCompleted: recount()
}
