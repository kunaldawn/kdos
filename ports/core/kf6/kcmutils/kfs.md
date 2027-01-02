## About

KCMUtils is the library for writing and loading a KDE settings page (KCM). System Settings,
[dolphin](#port-dolphin)'s settings and `kcmshell6`, which shows one page alone, are built on it.

## Notes

[kirigami](#port-kirigami) must be there at build time: the configure looks for its QML module and
stops.

Both patches are for screen readers. Each has a partner that covers the rest of System Settings:
`quickwidget-focus-accessible.patch` in [qt6-qtdeclarative](#port-qt6-qtdeclarative) for the
sidebar, and `page-stack-accessible.patch` in [systemsettings](#port-systemsettings) for the page
stack. Test all four after a Qt bump, with Shift+Tab into a settings page while Orca runs.
