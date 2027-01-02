## About
KDE's pronunciation trainer: you hear a native speaker, record yourself and compare. The package
carries KDE's French, Greek, Bengali and Polish basic courses.

## Notes
- The four courses are the only ones a user gets, because KNewStuff downloads are off on KDOS. Each
  has its own `source =` line.
- `system-courses.patch` makes the trainer read `/usr/share/artikulate/courses`. Without it, the
  packaged courses are never found.
- The interface imports the formcard module of [kirigami-addons](#port-kirigami-addons), and CMake
  does not check for it.
