## About

The Rime engine under [fcitx5-rime](#port-fcitx5-rime). Its schemas are
[rime-data](#port-rime-data).

## Flags

- `-D CMAKE_PROJECT_rime_INCLUDE` — Define the [spdlog](#port-spdlog) port's target first. The
  tarball's own copy is an empty directory. The `readelf` line checks the result.
- `-D BUILD_DATA=OFF` — Leave out upstream's minimal schemas.

## Notes

[xorgproto](#port-xorgproto) is a build dependency, for the key names in `X11/keysym.h`. Nothing of
X is linked.
