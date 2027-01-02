## About

Gives each of KDOS's terminal programs one key: it raises the program's window, goes to the next one, or
opens the first. See [Run-or-raise](../../../docs/kdos/04-programs/kwin.md#run-or-raise).

## Notes

- Every Konsole window has the same app id, so the script finds a program by the window's caption. A
  window that the key opened is titled `<program>`; one opened another way has Konsole's own
  `<dir> : <program>`.
- A KWin script cannot start a program. It calls the `_launch` action of an entry in
  `/usr/share/kglobalaccel/`, which kglobalacceld runs. The entries carry no key, because a key has one
  owner, and here that is the script.
- The programs named in the script and the entries beside it must match; CMake stops if they differ.
- `--hold` keeps the window open when a program cannot start, so its error can be read.
- The programs are not in `depends`. The key of one that is missing opens a Konsole window with a shell.
  Most are not on the installation medium; install them by name, and `ikhal` as `khal`.
