## About
KDE's graph theory IDE: an editor for graphs and a JavaScript engine that runs algorithms on them.

## Notes
- The graph scene imports `QtQml.StateMachine` from [qt6-qtscxml](#port-qt6-qtscxml). CMake does not
  check for it, and without it the editor opens no graph.
- `build.sh` installs `kdos-rocs.xml`, because no other package defines `application/x-rocs`. Without
  it a project does not open from the file manager.
- [boost](#port-boost) is used for its headers only.
