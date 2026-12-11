## About

pyatspi is the Python API to AT-SPI2, the interface through which desktop applications describe
their user interface to assistive tools such as screen readers. Assistive tools and test drivers
are written against it. It gives them the accessibility tree of every running application, the
states and actions of what is in that tree, and a way to synthesise keyboard input and events.

It is a thin layer over the Atspi library of [at-spi2-core](#port-at-spi2-core). It reaches that
library through its introspection data with [python3-gobject](#port-python3-gobject).
[selenium-webdriver-at-spi](#port-selenium-webdriver-at-spi) is written on it.

## Flags

- `-Denable_tests=false` — Build no tests. They need the dbus-python module and a running test
  registry, and this port's `depends` names neither. The value is upstream's default.

## Notes

The configure step looks up `pygobject-3.0.pc`, a pkg-config file, which tells a build where a
library is installed. [python3-gobject](#port-python3-gobject) installs it. Python's `gi` module
alone does not satisfy the lookup.
