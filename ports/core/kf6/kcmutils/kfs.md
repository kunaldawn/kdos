## About

KCMUtils is the KDE Frameworks library for writing and loading a KDE settings page. Such a page
is called a configuration module (KCM), and it is a plugin: a piece of code that a program loads
while it runs. A KCM is either a Qt Widgets plugin built on `KCModule` or a Qt Quick plugin built
on `KQuickConfigModule`.

The framework finds a module by its plugin metadata, loads it and shows it in one of three places:

- in System Settings;
- in a program's own settings dialog (`KPluginWidget`, `KCMultiDialog`);
- alone, with `kcmshell6`.

`kcmdesktopfilegenerator` writes the desktop entry that lists a module in the application menu.

In KDOS, Plasma's System Settings, [dolphin](#port-dolphin)'s settings and the KCMs of every
Plasma module are built on it.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Leaves the translations unbuilt. The gettext catalogues under
  `po/` hold the interface text in other languages, and `ki18n_install()` would compile each one
  into a `.mo` file. The strings in the source are English, and the package-wide English-only rule
  (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language.

## Patches

Both patches are for people who use a screen reader, a program that speaks what is on the screen.
Orca is the screen reader named below.

`kcmoduleqml-backtab.patch` is about Shift+Tab, the backtab, which moves the keyboard focus one
control back. It covers a backtab into a Qt Quick settings page from a widget after it, the Help
or Apply button of System Settings. With the patch the focus lands on the page's last control and
the control's name is spoken.

The page sits inside a `QQuickWidget`. Qt 6.12's `QQuickWidget` moves a backtab to the scene's
last item inside its own `focusInEvent`, before the widget focus is announced. The screen reader's
last focus event is then the unnamed `QQuickWidget` ("layered pane" in Orca), and the control the
focus reached is never read. Upstream KCMUtils has a step for a backtab entering the page, but it
runs on a backtab focus arriving at the page's root item, and Qt 6.12 sends none: the last control
already holds the focus.

The patch records a backtab that enters the `QQuickWidget` from the widgets. Once the widget
holds the focus, the patch moves the focus through the root to the item before the root in the
focus chain. Qt keeps that chain to visible, enabled tab stops, and the focus never stops on the
root. A page with no control is passed through, and only a backtab arriving from a control of the
page leaves it. The patch is to be offered upstream as a merge request against
`frameworks/kcmutils`.

The patch covers the page; System Settings' sidebar, another `QQuickWidget`, is announced by
[qt6-qtdeclarative](#port-qt6-qtdeclarative)'s `quickwidget-focus-accessible.patch`.

`kcmshell-page-stack-accessible.patch` changes how `kcmshell6` describes KPageView's page stack
to a screen reader. The stack is the `KPageStackedWidget` of the `KCMultiDialog` that holds the
module. The patch reports it as a plain container instead of a layered pane, so a screen reader
passes over it. Orca otherwise speaks it as "layered pane 0 items" after the window title when
`kcmshell6` opens, and before the first control on every Tab or Shift+Tab into the page.

The patch installs an accessibility factory in `kcmshell6`'s `main()` before the dialog is built.
The factory matches `KPageStackedWidget` alone, so every other stacked widget keeps its role. It
covers `kcmshell6` alone: a program's own `KCMultiDialog` keeps the stack's default role, and
System Settings carries the same factory in [systemsettings](#port-systemsettings)'
`page-stack-accessible.patch`. It is to be offered upstream as a merge request against
`frameworks/kcmutils`.

## Notes

[kirigami](#port-kirigami) must be installed before this port builds, not only at run time. The
configure step looks up the QML module `org.kde.kirigami` with
`ecm_find_qmlmodule(… REQUIRED)`, and stops if it is missing. The Qt Quick modules draw their
pages with Kirigami.
