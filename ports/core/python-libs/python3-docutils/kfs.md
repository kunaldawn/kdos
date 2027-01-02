## About
Docutils turns reStructuredText into HTML, LaTeX and manual pages. Many ports, such as
[glib](#port-glib) and [mpv](#port-mpv), make their manual pages with its `rst2man`, and
[python3-sphinx](#port-python3-sphinx) is built on it.

## Notes
Do not add `--no-build-isolation`. docutils accepts only a flit_core older than the tree's, and the
vendor bundle carries it for pip to use during the build.
