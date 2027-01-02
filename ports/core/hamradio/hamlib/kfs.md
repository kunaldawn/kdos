## About
Hamlib lets programs such as [wsjtx](#port-wsjtx), [fldigi](#port-fldigi) and [gpredict](#port-gpredict)
control hundreds of models of radio, antenna rotator and amplifier. `rigctl` does it from a terminal.

## Flags
- `-include sys/types.h` — The Harris driver uses `mode_t` and includes nothing that defines it.
- `ac_cv_func_select=yes` — That header breaks configure's test for `select()`; the `grep` checks the answer.
- `--with-xml-support` — `rigmem` can save a radio's memories; it is off by default.
- `--without-indi` — No [libindi](#port-libindi) rotator, which configure takes when it finds it.
- `--without-cxx-binding` — No bindings for other languages.
