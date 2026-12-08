## About
MarkupSafe helps a Python program put text into an HTML or XML page safely. It provides
`Markup`, a string type that marks text as safe for HTML and XML, and the `escape` function that
turns any other string into one. Template engines use it to escape whatever a template inserts
unless it is already marked safe.

In KDOS it is the escaping layer of [python3-jinja2](#port-python3-jinja2) and
[python3-mako](#port-python3-mako), and of [python3-werkzeug](#port-python3-werkzeug) and
[python3-flask](#port-python3-flask). The fast path of its escaping is a C extension, a Python
module written in C and compiled. It is called `markupsafe._speedups`, and this port requires
it.

## Flags
- `CIBUILDWHEEL=1` — Makes the C extension mandatory. Without it, MarkupSafe's `setup.py`
  catches a failed compile, prints a warning and builds a pure-Python package instead, which
  installs and imports without complaint. With the variable set, the failure stops the build.
  See
  [Python modules](../../../../docs/kdos/05-developer/writing-ports.md#python-perl-haskell-node-and-ocaml-modules).
- `--no-build-isolation` — Builds with the setuptools already installed in the build root
  (`requires = ["setuptools>=77"]`) rather than one pip would fetch into a temporary
  environment. [python3-setuptools](#port-python3-setuptools) is in `depends`, so it is there.
