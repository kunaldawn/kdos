## About
libcap handles [capabilities]{.idx}, the pieces root's power is split into, and has the tools `setcap`,
`getcap` and `capsh`. [coreutils](#port-coreutils), [bubblewrap](#port-bubblewrap),
[crun](#port-crun) and [basu](#port-basu) link it.

## Flags
- `GOLANG=no`, `PAM_CAP=no` — Otherwise a rebuild finds go and PAM, which are built later, and the package
  changes.
- `USE_GPERF=yes` — Always uses [gperf](#port-gperf), and not only when it is installed.
- `RAISE_SETFCAP=no` — With `yes`, a user who holds `cap_setfcap` could give any file any capability.
- `lib=lib` — Left unset, the makefiles guess the directory from `ldd`.
- `prefix=/usr` — Left unset, the tools go in `/sbin` and the libraries in `/lib`.

## Notes
A package cannot carry a file capability, because kpkg writes its archive without extended
attributes. KDOS uses setuid bits instead; see
[setuid binaries](../../../../docs/kdos/03-architecture/security-model.md#setuid-binaries).
