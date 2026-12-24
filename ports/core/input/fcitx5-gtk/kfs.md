## About

fcitx5-gtk connects programs written with the GTK toolkit to [fcitx5](#port-fcitx5), the program
that turns keystrokes into text a keyboard cannot type directly. It installs:

- an input-method module for GTK 3 (`/usr/lib/gtk-3.0/3.0.0/immodules/im-fcitx5.so`);
- an input-method module for GTK 4 (`/usr/lib/gtk-4.0/4.0.0/immodules/libim-fcitx5.so`);
- `libFcitx5GClient`, the library both modules are built on. It is the client for the running
  fcitx5 over D-Bus, the message bus that programs on one machine use to talk to each other.

A GTK program that loads the module speaks to fcitx5 over the session bus directly, without
KWin's `text-input` between them. So the module is what gives a GTK program on X11 (under
Xwayland) an input method.

The package also has two checking tools. `fcitx5-gtk3-immodule-probing` and
`fcitx5-gtk4-immodule-probing` print which module a GTK program would choose; `fcitx5-diagnose`
runs them.

Which module a GTK program chooses when `GTK_IM_MODULE` is unset differs between the two toolkits,
and the [Input methods](../../../../docs/kdos/03-architecture/session.md#input-methods) section
of the session chapter says which route each one takes.

## Flags

- `-D ENABLE_GTK2_IM_MODULE=OFF` — Builds no GTK 2 module. Upstream builds one by default and then
  requires GTK 2, which is not a port.
- `-D ENABLE_GTK3_IM_MODULE=ON`, `-D ENABLE_GTK4_IM_MODULE=ON` — Build the two modules. The recipe
  names them because each one is the reason for a [gtk3](#port-gtk3) or [gtk4](#port-gtk4)
  dependency. Both GTKs are built with their X11 backend, so both modules link
  [libX11](#port-libX11) as well.
- `-D ENABLE_GIR=OFF` — Builds no `FcitxG-1.0` GObject introspection data for `libFcitx5GClient`.
  Introspection data describes a library so that other programming languages can call it.
  Nothing in the tree loads it, and building it would make gobject-introspection a dependency.
- `-D FCITX5_GTK_VERSION=$version` — Sets the version on the `Version:` line of
  `Fcitx5GClient.pc`, the pkg-config file that tells other builds about the library. The template
  reads this variable and upstream's CMake never sets it, so the line would be empty, and
  `kpkg`'s lint refuses a package whose pkg-config file has an empty `Version`.

## Notes

GTK 3 needs a list before it will load this module. It loads a module that is not compiled into
`libgtk-3` only through the list in `/usr/lib/gtk-3.0/3.0.0/immodules.cache`.
[gtk3](#port-gtk3) is built with every one of its own modules compiled in, so it installs no such
list.

`build.sh` writes the list itself, in three steps:

- It runs `gtk-query-immodules-3.0` on the staged module, the copy in the directory where the
  package is put together. The staging directory is on `LD_LIBRARY_PATH` so that the module's own
  `libFcitx5GClient` resolves.
- It checks that the list names `fcitx5`. A list that does not fails the build instead of
  shipping a module GTK 3 never loads.
- It strips the staging prefix from the path the tool records.

This package owns the file; a second port with a loadable GTK 3 module would have to write the
list for both.

GTK 4 needs no such list: it loads every module in `immodules/` through GIO's extension points.

The source is a `.tar.zst`, a tar archive compressed with Zstandard. `kpkg` copies it into the
work directory whole instead of unpacking it, so `build.sh` unpacks it, as the other fcitx5
recipes do.
