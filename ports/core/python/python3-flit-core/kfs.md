## About

flit_core is a [build backend]{.idx} that needs only Python, so it is the first one that
[python3-pip](#port-python3-pip) installs. [python3-packaging](#port-python3-packaging),
[python3-pathspec](#port-python3-pathspec) and many others build with it.

## Notes

pip does not check a project's limit on the backend's version under `--no-build-isolation`.
[python3-docutils](#port-python3-docutils) and [python3-jinja2](#port-python3-jinja2) need an older
flit_core, so they build in isolation from one in their vendor bundles.
