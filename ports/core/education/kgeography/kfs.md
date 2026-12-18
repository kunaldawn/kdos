## About

KGeography is KDE's geography trainer. It shows maps of countries and regions of the world. You
can browse the maps, or be quizzed on the names, capitals and flags of the places on them.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`; the image is
  English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The desktop entry, the file that puts the program in the menu, is KDOS's own, written over
upstream's. Its `StartupWMClass` is `org.kde.kgeography`, the desktop file name KAboutData sets
and the window's Wayland app_id, the name the window announces, so the task manager can match the
window to its entry.
