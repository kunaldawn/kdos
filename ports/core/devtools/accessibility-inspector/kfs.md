## About

Accessibility Inspector shows what a running program tells assistive tools, such as the screen
reader Orca, about its windows. You use it to check a program's accessibility.

Programs describe themselves through AT-SPI, the accessibility interface of the Linux desktop.
Each program publishes a tree of objects, one for each button, label, list and so on. The
inspector browses that tree for every running program. For each object it shows the role, name,
description, states and actions, and the events the object emits.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`. kpkg, the
  KDOS package tool, keeps packages English-only and would remove them from the package anyway
  (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Wno-dev` — Silences the warnings that CMake, the build system, prints for the project's own
  developers.

## Notes

The inspector reads the accessibility tree through a helper library,
[libqaccessibilityclient](#port-libqaccessibilityclient). Its CMake configuration looks for that
library as `QAccessibilityClient6` 0.6.0 or later.

That library talks to the accessibility bus, the message channel that
[at-spi2-core](#port-at-spi2-core) runs. The inspector therefore shows nothing until that bus is
up and a program has registered on it.

The program installs a private shared library, `libaccessibilityinspector`, with the window it
draws.
