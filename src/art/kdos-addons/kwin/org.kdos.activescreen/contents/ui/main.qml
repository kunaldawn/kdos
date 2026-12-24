/*
 * ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   A new window opens on the screen the pointer is on.
 *
 * With several screens, a program started from a launcher on one of them may
 * open its window on another, where it remembered being or where KWin's
 * placement put it. Every new normal window, and every new dialog without a
 * parent, is sent to the screen under the pointer when it appears; a dialog
 * that belongs to a window, a window that is already there, a fullscreen
 * one and a window KWin will not move are left where they are.
 *
 * The move waits until every script has seen the window: the window memory
 * restores a remembered rectangle in its own windowAdded handler, on the
 * screen it was remembered on, and a move made before that restore would
 * be undone by it. Qt.callLater runs after the signal's last handler; the
 * memory takes the moved frame for the person's own and keeps it.
 *
 * SPDX-License-Identifier: MIT
 * ---------------------------------
 */

import QtQuick
import org.kde.kwin as KWinComponents

Item {
    function place(window) {
        if (!window || window.deleted || window.specialWindow || !window.moveable) {
            return;
        }
        if (!(window.normalWindow || window.dialog) || window.transient || window.fullScreen) {
            return;
        }
        const target = KWinComponents.Workspace.screenAt(KWinComponents.Workspace.cursorPos);
        if (target && window.output !== target) {
            KWinComponents.Workspace.sendClientToScreen(window, target);
        }
    }

    Connections {
        target: KWinComponents.Workspace

        function onWindowAdded(window) {
            // A closure per window: Qt.callLater runs one call per function
            // in a turn, with the last arguments, so place itself would drop
            // every window added in the turn but the last.
            Qt.callLater(() => place(window));
        }
    }
}
