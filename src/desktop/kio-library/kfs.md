## About

`kio-library` makes the offline library a folder you can browse in Dolphin or any KDE file
dialog.

The port's KIO worker, `kio_library`, serves the address `library:/`. A KIO worker is a plugin
that KIO, KDE's file-handling library, loads into a helper process to serve one kind of address.
(A plugin is a small library that a program loads while it runs.) The folder has five shelves,
which list what is on this machine:

| Shelf | What it lists |
|---|---|
| Books | ZIM archives, the KDOS book and KDOS from Scratch |
| Maps | Organic Maps' `.mwm` files |
| Models | llama.cpp's `.gguf` models, whisper.cpp's `ggml-*.bin` and Piper's voices |
| Docsets | Zeal's `.docset` directories |
| Courses | Kolibri's channels |

Each item shows its size, and opening it opens the file itself with the program the menu would
choose. The worker also reports the
[data pack](../../../docs/kdos/06-reference/glossary.md#data-pack) or package an item came from,
in its extra field `Pack`, which Dolphin does not display.

The worker writes nothing. It finds each item where its program keeps it:

- Books: kiwix-manage's `/var/lib/kiwix/library.xml`, Kiwix Desktop's own
  `~/.local/share/kiwix-desktop/library.xml`, and the ZIM files in `/usr/share/kiwix` and
  `~/.local/share/kiwix`;
- Maps: `/usr/share/organicmaps/data` and Organic Maps' `~/.local/share/OMaps`;
- Models: `/usr/share/llama.cpp/models`, `/usr/share/whisper.cpp/models` and
  `/usr/share/piper/voices`, and the same under `~/.local/share`;
- Docsets: Zeal's `~/.local/share/Zeal/Zeal/docsets` and `/usr/share/zeal/docsets`;
- Courses: Kolibri's `/var/lib/kolibri/content/databases`.

A data pack names its items itself, with a launcher it installs. The launcher is a desktop file
that carries four keys:

- `Categories=X-KDOS-Library;`
- `X-KDOS-Library-Kind=` one of the five shelves
- `X-KDOS-Library-Path=` the item's absolute path
- `X-KDOS-Pack=` its id

The launcher's Name and Icon win over what the scan found. The launcher is also the item's entry
in the menu's Library category, which `/etc/xdg/menus/applications-merged/kdos-library.menu` adds
with its directory file `kdos-library.directory`. A declared directory holding an `index.html`
opens the index.

The port also installs `kdos-library-place`, which runs at every login from `/etc/xdg/autostart`.
The first time, it adds Library to the Places panel of Dolphin and every file dialog, through
KIO's own Places model.

## Flags

- `-S "$PORT_SRC"` — Tells CMake where the source code is: the port's own directory. A port that
  is KDOS's own code has no tarball to unpack, so `$SRC` is empty and only the build tree is made
  there.
- `-D KDE_INSTALL_USE_QT_SYS_PATHS=ON` — Installs the worker into Qt's own plugin directory,
  `/usr/lib/qt6/plugins/kf6/kio`, where KIO looks for workers.
- `-D KDE_INSTALL_LIBEXECDIR=libexec` — Puts `kdos-library-place` in `/usr/libexec/kdos`, the
  path its autostart entry names. The default that ECM, KDE's set of CMake helpers, picks for
  this tree's layout is `lib/libexec`.
- `-D BUILD_TESTING=OFF` — Builds no tests into the package. The QtTest suite in `tests/` builds
  a whole fake machine in a temporary directory. It is run by `make plasmatest` in the
  development container, not by the image build.
- `-D CMAKE_INSTALL_PREFIX=/usr`, `-D KDE_INSTALL_LIBDIR=lib`, `-D CMAKE_BUILD_TYPE=Release` —
  Set the tree's prefix (the directory everything installs under) and its library directory, and
  ask for an optimised build. Without the library setting ECM would put libraries under `lib64`.
  With the prefix `/usr`, ECM puts the menu and the autostart entry under `/etc`.

## Notes

**Which pack an item came from.** An item's pack is the first of these that names it:

1. the launcher's `X-KDOS-Pack`;
2. the data pack whose [graft](../../../docs/kdos/06-reference/glossary.md#graft), recorded in
   `/var/lib/kdos/packs/pack-manifest`, the item lies under;
3. the kpkg package whose file list in `/var/lib/kpkg/db` names it.

Reading every package's list is the slow part. The worker therefore keeps what was found, and
what was looked for and not found, in `~/.cache/kdos/library-owners`, and trusts it until kpkg's
database directory changes. An item under the home is the user's own and has no pack.

**The Places entry.** KIO seeds a new Places list with its own defaults and has no hook a
distribution can add one through, so the Places entry is added by the user's session, once. A
marker, `~/.config/kdos/library-place`, records it, so a user who removes the entry has it stay
removed.

**Names.** An item's name in the URL is its file's own name. A second file of the same name on
one shelf is numbered, `a.zim~2`, as a file manager names a copy. A Piper voice is listed only
with its `.onnx.json` beside it, since one without the other does not speak.

**Testing.** `KDOS_LIBRARY_ROOT`, when set, is put in front of every system path, which is how
the worker is pointed at a fixture tree, a made-up set of files for a test.
