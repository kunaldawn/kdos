## About

Plasma Welcome Center is the tour at the first Plasma login. A module of [kded](#port-kded) opens it,
and KDOS adds its own pages through [kdos-welcome](#port-kdos-welcome).

## Notes

Distribution pages are QML files in `/usr/share/plasma/plasma-welcome/extra-pages/`, shown in
file-name order. `early-distro-pages.patch` puts those named `00-` to `09-` straight after the first
page; the others come before the last.

KDOS's own pages need two more patches. The Keys page calls the function `shortcut-texts.patch` adds,
and so does `kdos-powerful-cards.patch`, which is applied after it. The Release Notes entry needs
`release-notes-pages.patch` to open while the tour runs.

The build does not check for the QML modules the pages import. Keep them in `depends`: a page fails to
load without [qt6-qt5compat](#port-qt6-qt5compat), [plasma5support](#port-plasma5support) or
[milou](#port-milou), and the Network page lists nothing without [plasma-nm](#port-plasma-nm).
