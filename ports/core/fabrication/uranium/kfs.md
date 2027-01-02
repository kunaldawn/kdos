## About

Uranium is the Python framework that [cura](#port-cura) is built on. It has no program of its own.

## Notes

- **Move it with Cura and [curaengine](#port-curaengine).** The three have one version, and `series`
  holds them on 5.13.
- **The layout is by hand,** because upstream installs through Conan. Uranium looks for its plugins
  and resources from the directory of the launcher.
- **`UpdateChecker` is left out.** It asks ultimaker.com for releases at each start.
- **Vendored modules.** `pypackages` and the `pip3 install` line must name the same four. The
  `rmdir` of `/usr/bin` fails the build if one of them installs a program.
