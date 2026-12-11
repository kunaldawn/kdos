## About

Baloo is KDE's file search. It keeps an index of your files and answers searches from that index.

Its library, `KF6::Baloo`, answers queries by name, type, tag and content. The index is kept in an
LMDB database ([lmdb](#port-lmdb)) under `~/.local/share/baloo/`. The library also reads and
writes the tags and ratings KDE applications attach to files.

The port also builds the per-user indexer that fills that index. It is two programs:

- `baloo_file` walks the indexed folders, records every file's name and type, and follows changes
  through inotify, the kernel interface that tells a program when a file changes.
- `baloo_file_extractor`, which `baloo_file` starts, reads each file's text and metadata through
  [kfilemetadata](#port-kfilemetadata).

Around them come:

- the command-line tools `balooctl6`, `baloosearch6` and `balooshow6`;
- the `baloosearch:`, `tags:` and `timeline:` KIO workers, the helper programs through which KDE
  applications open addresses of those kinds;
- the kded module that refreshes an open search folder (kded is KDE's background service, and a
  module is a plugin it loads);
- the QML modules `org.kde.baloo` and `org.kde.baloo.experimental`, for programs written in Qt's
  QML interface language.

In KDOS these are built on Baloo: KRunner's file search in
[plasma-workspace](#port-plasma-workspace), and [dolphin](#port-dolphin)'s search, information
panel and tags.

## Flags

- `-D BUILD_INDEXER_SERVICE=ON` — Builds `baloo_file`, `baloo_file_extractor`, `balooctl6` and the
  indexer's D-Bus interfaces (D-Bus is the message bus programs use to call one another). It also
  installs `/etc/xdg/autostart/baloo_file.desktop`, which starts the indexer with each Plasma
  session. Without them the library only queries an index nothing writes, and every search, tag
  view and timeline is empty. This is upstream's default. The recipe names it so the service
  cannot drop out unnoticed.
- `-D BUILD_EXPERIMENTAL=OFF` — Leaves out `baloodb`, a tool for inspecting the database by hand,
  which upstream marks experimental. The `org.kde.baloo.experimental` QML module is not behind
  this switch and is built. The Plasma search settings page reads the indexer's progress from that
  module.
- `-D KF_SKIP_PO_PROCESSING=ON` — Makes `ki18n_install(po)` return at once, so none of the message
  catalogues (the translation files) in `po/` is compiled or installed. kpkg removes every
  non-English catalogue from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so the switch only saves build time.

## Notes

**The indexer can go missing without an error.** The indexer, the KIO workers and the command-line
tools are built only when the configure step finds inotify. The check is ECM's `FindInotify`. It
reports the kernel interface found when `sys/inotify.h` exists, which musl, the C library KDOS
uses, provides. When the header does not exist it reports nothing at all, so not even
`CMAKE_REQUIRE_FIND_PACKAGE_Inotify`, the CMake variable that turns an optional package into a
required one, would stop a build without it. `build.sh` therefore checks for
`/usr/lib/libexec/kf6/baloo_file` after the install and stops the build when it is missing.

**The systemd unit is removed, and the autostart entry starts the indexer.** The install puts a
systemd user unit, `kde-baloo.service`, under `/usr/lib/systemd`. `build.sh` removes the
directory, since KDOS has no systemd (see
[No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd-init-units-or-service-manager)).
The autostart entry starts the indexer instead, and only while `~/.config/baloofilerc` has
`[Basic Settings] Indexing-Enabled=true`. That is the entry's `X-KDE-autostart-condition`, and it
counts as true when the key is absent. `baloo_file` reads the same key when it starts and exits at
once when it is false.

**What bounds the indexer.** The unit's CPU and I/O weights and its memory ceiling do not apply
without the unit. What bounds the indexer is its own start-up:

- `baloo_file`, and each `baloo_file_extractor` it starts, drops to nice 19 and the idle I/O
  class. Nice 19 is the lowest CPU priority an ordinary process can have, and the idle I/O class
  gets the disk only when no other program wants it.
- Each also asks `sched_setscheduler()` for a lower scheduling class, `SCHED_BATCH` for the
  indexer and `SCHED_IDLE` for the extractor. musl does not implement that call and fails it with
  `ENOSYS`, so both keep the normal class and nice 19 is the whole of the CPU bound.

The indexer also asks `org.freedesktop.PowerManagement` on the session bus whether to save power.
PowerDevil answers true on battery, and while it should save power the indexer does no content
indexing and no clean-up of stale entries. With no answer on the bus it treats the machine as on
mains power.

**What is indexed.** The indexer reads this from `baloofilerc`. The keys are:

- `[General] only basic indexing`: names and types, no file contents;
- `folders`: the home directory when unset;
- `exclude folders`, `exclude filters` and `exclude mimetypes`;
- `index hidden folders`: off when unset, so `~/.cache`, `~/.local` and every other dot-directory
  are skipped.

Upstream's defaults already skip version control directories, CMake and Ninja build trees,
`node_modules`, Python environments, object files and disk images. A configured `exclude filters`
list has upstream's appended to it as long as `exclude filters version` is older than upstream's,
or absent, so a distribution default adds patterns without dropping upstream's. KDOS's
distribution defaults for this file live in the XDG configuration cascade under
`/usr/share/kdos/xdg`, not in this port. Folder lists are read as paths, so `$HOME` in them is
expanded.
