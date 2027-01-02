## About
Massif Visualizer draws how much memory a program used, from the files that
[valgrind](#port-valgrind)'s Massif tool writes, and shows what held the memory at each snapshot.

## Flags
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KGraphViewerPart=ON` — Without [kgraphviewer](#port-kgraphviewer) the call
  graph tab is dropped. It is why kgraphviewer is built in `43_toolkits`.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_SharedMimeInfo=ON` — Without `update-mime-database` the file type is not
  installed, and a file manager cannot open a profile here.
