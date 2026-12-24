## About
nbconvert turns Jupyter notebooks, documents that mix text with code and its results, into
HTML, Markdown, LaTeX, PDF, reStructuredText and plain scripts. It can execute a notebook first.

This port also carries the notebook stack under it that [jupyterlab](#port-jupyterlab) and
[spyder](#port-spyder) share:

- `nbformat`, the notebook file format, with its `fastjsonschema` validator;
- `nbclient`, which runs a notebook's cells;
- `mistune`, `bleach` and `pandocfilters`, for the Markdown and HTML it writes.

## Flags
- `nbclient` — `nbclient` is the first of the six PyPI packages named before `.` on the
  `pip3 install` line (`nbclient`, `nbformat`, `fastjsonschema`, `mistune`, `bleach`,
  `pandocfilters`). All six are the recipe's pinned `pypackages`, installed into this package
  from its
  [Python vendor bundle](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys),
  an archive of Python packages kept beside the recipe. Modules that other programs import as
  well, such as `jsonschema`, Beautiful Soup and `defusedxml`, are `python3-*` ports in `depends`
  instead, because two packages cannot own one path in `site-packages`, the directory Python
  loads installed modules from.

## Notes
nbconvert's build hook downloads the JupyterLab and classic notebook CSS into its templates, and
fails the build with "Need CSS to proceed." when it cannot. The release tarball already carries
the files, and the hook skips any file it finds, so the offline build needs no network. The
`test -e` on `templates/lab/static/index.css` after the install stops the build if the CSS ever
fails to reach the package.

Two export formats depend on software this port does not bring with it:

- The PDF exporter runs `xelatex` from [texlive](#port-texlive), which is not in `depends`, so
  `--to pdf` works only where texlive is installed.
- The web-PDF exporter needs Playwright, which has no port, so `--to webpdf` does not work.
