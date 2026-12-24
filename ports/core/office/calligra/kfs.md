## About

Calligra is KDE's office suite. It has four applications: Words for text documents, Sheets for
spreadsheets, Stage for presentations and Karbon for vector drawing. All four work on
OpenDocument files. A launcher window, the plain `Calligra` menu entry, starts any of the four.

One source tree builds all of this:

- the four applications;
- the shared office libraries under them;
- import and export filters for Microsoft Office, WordPerfect, Works, Visio, Keynote, RTF, PDF
  and others;
- thumbnailers, which draw the small previews of files;
- Okular generators, the plugins through which Okular shows OpenDocument and Office files.

[libreoffice](#port-libreoffice) is the office suite the desktop opens by default; Calligra is
installed beside it.

## Flags

- `-D RELEASE_BUILD=ON` — Build the release configuration. Unset, upstream builds as a development
  tree: the products it marks unmaintained are compiled, among them the Braindump note-mapping
  application, and the text shape gains a document inspector, a debugging aid. With the flag set
  those are left out, and the products marked staging, such as the 3D shape, stay.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6OpenGL=ON` — With
  `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6Sql=ON` and
  `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6WebEngineWidgets=ON`: make three of the four Qt modules
  upstream looks for quietly into requirements, so that configure stops when one is missing.
  OpenGL draws Stage's slide transitions and the Qt Quick document view, Sql gives Sheets its
  database connection, and WebEngine is the web shape that embeds a page in a document; each
  feature is dropped without its module. The fourth module, Quick Widgets, serves only the Gemini
  shell, which is not built (see Notes).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Imath=ON` — Make [imath](#port-imath) a requirement, for the
  half-float colour channels of the pigment colour library. Every switch from here to
  `CMAKE_REQUIRE_FIND_PACKAGE_Iconv` does the same job: it turns one of upstream's optional
  searches into a requirement. Left optional, each search would drop its feature with a line in
  the summary.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_GSL=ON` — Require [gsl](#port-gsl), for the Sheets solver.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Phonon4Qt6=ON` — Require [phonon](#port-phonon), for Stage's
  sound event actions and the video shape. Playback runs through
  [phonon-backend-vlc](#port-phonon-backend-vlc), which is in `depends` for run time.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KChart6=ON` — Require KChart from [kdiagram](#port-kdiagram), for
  the chart shape.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Eigen3=ON` — Require [eigen](#port-eigen). Without it the whole
  of Sheets is dropped.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qca-qt6=ON` — Require [qca](#port-qca), for opening encrypted
  OpenDocument files and encrypted Excel workbooks.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_LCMS2=ON` — Require [lcms2](#port-lcms2), for colour management.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Fontconfig=ON` — With
  `-D CMAKE_REQUIRE_FIND_PACKAGE_Freetype=ON`: require [fontconfig](#port-fontconfig) and
  [freetype2](#port-freetype2), which together give exact font sizes in layout. Both must be
  found or neither is used.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_SharedMimeInfo=ON` — Require
  [shared-mime-info](#port-shared-mime-info), through which the filters tell SVM and the OOXML
  formats apart.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Okular6=ON` — Require [okular](#port-okular), against which the
  Okular generators for ODT, ODP, DOC, DOCX, PPT, PPTX, RTF and WordPerfect files are built.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_LibRevenge=ON` — With
  `-D CMAKE_REQUIRE_FIND_PACKAGE_LibRevengeStream=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_LibOdfGen=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_LibWpd=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_LibWpg=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_LibWps=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_LibVisio=ON` and
  `-D CMAKE_REQUIRE_FIND_PACKAGE_LibEtonyek=ON`: require the Document Liberation libraries behind
  the legacy import filters. They are [librevenge](#port-librevenge),
  [libodfgen](#port-libodfgen), [libwpd](#port-libwpd), [libwpg](#port-libwpg),
  [libwps](#port-libwps), [libvisio](#port-libvisio) and [libetonyek](#port-libetonyek). Each
  filter is dropped when any library it names is missing: WordPerfect to ODT, Works to ODT, WPG to
  SVG and ODG, Visio to ODG and Keynote to ODP.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Poppler=ON` — With
  `-D CMAKE_REQUIRE_FIND_PACKAGE_PopplerXPDFHeaders=ON`: require [poppler](#port-poppler)'s Qt 6
  interface and its XPDF headers, for Karbon's PDF import. The XPDF headers are Poppler's unstable
  internal API, which the poppler port installs with `ENABLE_UNSTABLE_API_ABI_HEADERS`.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Iconv=ON` — Require iconv, the routines that convert text between
  character encodings, for the Word `.doc` filter's text conversion. musl, the C library KDOS is
  built on, provides iconv itself, and CMake's `FindIconv` recognises that.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Cauchy=ON` — Never look for Cauchy's M2MML, the Matlab and Octave
  to MathML compiler behind one formula tool. It is not a port. With the search refused, a stray
  copy in the build root cannot be picked up.
- `-D CMAKE_DISABLE_FIND_PACKAGE_OOoSDK=ON` — Never look for the OpenOffice SDK, which only the
  `slidecompare` developer tool uses. It is not a port either.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skip building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

Building against Okular makes [okular](#port-okular) a build dependency of this port. Okular is
therefore listed in `43_toolkits` rather than `44_apps`, as any application another port builds
against is.

Gemini, the touch shell over Words and Stage, is not built, for two reasons. Upstream's top-level
`CMakeLists.txt` carries its `add_subdirectory(gemini)` commented out, and `RELEASE_BUILD` turns
its product off as well. Quick Widgets and libgit2, which only Gemini and its Git plugin use, are
therefore neither required nor in `depends`; whether the configure finds them changes nothing
that is built.

`build.sh` deletes `calligra.desktop`, a hidden entry whose only command is
`khelpcenter help:/calligra`. Calligra is on the installation medium and
[khelpcenter](#port-khelpcenter) is not, so the entry would name a program the medium does not
have. The handbook stays installed and `help:/calligra` still opens it. Sheets and Stage
keep their own handbook entries, through the `X-DocPath` key of their desktop files.

[kirigami](#port-kirigami) and [kirigami-addons](#port-kirigami-addons) are in `depends` for run
time: the launcher, `calligralauncher`, imports their QML modules.

The EPS import filter is built, and it runs `pstoedit` at run time. Upstream's search for
`pstoedit` is optional and only reports it as a `TYPE RUNTIME` package, so configure does not stop
without it. pstoedit is not a port, so importing an EPS file fails with a missing program.

Vc stays off. Upstream builds it only with `BUILD_VC`, which this recipe never sets, and its SIMD
kernels would be compiled per CPU level.

The PDF import filter follows Poppler's internal API, which changes without notice between
releases. A Poppler bump can break this port's build while every other Poppler consumer still
builds.

The source tarball, about 58 MB, is the largest of the KDE Gear sources in the tree; expect its
build to take correspondingly long.
