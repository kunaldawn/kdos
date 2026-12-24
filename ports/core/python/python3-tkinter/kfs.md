## About
This port is Python's binding to Tk, the toolkit a Python program uses to open windows with
buttons, menus and drawings. It holds:

- the `_tkinter` extension module, the compiled part, and the `tkinter` package that programs
  import;
- the parts of the standard library that need them: `turtle`, its demonstrations in `turtledemo`,
  and IDLE, Python's own editor and shell, as `idlelib` and the `idle3` command.

Tk draws through X11, so these windows open under Xwayland.

The [python3](#port-python3) port is built in `30_foundation`, before [tk](#port-tk) exists, and
deletes all of this from its own package. This port configures the same CPython tarball once Tk is
installed. It builds only `Modules/_tkinter` and the `idle` launcher, then copies the pure-Python
parts from the source's `Lib`. Both recipes carry `group = python3`, so the version checker offers
them as one bump.

## Notes
`idle3.14` is made by CPython's own make rule from `Tools/scripts/idle3`. The rule writes
`/usr/bin/python3.14` into its `#!` line, the first line of a script, which names the interpreter
that runs it. `idle3` is a link to `idle3.14`, as `make install` would make.

`idlelib/idle_test`, IDLE's test suite, is not installed. That matches the python3 port, whose
`--disable-test-modules` leaves out every other test package.
