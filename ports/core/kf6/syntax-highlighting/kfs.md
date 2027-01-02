## About

KSyntaxHighlighting colours source code by its language, with more than 400 languages built in.
[kate](#port-kate), [ktexteditor](#port-ktexteditor), [kio-extras](#port-kio-extras) and
[labplot](#port-labplot) use it, and `ksyntaxhighlighter6` does it from a shell.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_Python=ON` — A script makes the Jinja definitions. Without Python
  they drop out in silence.
- `-D CMAKE_DISABLE_FIND_PACKAGE_XercesC=ON` — Only checks the definitions during the build, and
  would be found without being in `depends`.
