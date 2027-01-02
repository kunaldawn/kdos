## About

nbconvert turns Jupyter notebooks into HTML, Markdown, LaTeX, PDF and plain scripts, and can run one
first. The port also holds the notebook libraries that [jupyterlab](#port-jupyterlab) and
[spyder](#port-spyder) share.

## Flags

- `nbclient` — The first of six packages installed from the vendor bundle. A module that other
  programs import too is a port in `depends`, because two packages cannot own one path.

## Notes

The build hook downloads CSS for the templates unless the files are there. The release tarball has
them; a source from git does not.

`--to pdf` needs [texlive](#port-texlive), which is not in `depends`. `--to webpdf` needs
Playwright, which is not a port.
