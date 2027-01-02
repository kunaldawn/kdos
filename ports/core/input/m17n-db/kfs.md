## About

Input methods for the Indic scripts, Sinhala, Thai, Arabic and many more. [m17n-lib](#port-m17n-lib)
runs them, and [fcitx5-m17n](#port-fcitx5-m17n) offers them.

## Flags

- `--with-charmaps` — The build needs glibc's character set tables, which musl does not have. The
  second source is glibc's release; nothing of it is compiled.

## Notes

A new `_glibc` can change these tables, so treat it as a new version of this port.
