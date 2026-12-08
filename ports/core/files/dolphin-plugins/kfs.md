## About

dolphin-plugins is a set of add-ons for Dolphin, KDE's file manager. This port builds these:

- The Git plugin shows each file's state as an overlay, a small mark drawn over the file's icon.
  It also puts commit, push, pull, checkout and log in the context menu, the menu a right-click
  opens.
- The Makefile action runs a target from the context menu of a `Makefile`.
- The ISO action mounts and unmounts a disc image, and an overlay marks an image that is mounted.

## Flags

- `-D BUILD_svn=OFF` — Together with `-D BUILD_hg=OFF` and `-D BUILD_bazaar=OFF`, leaves out the
  Subversion, Mercurial and Bazaar plugins. Each one runs its tool's command line (`svn`, `hg`,
  `bzr`) for every folder it marks. None of the three tools is a port, so the plugins would
  activate in a checkout and then fail on every action. A switch is turned on together with its
  tool's port in `depends`, once that port exists.
- `-D BUILD_dropbox=OFF` — Leaves out the Dropbox plugin. It talks to the proprietary Dropbox
  client through that client's socket in `~/.dropbox`, and that client is not something this tree
  can build.
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`. kpkg's
  English-only rule would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Wno-dev` — Silences the warnings CMake prints for the project's own developers.

## Notes

The version-control plugins build against `DolphinVcs`, the plugin interface library that
[dolphin](#port-dolphin) installs. The configure step requires it, so dolphin is a dependency of
this port. That dependency decides where both ports sit in the build order. The `44_apps` phase
holds only ports that nothing depends on, so dolphin, which reaches a toolkit, moves into
`43_toolkits`. dolphin-plugins itself, which nothing depends on, stays in `44_apps`.

Two of the plugins rely on other programs when they run:

- The Git plugin runs [git](#port-git), which is in `depends` for run time only.
- The ISO action asks udisks2, the disk management service, over D-Bus to set up a loop device
  (`LoopSetup`) and mount it. A loop device makes a file usable as if it were a disk. The request
  runs without a password in an active elogind session under [udisks2](#port-udisks2)'s polkit
  defaults.

Each switch in the Flags section is a `BUILD_<directory>` option that ECM's
`ecm_optional_add_subdirectory()` creates, one for each plugin directory in the source. The
subdirectories left at their default, on, are `git`, `makefileactions`, `mountiso` and
`mountedisooverlay`.
