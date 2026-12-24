## About

`kwin-script-kdos-runraise` gives each of KDOS's terminal programs one key. The key works like this:

- when the program has a window open, the key raises it;
- when it has none, the key opens one in Konsole, KDE's terminal emulator;
- pressed again from one of the program's windows, it moves to the next, so repeated presses walk
  all of them.

| Key | Program |
|---|---|
| Meta+Shift+M | `mc`, files |
| Meta+Shift+E | `aerc`, mail |
| Meta+Shift+B | `lynx`, the web |
| Meta+Shift+U | `rmpc`, music |
| Meta+Shift+C | `ikhal`, the calendar |
| Meta+Shift+G | `iamb`, chat |
| Meta+Shift+W | `micro`, the editor |

The port is a KWin script written in QML, Qt's language for describing interfaces. KWin is
Plasma's window manager, and a script is a small plugin it loads. This one is a KWin/Script
package installed to `/usr/share/kwin/scripts/kdos_runraise/`, with one desktop entry per program
in `/usr/share/kglobalaccel/`.

The keys are KWin actions, so they are listed under KWin on System Settings' Shortcuts page, where
each can be changed. They are also on the key card. Each is named "Raise or Open <program>
(<what>)", with the program's command as it is typed: "Raise or Open lynx (web)" beside "Raise or
Open mc (files)".

## Flags

- `-D BUILD_TESTING=OFF` — Builds no tests. The test is QML (`tests/tst_raise.qml.in`), run by
  `qmltestrunner`; `testing/plasmatest.sh` builds it in the development container, where Qt's test
  runner is.

## Notes

**Finding a program's window.** Konsole gives every window one application id,
`org.kde.konsole`, so the id cannot tell one program's window from another's. The script finds a
window by its caption, the text in its title bar, and matches two forms:

- A window the key opened runs `konsole --hold -p tabtitle=<program> -e <program>`, whose caption
  is the program's name.
- A window opened any other way, from the application menu or by typing the name in a shell,
  carries Konsole's own tab title `<dir> : <program>`.

A program that sets its own window title does not change either, because Konsole shows that title
in the caption only when "Show window title on the title bar" is turned on.

**Opening a window.** A KWin script cannot start a program, so the script asks kglobalacceld, the
KDE service that holds the global shortcuts, to do it. Each program's desktop entry in
`/usr/share/kglobalaccel/` is loaded by kglobalacceld as a component of its own. The script opens
a window by invoking that component's `_launch` action over D-Bus, the message bus that desktop
programs use to talk to each other. That runs the entry's `Exec` line through KIO.

The entries carry no key: a key has one owner, and it is the script's. They are on the Shortcuts
page as "<program> in a New Window", which is what they do, and a person can bind one to a key of
its own. CMake refuses to configure when the programs the script names and the entries beside it
differ.

**Why the window stays open.** `--hold` keeps the window after the program exits. A program that
cannot start (`rmpc` with no MPD to connect to, `iamb` with no configuration) therefore leaves its
error on screen instead of a window that closes before it can be read. A window held after a
normal quit keeps its caption, so the key raises it until it is closed.

**Programs that are not installed.** No program here is a dependency of the port: each is a
terminal program a person may remove without losing the rest. The port is on the installation
medium and of its seven programs only `lynx` is, through `xdg-utils`. The other six install one
name a command, as `kdos update install` takes them:
`for p in mc aerc rmpc khal iamb micro; do sudo kdos update install "$p"; done` (`ikhal` is
`khal`'s).

A program that is not installed still has its key. The key opens a Konsole window titled after the
program, holding a shell. Konsole's "could not find" line comes before the shell's greeting, which
scrolls it out of view.
