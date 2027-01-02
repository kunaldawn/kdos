## About

[debugpy]{.idx} is Microsoft's debugger for Python, which an editor drives over a socket.
[spyder](#port-spyder) and [python3-ipykernel](#port-python3-ipykernel) debug through it.

## Flags

- `--force-cython` — Makes the C files again from the Cython sources, with the
  [python3-cython](#port-python3-cython) port.
- `REQUIRE_CYTHON_BUILD=1` — Stops the build when the fast tracer does not compile. Upstream warns
  and ships the slow one.
- `-nostartfiles` — From upstream's own `compile_linux.sh`, which builds the attach library.

## Patches

- `cython-redeclared.patch` — Removes six second declarations of one variable, which the Cython port refuses.

## Notes

`debugpy --pid` loads `attach_linux_amd64.so` into a running interpreter. The source has no Linux
build of it, so `build.sh` compiles it before pip packs the tree.

Keep the three checks at the end: each part they name can go missing without an error.
