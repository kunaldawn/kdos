## About
WSJT-X makes contacts by amateur radio on very weak signals, in FT8, FT4, WSPR, Q65 and other modes. It
controls the radio through [hamlib](#port-hamlib). It is a Qt 5 program with decoders in Fortran.

## Flags
- `FFLAGS="$FFLAGS -ftrampoline-impl=heap"` — Otherwise `jt9` needs an executable stack, which the package lint
  refuses.
- `-DCMAKE_CXX_FLAGS_RELEASE="-O3 -DNDEBUG -Wno-error"` — Upstream adds `-Werror` after the exported flags, so the
  answer must come later still.
- `-DWSJT_BUILD_UTILS=OFF` — No simulators, which take generic names in `/usr/bin`.

## Notes
- **Pages without programs.** The manual pages of those simulators are made anyway, and a loop deletes
  them.
- **`rigctl-wsjtx` and its companions** are links to hamlib's programs, in place of copies.
- **The HTML guide stays.** It is exempt from the
  [manual prune](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy), because the Help
  menu opens it.
