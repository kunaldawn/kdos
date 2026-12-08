## About

Rocs is KDE Education's graph theory IDE, a program for teaching and experimenting with graph
algorithms. A graph here is the mathematical kind: a set of points, called nodes, joined by
lines, called edges. Rocs provides:

- a visual editor for graphs with typed nodes and edges;
- generators for common graph families;
- a JavaScript engine in which an algorithm runs over the graph on screen.

Rocs saves a graph in its own `.graph2` format, and it imports and exports DOT, GML, TGF and
TikZ. A project is a `.rocs` file that bundles the graphs and scripts.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Stops the configure step with an error if
  [kdoctools](#port-kdoctools), the tool that builds KDE handbooks, is missing. Upstream looks for
  it as an optional package, and without it leaves the handbook out.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

**The project file type.** A MIME type is the name a desktop uses for a kind of file, and the
desktop chooses the program that opens a file by it. The desktop entry of Rocs, the file that
describes the program to the application menu, claims `application/x-rocs`. No MIME package
defines that type, so a project would never be offered to Rocs. `build.sh` therefore installs
`kdos-rocs.xml`, which defines the type for `*.rocs` as a subclass of
`application/x-compressed-tar`: a project is a gzip-compressed tar archive, written with `KTar`.
`kpkg` rebuilds the MIME database on install (see
[Shared indexes](../../../../docs/kdos/05-developer/writing-ports.md#shared-indexes)).

**Boost.** [boost](#port-boost) is used for headers only, and nothing of it is linked. Rocs uses
Boost.Graph for the generators and layouts, Boost.Spirit for the DOT and GML parsers, and
Boost.Random.

**The script engine.** Scripts run in Qt's `QJSEngine`, from
[qt6-qtdeclarative](#port-qt6-qtdeclarative), which also gives the editor its Quick Widgets view.

**A dependency CMake does not check.** The graph scene, `Scene.qml`, drives its editing modes
with `QtQml.StateMachine`, a QML module of [qt6-qtscxml](#port-qt6-qtscxml). CMake does not check
for it, and without it the editor opens no graph. The port is therefore in `depends`, for run
time.

**The window's name.** `KAboutData` gives the window the app_id `org.kde.rocs`, the name of
upstream's entry.
