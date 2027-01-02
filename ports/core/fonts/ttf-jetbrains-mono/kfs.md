## About

JetBrains Mono is the desktop's monospace face: Konsole, Kate and the clocks use it. The `NL` family is
the same without ligatures. Upstream's build tools are not ported, so the faces are installed as
published.

## Notes

- Do not install the variable fonts of the archive as well: fontconfig would see the family twice, and
  its order would decide which file a program gets.
- The rule that makes it the first `monospace` face is in the image,
  `/etc/fonts/conf.d/45-kdos-mono.conf`, not here.
- kpkg does not unpack a `.zip`; `build.sh` does.
