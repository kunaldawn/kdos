## About

kmbox is a library that reads and writes mbox mail folders. mbox is a storage format that keeps
all the messages of one folder in a single file. The library belongs to KDE PIM, KDE's family of
mail, calendar and contact programs, and is built on [kmime](#port-kmime).

In KDOS, [mimetreeparser](#port-mimetreeparser), [messagelib](#port-messagelib)'s message viewer,
the Akonadi mbox resource in [kdepim-runtime](#port-kdepim-runtime) and
[merkuro](#port-merkuro)'s mail view use it.

## Flags

- `-D USE_UNITY_CMAKE_SUPPORT=OFF` — Compiles each source file on its own instead of in CMake
  unity batches, where several source files are joined and compiled as one. This is upstream's
  default, which `build.sh` names explicitly.

## Notes

The tarball has no translations, so `build.sh` passes no translation switch.
