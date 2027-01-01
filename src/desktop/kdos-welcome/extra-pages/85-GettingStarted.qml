/*
 * ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   85-GettingStarted.qml — the first-run checklist
 *
 * The same list as the Getting Started tray entry: ChecklistView from
 * plasmoid-kdos-checklist's org.kdos.checklist module, which makes its own
 * model over `kdos checklist --json`. A row ticks itself when the probe
 * finds the thing done, and "Not Now" here dismisses it in the tray too.
 * The tray entry stays until every item is done or dismissed.
 *
 * Below it, Move from Windows and Web Apps, each left out when its entry is
 * not installed.
 * ---------------------------------
 */

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami

import org.kde.plasma.welcome as Welcome

import org.kdos.checklist

import "kdos" as Kdos

Welcome.ScrollablePage {
    id: page

    heading: i18ndc("kdos-welcome", "@title:window", "Getting Started")
    description: i18ndc("kdos-welcome", "@info:usagetip", "A few things worth doing on a new machine. Each one ticks itself when it is done, and the list stays in the system tray until then.")

    readonly property Welcome.ApplicationInfo migrate: Welcome.ApplicationInfo {
        desktopName: "io.kdos.migrate"
    }
    readonly property Welcome.ApplicationInfo webapps: Welcome.ApplicationInfo {
        desktopName: "io.kdos.webapps"
    }

    view: Kdos.Flick {
        ChecklistView {
            Layout.fillWidth: true
        }

        Kdos.Point {
            visible: page.migrate.exists
            icon: "document-import"
            title: i18ndc("kdos-welcome", "@title", "Coming from Windows?")
            text: i18ndc("kdos-welcome", "@info", "Bring your files, bookmarks and Firefox profile over from a Windows disk. Nothing on it is changed.")
            action: i18ndc("kdos-welcome", "@action:button", "Move from Windows")
            actionIcon: "document-import"
            onTriggered: Welcome.Utils.launchApp("io.kdos.migrate")
        }

        Kdos.Point {
            visible: page.webapps.exists
            icon: "applications-internet"
            title: i18ndc("kdos-welcome", "@title", "Sites you use every day")
            text: i18ndc("kdos-welcome", "@info", "Give a site its own window and its own place in the menu, signed in separately.")
            action: i18ndc("kdos-welcome", "@action:button", "Open Web Apps")
            actionIcon: "applications-internet"
            onTriggered: Welcome.Utils.launchApp("io.kdos.webapps")
        }
    }
}
