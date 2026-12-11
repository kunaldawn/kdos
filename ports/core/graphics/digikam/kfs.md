## About

digiKam is KDE's photo library. It organises a photo collection with albums, tags and ratings,
detects and recognises faces, imports from cameras and scanners, develops RAW files and includes
a full image editor. The same build produces showFoto, the editor on its own for single files.
Both are built against Qt 6 and KDE Frameworks 6, and the collection lives in SQLite.

## Flags

- `-D CMAKE_C_STANDARD=99` — Names the C standard. KDE's compiler settings compile C as strict
  ISO C99 unless a standard is named. The panorama tool's flex and bison parser calls `fileno` and
  `strdup`, which strict ISO mode does not declare.
- `-D CMAKE_C_EXTENSIONS=ON` — Together with the line above, this makes the C standard GNU C99
  (`-std=gnu99`), which declares both functions.
- `-D ENABLE_GUI_TRANSLATIONS=OFF` — Build no translation catalogues. `KF_SKIP_PO_PROCESSING=ON`
  does the same for the parts that go through KDE's own catalogue rules. The program shows its
  English source strings.
- `-D ENABLE_MARIADBSUPPORT=OFF` — No MariaDB database back end. It needs Qt's MySQL driver,
  which [qt6-qtbase](#port-qt6-qtbase) is built without (`-DFEATURE_sql_mysql=OFF`), so the
  collection is SQLite.
- `-D ENABLE_INTERNALMARIADB=OFF` — No bundled MariaDB server. It needs a `mysqld`, and no port
  provides one.
- `-D ENABLE_KFILEMETADATASUPPORT=OFF` — No link to KFileMetaData for Plasma's file indexer. This
  is upstream's default.
- `-D ENABLE_AKONADICONTACTSUPPORT=OFF` — No address-book lookups through Akonadi, which is not in
  `depends`. This is upstream's default.
- `-D ENABLE_GEOLOCATION=ON` — The map view and the geolocation editor, through the bundled map
  engine. Its world maps are in the source tarball and draw offline. OpenStreetMap tiles need the
  network.
- `-D ENABLE_MEDIAPLAYER=ON` — The video player in the preview, through Qt Multimedia over
  [ffmpeg](#port-ffmpeg).
- `-D ENABLE_SHOWFOTO=ON` — Build showFoto beside digiKam. This and the remaining `ENABLE_`
  switches are upstream's defaults, written out. `ENABLE_DBUS` and `ENABLE_KIO` are on.
  `ENABLE_APPSTYLES`, `ENABLE_DIGIKAM_MODELTEST`, `ENABLE_UBSAN` and `ENABLE_NLSEARCH_LLAMACPP`
  are off; the last is the natural-language search through llama.cpp, which is not in
  `depends`.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Jasper=ON` — Every library behind an optional feature is an optional
  find in digiKam's CMake: when the library is missing the configure step carries on, and the
  result is a digiKam without that tool. Each `CMAKE_REQUIRE_FIND_PACKAGE_<name>=ON` turns that
  find into an error instead, so the package always has the full feature set. The names are
  Jasper for JPEG 2000, X11 for the monitor colour profile under Xwayland, KIO, IconThemes,
  Notifications, NotifyConfig and Sonnet for desktop integration and spell-checking, ThreadWeaver
  and FLEX/BISON for the panorama tool, CalendarCore for the calendar tool, Qt Multimedia for the
  video player, LensFun for lens correction, Gphoto2 for camera import, Eigen3 for the refocus
  tool, ImageMagick for extra codecs, GLIB2 for the content-aware resizer, Libheif and X265 for
  HEIF, Libjxl for JPEG XL, LibXml2 and LibXslt for the HTML gallery, and KSaneWidgets6 for
  scanner import. Each of those libraries is in `depends`.

## Notes

The face engine needs model files, the trained data it detects and recognises faces with. It
looks for them under `digikam/facesengine` in the XDG data directories before it offers to
download them. The three later sources in the recipe are those files, and `build.sh` installs
them into `/usr/share/digikam/facesengine`, so face detection and recognition work on first start
with no network. Their names and sizes must be the ones `core/data/dnnmodels/dnnmodels.conf`
lists: a file that differs counts as missing.

A desktop entry is the file that lists a program in the application menu. `build.sh` writes both
desktop entries over upstream's, with `StartupWMClass` set to the Wayland app ids KAboutData
gives the programs, `org.kde.digikam` and `org.kde.showfoto`. showFoto's entry carries no
`MimeType`, the key that claims file types for a program. The image types already have a
handler, and a second claim would make the default whichever entry sorts first.
