## About

KDominate is a tactical board game in the style of Ataxx. Each move clones a piece to a
neighbouring square or jumps it two squares away, and every opposing piece next to where it lands
changes sides.

You can play it three ways:

- against a computer opponent;
- with two people at one screen;
- with two computer players while you watch.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, the files that hold
  the program's text in other languages. KDOS packages are English-only, and that package-wide
  rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

Upstream builds its unit tests only with `BUILD_TESTING`, which is off, so `Qt6Test` is not needed.
The tarball carries no translated handbook.

The window's Wayland app_id is `org.kde.kdominate`. An app_id is the name a window reports for its
application, and the task manager uses it to find the window's desktop entry, the file that gives
a program its menu name and icon. `KAboutData` builds that desktop file name from the component
name and its organisation domain, `kde.org`. The desktop entry's file has the same name, and
upstream's entry sets no `StartupWMClass`, so the task manager pairs the window with its entry
without a patch.
