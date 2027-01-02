## About

Printrun sends G-code to a 3D printer over USB. The port installs the console half: `pronsole`, and
`printcore` under it.

## Flags

- `--no-deps` — `requirements.txt` also names what the graphical programs need, such as wxPython.

## Notes

- **The graphical programs are removed.** `pronterface.py` and `plater.py` import pyglet and
  puremagic, which are not ports.
- **The desktop entry is the recipe's own.** Upstream's is named "Printer console", and a search for
  "Printers" finds it before the settings page. Keep the word "printer" out of its name and
  keywords.
- **No sleep inhibit.** `pronsole` asks for one through dbus-python, which is not in `depends`.
  Without it the print goes on and the screen may lock.
