## About

GNU Emacs is a text editor built around a Lisp interpreter, so a user can read and change nearly all
of it while it runs. This build draws with GTK 3 directly on Wayland, and `emacs -nw` runs in a
terminal.

## Flags

- `--with-pgtk` — Draws through GTK alone; without it Emacs is an X11 program under Xwayland.
- `--disable-build-details` — Leaves the build host's name and the time out, so two builds match.
- `--with-native-compilation=no` — Needs libgccjit, which [gcc](#port-gcc) is built without.
- `--with-tree-sitter` — Stops the configure when [tree-sitter](#port-tree-sitter) is missing.
- `--without-pop` — `movemail` over POP sends passwords in the clear.
- `--with-systemduserunitdir=no` — Installs no unit under `usr/lib/systemd`, which `kpkg` refuses;
  the recipe also deletes the copy of `emacs.service` in the data directory.
- `--without-xwidgets` — An embedded browser, which needs WebKitGTK.

## Notes

- **The `.pdmp` file must match the binary.** Emacs does not start without the one named by the
  binary's fingerprint.
- **The recipe deletes the compiled Lisp and manuals the archive ships**, and builds them one file at
  a time without address randomisation. Otherwise two builds differ.
- **No tree-sitter grammars are packaged.** `treesit-install-language-grammar` fetches one.
