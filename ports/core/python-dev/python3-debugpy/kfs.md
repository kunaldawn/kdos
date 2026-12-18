## About
[debugpy]{.idx} is Microsoft's debugger for Python. It implements the Debug Adapter Protocol, so
an editor drives the debugger over a socket, a connection between two programs.
[spyder](#port-spyder) and [python3-ipykernel](#port-python3-ipykernel) debug through it.

debugpy carries a copy of pydevd, the debugger core, under `debugpy/_vendored/pydevd`. pydevd
has C accelerators for its tracing, written in Cython, a language that is translated to C and
then compiled.

## Flags
- `--force-cython` — Passed to pydevd's `setup_pydevd_cython.py`. It generates the C files again
  from the `.pyx` sources, the Cython code, with the [python3-cython](#port-python3-cython) port,
  rather than compiling the C files the source distribution ships. The command builds the
  extensions in place in the pydevd tree.
- `REQUIRE_CYTHON_BUILD=1` — An environment variable that `setup.py` reads. `setup.py` runs the
  same compile again. By default it carries on with only a warning when the compile fails, which
  leaves debugpy with the slower pure-Python tracer. Set to `1`, a failure stops the build.
- `-nostartfiles` — Used in the hand-written link of `attach_linux_amd64.so`. It links the
  library without the C runtime's start files, the object files a linker normally adds to hold
  start-up code. The command is the one in upstream's
  `pydevd_attach_to_process/linux_and_mac/compile_linux.sh`, with the tree's `CXXFLAGS` and
  `LDFLAGS` in place of that script's own flags.

## Patches
- `cython-redeclared.patch` — In `_pydevd_sys_monitoring/_pydevd_sys_monitoring_cython.pyx`, removes the `: FuncCodeInfo` annotation from six assignments to `func_code_info`. Each of those functions has already declared that variable with `cdef FuncCodeInfo func_code_info`, and the Cython port rejects a second declaration of the same name. Without the patch the accelerator does not compile and, with `REQUIRE_CYTHON_BUILD=1`, the build stops.

## Notes
The attach library is what `debugpy --pid <pid>` injects into a running interpreter to attach to
it. The source distribution carries its source, `attach.cpp`, but no Linux build of it. So
`build.sh` compiles it before pip runs, and `setup.py` packs it with the rest of the pydevd tree.

The three checks at the end of `build.sh` stop the build if the package lacks any of these:

- the `debugpy` command;
- the compiled `pydevd_cython` module;
- the attach library.

Without the checks, a quiet fallback could leave any of them out.
