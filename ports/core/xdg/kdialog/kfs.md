## About
Lets a shell script show KDE dialogs: messages, questions, file pickers and a progress bar.

## Flags
- `-D CMAKE_REQUIRE_FIND_PACKAGE_X11=ON` — Without libX11, `--geometry` is accepted and ignored.

## Notes
On Wayland `--attach` takes an exported xdg-foreign handle, not an X window id.
