## About

Noto Sans is the system's default proportional face and Plasma's interface font. Noto Sans Mono draws
what [ttf-jetbrains-mono](#port-ttf-jetbrains-mono) lacks.

## Notes

- Upstream releases the two apart, so Noto Sans Mono has its own version in `_mono`.
- kpkg does not unpack a `.zip`; `build.sh` does, each into its own directory.
- `56-noto-preferred.conf` must sort before the `57-dejavu-*.conf` files, or DejaVu is the default.
