## About

[fcitx5](#port-fcitx5) for GTK programs. Under Xwayland it is their only input method.

## Flags

- `-D ENABLE_GTK2_IM_MODULE=OFF` — GTK 2 is not a port.
- `-D FCITX5_GTK_VERSION=$version` — Upstream leaves the `Version:` of `Fcitx5GClient.pc` empty, and
  the lint refuses that.

## Notes

GTK 3 loads the module only when `immodules.cache` lists it. `build.sh` writes that file, and fails
when `fcitx5` is not in it. This package owns it; another port with a GTK 3 module must write the
list for both.
