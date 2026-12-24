## About

[Vala]{.idx} is a programming language that reads like C#. Its compiler translates a Vala
program into C that uses GObject, the object system of the GLib library. The port installs the
compiler, `valac`, the `vapigen` binding generator and the bundled `.vapi` bindings. A `.vapi` file
describes a C library to the Vala compiler, so that Vala code can call that library.

GNOME libraries generate their `.vapi` bindings with it (libadwaita, gtksourceview, vte, libsecret
and libpeas with `-Dvapi=true`, librsvg with `-Dvala=enabled`). Vala applications such as dino,
deja-dup and font-manager are compiled with it.

## Flags

- `--disable-valadoc` — Builds no `valadoc`, the documentation generator. It needs graphviz's
  `libgvc` library, and configure stops when that is missing. [graphviz](#port-graphviz) is built
  in `43_toolkits`, after this port's phase.
