## About

Zanshin is a to-do manager built around Getting Things Done, a method for organising work. It
gives you an inbox, projects, contexts and a workday view over the to-dos of Akonadi calendars.
Akonadi is the KDE service that stores calendars, contacts and mail for the applications that
show them, so the to-dos are the same ones [korganizer](#port-korganizer) and
[merkuro](#port-merkuro) show.

Zanshin runs on its own or as a page of [kontact](#port-kontact). Its plugin for KRunner, the
Plasma search box, is built against [krunner](#port-krunner) and adds a to-do from the search box
with `todo: <text>`.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — compile none of the translation catalogues in `po/`. A
  catalogue holds the program's text in one language. kpkg removes every non-English catalogue
  from the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.

## Notes

[krunner](#port-krunner) is `REQUIRED`, which in CMake means the configuration stops when the
package is not found, and there is no switch to turn it off. Zanshin needs it for the runner
plugin, which goes to `/usr/lib/qt6/plugins/kf6/krunner`. The search box that loads the plugin
belongs to the Plasma session, which is installed on its own and not named in this port's
`depends`. [boost](#port-boost) is `REQUIRED` for one header-only utility.

[kdepim-runtime](#port-kdepim-runtime) is in `depends` for run time only. A to-do lives in an
Akonadi calendar, and without a calendar resource Zanshin has nowhere to keep one.

The Wayland app id is the name a window reports, and the task manager uses it to find the
window's desktop entry. Zanshin's is `org.kde.zanshin`, the desktop file name that `KAboutData`
derives from the component name `zanshin`. That is also the name of the entry upstream installs,
which carries no `StartupWMClass`. So the task manager matches the window to the entry with no
change.
