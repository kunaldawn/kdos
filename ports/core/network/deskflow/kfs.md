## About

Deskflow lets one keyboard and mouse drive several computers on a network. The pointer crosses a
screen's edge to the next machine, and the clipboard goes with it. It continues Synergy and
Barrier.

## Flags

- `-D BUILD_X11_SUPPORT=ON` — the keyboard's languages are read by this part, under Wayland too
- `-D CMAKE_SKIP_INSTALL_RPATH=ON` — leaves `/usr/lib` out of the run path

## Notes

Under Wayland it works through the desktop portal: InputCapture on the machine with the keyboard,
RemoteDesktop on the others. The first listens on TCP port 24800.

[help2man](#port-help2man) writes the manual pages by running the programs.
