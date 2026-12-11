## About

kde-dev-utils holds small tools for developers of Qt and KDE programs:

- KUIViewer opens a Qt Designer `.ui` file, which describes a window's layout, and shows the form
  it describes, live, without compiling it.
- Its KParts component, a viewer that other KDE programs can embed, shows the same view inside
  those programs.
- A thumbnail plugin gives `.ui` files a preview of their form in Dolphin.
- `kpartloader` loads any installed KParts component by name in a bare window, for testing a
  part.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations in `po/`. kpkg's
  English-only rule would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Wno-dev` — Turns off the warnings CMake prints for the project's own developers.

## Notes

The viewer, its part and the thumbnailer load forms through two libraries, `Qt6::UiTools` and
`Qt6::Designer`, from [qt6-qttools](#port-qt6-qttools). That port's recipe builds Designer, so
Designer's custom-widget plugins load too.
