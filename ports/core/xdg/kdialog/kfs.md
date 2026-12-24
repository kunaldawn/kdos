## About

KDialog lets a shell script show KDE dialogs. It offers:

- message and yes/no boxes;
- text, password and combo-box prompts;
- check and radio lists;
- file and folder pickers, a colour picker and a calendar;
- passive popups;
- a progress bar that the script drives over D-Bus, the message bus desktop programs talk over.

KDialog prints what the person chose on standard output and answers with its exit status, so the
script can act on both. Browsers and scripts that run under KDE call it for their file pickers.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_X11=ON` — Make [libX11](#port-libX11) a requirement, so the build
  stops if it is missing. KDialog uses it for one thing: `--geometry` takes an X geometry string,
  and `XParseGeometry` parses it. Without libX11 the option is accepted and ignored. Under Wayland
  the size the string gives still applies. The position does not, since a Wayland client cannot
  place its own window.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, which the
  package-wide English-only rule would remove anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

`--attach` makes a dialog the child of another window through KWindowSystem. Under Wayland the
value is an exported xdg-foreign handle, a name one program gives out for its own window, and not
an X window id. So only a caller that exports its window can attach to it.

The desktop entry is `NoDisplay=true` upstream, which keeps KDialog out of the application menu.
It is started by scripts, never from the menu.
