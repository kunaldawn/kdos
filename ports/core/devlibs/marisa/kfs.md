## About

MARISA is a compressed, read-only string dictionary. [librime](#port-librime) keeps the compiled
form of each Rime dictionary in one. The port also installs its tools, such as `marisa-build`.

## Flags

- `-D ENABLE_NATIVE_CODE=OFF` — No `-march=native`, so the library runs on any x86-64.

## Notes

Upstream installs its targets for the `Release` configuration only. Any other build type installs
the headers and no library.
