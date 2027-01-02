## About

KNotifications sends a KDE program's desktop notifications and plays their sounds, through
[libcanberra](#port-libcanberra). In a Plasma session [plasma-workspace](#port-plasma-workspace)
shows them.

## Notes

Without [qt6-qtdeclarative](#port-qt6-qtdeclarative), the configure leaves out the QML module and
prints nothing, and a program that imports it fails when it starts. `build.sh` checks that the
module is in the package.
