## About

KService is the KDE library that finds installed applications and plugins for other KDE programs.
An application announces itself with a desktop entry, a small `.desktop` text file that gives its
name, its icon and the command that starts it. KService reads the `.desktop` files under
`/usr/share/applications` into a binary cache, called the system configuration cache (sycoca).
From that cache it answers which application opens a MIME type, the standard name for a kind of
file. The program `kbuildsycoca6` builds the cache.

[kio](#port-kio) and [kparts](#port-kparts) are built on it.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Build none of the gettext catalogues under `po/`. A catalogue
  holds the program's messages translated into one language, and `ki18n_install()` would compile
  each one into a `.mo` file. KDOS passes the switch because the strings in the source are
  English, and the package-wide English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language. The switch does not reach
  `kdoctools_install()`, which still builds the translated manual pages of `kbuildsycoca6`; the
  same rule removes them from the package.

## Notes

[kdoctools](#port-kdoctools) is in `depends` so that `kbuildsycoca6` gets its manual page. The
build generates that page from DocBook, an XML format for documentation, when it finds KDocTools.
Upstream treats KDocTools as optional.
