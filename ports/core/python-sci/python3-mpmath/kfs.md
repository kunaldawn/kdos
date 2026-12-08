## About
[mpmath]{.idx} is a Python library for arbitrary-precision floating-point arithmetic: you choose
how many digits a calculation keeps. It handles real and complex numbers, with special
functions, numerical integration, root finding and linear algebra at any precision.

[sympy](#port-sympy) evaluates expressions numerically through it. When the gmpy2 module
imports, mpmath does its integer arithmetic through it with GMP, a C library for arithmetic on
very large numbers, and [python3-gmpy2](#port-python3-gmpy2) is in `depends`.

## Notes
The vendor bundle is mpmath's build backend, the Python packages that turn the source into
something installable, and none of it is installed. mpmath builds with setuptools and
setuptools-scm, and the bundle carries them with `vcs-versioning`, `packaging` and `flit_core`.

The install runs with pip's build isolation on: pip makes a separate environment for the build,
and fills it from `vendor` (`--no-index --find-links=vendor`).
