## About
poetry-core is the build backend of Poetry, a packaging tool for Python projects. A build backend
is the library that turns a project's source into an installable package. PEP 517 is the Python
standard that lets an installer such as pip, the frontend, call any backend the same way.
poetry-core is self-contained, so pip can build a project that declares
`build-backend = "poetry.core.masonry.api"` without Poetry itself. It carries its own copies of
the libraries it needs (fastjsonschema, lark, packaging and tomli, under `poetry/core/_vendor`),
so its only dependency is the interpreter.

In KDOS, [python3-tomlkit](#port-python3-tomlkit) builds with it in `30_foundation`, and later
phases build python3-rich, python3-qrcode, python3-pkgconfig, vdirsyncer, cura and others
with it.

## Flags
- `--no-build-isolation` — Tells pip to run the backend in the build root's own Python
  environment instead of a temporary one it sets up for the build. poetry-core declares no build
  requirement and sets `backend-path = ["src"]`, so the copy of itself in the source being
  packaged is what builds it.
