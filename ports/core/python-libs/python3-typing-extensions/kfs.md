## About
[typing_extensions]{.idx} lets a library use new type-hint features on any supported Python. A
type hint is a note in Python code that says what type a value is expected to have, and Python's
`typing` module supplies the vocabulary for writing them. This package carries additions to
`typing` ahead of the interpreter that gains them, and their backports to older interpreters.

It is a single pure-Python module built with flit_core. Many of the tree's Python packages import
it at run time, [python3-pydantic-core](#port-python3-pydantic-core)
and [python3-referencing](#port-python3-referencing) among them.

A module carried in two packages' bundles would be a path two packages own, which kpkg refuses. So
a module several packages import is a port of its own, named in each one's `depends` (see
[The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys)).
