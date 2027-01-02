## About
Umbrello draws UML diagrams, which describe how software is built and how it behaves. It reads classes
from C++, Java, Python and other sources, and writes code from a diagram.

## Flags
- `-D BUILD_PHP_IMPORT=OFF` — The importer wants Qt 5 and stops configure.
- `-D BUILD_APIDOC=OFF` — With `BUILD_QCH=OFF`, no reference of its internals; both are on when doxygen is found.

## Notes
Automatic layout runs `dot` from [graphviz](#port-graphviz).
