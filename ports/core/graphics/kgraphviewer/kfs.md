## About

KGraphViewer displays Graphviz DOT files, which are text files that describe a graph of nodes and
the lines between them. It lays a graph out with [graphviz](#port-graphviz)'s engines and draws
it with zoom, a bird's-eye view and a choice of layout command. It reloads the graph when the file
changes, and it prints it.

The drawing is a KPart, KDE's kind of component that one program can embed in another. It is
installed with its CMake package (`KGraphViewerPart`), so another program can embed it.
[massif-visualizer](#port-massif-visualizer) builds against it, which places this port with the
libraries in `43_toolkits`.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Requires [kdoctools](#port-kdoctools), which
  builds the handbook. Upstream, the KGraphViewer project itself, looks for it as optional. Made
  required, a missing one stops the configure, the step that checks what is installed before
  anything is compiled, instead of leaving the handbook out.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, which the
  package-wide English-only rule would remove anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Patches

`app-id.patch` changes `StartupWMClass=kgraphviewer` to `StartupWMClass=org.kde.kgraphviewer` in
upstream's desktop entry, the `.desktop` file that puts the application in the menu. KGraphViewer
takes its Wayland app_id, the name its windows report to the desktop, from KAboutData. KAboutData
derives `org.kde.kgraphviewer`, the desktop file name. Upstream's shorter class matches no window
the program opens.

## Notes

Graphviz is `REQUIRED` at 2.30 or later through upstream's `FindGraphviz`, over pkg-config's
`libgvc`, `libcgraph` and `libcdt`. The `dot` program, which upstream reports as a `TYPE RUNTIME`
package, comes from the same port. [boost](#port-boost) is used for its headers.

Upstream's `BUILD_GRAPHEDITOR` stays at its default, off. The editor, `kgrapheditor`, is marked
unfinished, so neither the program nor its desktop entry is installed.
