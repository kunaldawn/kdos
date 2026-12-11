## About

Ark is KDE's archive manager. An archive is one file that holds many files, such as a `.zip` or a
`.tar.gz`, and Ark is the graphical program you use to open one, browse it, extract from it or
create a new one. It handles each format through a plugin:

- one built on [libarchive](#port-libarchive) for tar and its compressed forms;
- one built on [libzip](#port-libzip) for zip;
- plugins that drive command-line tools for the rest.

The `7z`, `zip` and `unzip` programs those plugins run are in `depends`, the recipe's list of
packages this one needs ([7zip](#port-7zip), [zip](#port-zip), [unzip](#port-unzip)). `unrar` and
`rar`, `lsar` and `unar`, and `arj` are not ports, so the RAR, unarchiver and ARJ plugins find
nothing to run. RAR archives are read by the read-only libarchive plugin instead (see Notes).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips the message catalogues, the files that hold a program's
  text translated into other languages. With this set, `ki18n_install(po)` returns at once, so
  none of the catalogues in `po/` is compiled or installed. kpkg removes every non-English
  catalogue from the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so the flag only saves build time. The translated handbooks under `po/<lang>/docs/` are still
  built by `kdoctools_install(po)`, and kpkg removes those too.
- `-D BUILD_DOC=ON` — Builds Ark's handbook with [kdoctools](#port-kdoctools), which makes
  kdoctools a required package. Upstream, the Ark project itself, has this on by default. The
  recipe names it so that the handbook cannot drop out.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_LibZip=ON` — Makes libzip required. Ark looks for LibZip as an
  optional package and builds the libzip plugin only when it is found. With this flag a missing
  libzip stops the configure step, instead of leaving zip to the command-line plugin
  alone (see
  [a graphical application](../../../../docs/kdos/05-developer/writing-ports.md#a-graphical-application)).

## Notes

The port carries two patches.

`app-id.patch` sets `StartupWMClass` in Ark's desktop entry to `org.kde.ark`, its desktop id. A
desktop entry is the `.desktop` file that describes a program to the desktop. Plasma's task
manager matches a window to its desktop entry in two ways. One is the Wayland app id, which
KAboutData sets to the desktop file name, `org.kde.ark`. The other is `StartupWMClass`. Upstream's
`StartupWMClass=ark` names neither, so the two lookups disagree.

`rar-libarchive.patch` adds `application/vnd.rar` to the types of the read-only libarchive
plugin. Upstream lists RAR only for the `unrar` and `unarchiver` plugins, and a plugin is used only
when its programs are found. Without the patch Ark would claim RAR, fail with "No suitable plugin
found" and leave `ark --batch` waiting with nothing to extract. libarchive reads RAR 4 and RAR 5
itself. With the patch Ark opens, browses and extracts RAR, read-only, and an encrypted RAR is not
opened. The unrar plugin's higher priority keeps it first wherever `unrar` is installed.

Neither patch is merged upstream in Ark.
