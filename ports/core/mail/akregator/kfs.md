## About
Akregator is KDE's feed reader for RSS and Atom. It runs alone or as a page of
[kontact](#port-kontact), and keeps its articles in its own files, not in Akonadi.

## Flags
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6TextEditTextToSpeech=ON` — without it, reading an article aloud drops
  out with only a warning.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KPim6PimCommonActivities=ON` — with the `PlasmaActivities` switch, keeps
  feeds tied to Plasma activities. CMake looks for the second package only when it has found the first.
