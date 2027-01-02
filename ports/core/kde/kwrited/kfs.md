## About

kwrited shows the messages of `write` and `wall` as desktop notifications. On KDOS it runs and
receives none.

## Flags

- `-D BUILD_AS_EXECUTABLE=ON` — build a program, not a [kded](#port-kded) module, which needs a
  [kpty](#port-kpty) with utempter.

## Notes

`build.sh` clears the setuid bit upstream sets. kwrited would need it to write its login record, but
kpty writes that with `pututxline()`, which does nothing on musl.

To make messages arrive, kpty has to write through [utmps](#port-utmps). kwrited then needs its setuid
bit back, or a setgid bit for the daemon's group, and a line in
[Setuid binaries](../../../../docs/kdos/03-architecture/security-model.md#setuid-binaries).
