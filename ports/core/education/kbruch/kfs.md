## About

KBruch is KDE Education's fraction trainer. It sets exercises on adding, subtracting,
multiplying and dividing fractions, comparing them, converting between fractions and decimals,
mixed numbers, percentages and factorising numbers. It checks each answer and keeps a score. It
is a plain Qt Widgets program, one built from Qt's classic desktop controls.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Stops the configure step with an error if
  [kdoctools](#port-kdoctools) is missing. Upstream marks it optional and, without it, skips the
  `doc/` directory and the handbook with it.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

`KAboutData` gives the window the app_id `org.kde.kbruch`, the name of upstream's entry. The
app_id is the name a Wayland window announces, and the desktop uses it to match the window to its
menu entry.

The entry's `Exec` line, the command the menu runs, passes `-qwindowtitle %c -qwindowicon kbruch`.
These are Qt's own options, and they set the title and the icon the window starts with.
