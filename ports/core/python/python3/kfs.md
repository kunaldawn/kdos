## About

Python 3, with the shared `libpython`. [meson](#port-meson) and every `python3-*` port need it, so
it is in `30_foundation`. The Tk parts are [python3-tkinter](#port-python3-tkinter).

## Flags

- `--with-ensurepip=no`, `--with-wheel-pkg-dir=/usr/share/python-wheels` — `venv` takes pip from the
  wheel of [python3-pip](#port-python3-pip).
- `--enable-optimizations`, `--with-lto` — Build with a profile, which makes each build differ.
- `--enable-loadable-sqlite-extensions` — Keep `enable_load_extension()`.
- `ac_cv_header_bluetooth_bluetooth_h=no`, `ac_cv_lib_intl_textdomain=no`,
  `py_cv_module__tkinter=n/a` — A rebuild would find these and link undeclared libraries.
- `OPT="-O3 -Wall"`, `ac_cv_prog_cc_g=no` — Leave out `-g`.
- `CFLAGS_ALIASING=-fno-strict-aliasing` — configure drops it when `OPT` is given, and `dtoa.c` is
  then wrong.
- `CPPFLAGS` — Without these guards `_ssl` names functions that [openssl](#port-openssl) lacks, and
  does not import.

## Notes

- **Stay on 3.14** (`series`). 3.15 removes functions that [python3-pyqt5](#port-python3-pyqt5)
  calls, and its profile run fails in the chroot, which has no terminals.
- **mpdecimal.** A missing one gives only a warning and the bundled copy, so keep it in `depends`.
- **`find_library()`.** The patch makes it work without a compiler. Test modules that use it, such
  as pyusb, on the image.
- **Not reproducible.** A rebuild gives every dependent port a new store key; see
  [Known gaps](../../../../docs/kdos/06-reference/known-gaps.md#python3-differs-between-two-builds-of-the-same-tree).
- **Move python3-tkinter with it.** Both have `group = python3`.
