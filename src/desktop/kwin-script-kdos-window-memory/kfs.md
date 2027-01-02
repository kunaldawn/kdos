## About

This KWin script opens a program's window where its last one closed, which a program cannot do itself on
Wayland. It also centres and grows first windows that open too small. What it restores and its settings
are in [KWin](../../../docs/kdos/04-programs/kwin.md#window-memory).

## Notes

- **Read a window's state through `Qt.callLater`, never in the signal.** KWin sends the new frame
  before it updates `maximizeMode` and `fullScreen`, and the maximised frame would be recorded as the
  floating one.
- **A splash carries no mark on Wayland.** The script knows one by its fixed size, or by its process
  opening or closing another window within three seconds. Its place is not recorded. The first launch
  cannot tell.
- **Do not grow a window without a border.** It is a splash, or a program that draws its own title bar
  and picks its own size.
- **A program that is small by design goes in `keepOwnSize`** in `memory.js`, by its application id.
- **A record made at another screen scale restores the place only**, not the size.
- **The test runs only in the development container**, through `testing/plasmatest.sh`.
