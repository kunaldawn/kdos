## About

KDeclarative is a set of QML modules: shortcut and colour pickers, drag and drop, shader effects,
and the plugin interface of the clock's calendar. Plasma, System Settings, [kwin](#port-kwin) and
[haruna](#port-haruna) import them.

## Notes

The configure requires [kglobalaccel](#port-kglobalaccel), which checks a new shortcut against the
global ones, and [ki18n](#port-ki18n)'s QML module. The shaders are compiled with `qsb` from
[qt6-qtshadertools](#port-qt6-qtshadertools).
