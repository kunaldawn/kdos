## About

KmPlot is KDE Education's function plotter. You give it a function and it draws the graph. It
handles Cartesian, parametric, polar, implicit and differential-equation plots, with derivatives
and integrals drawn alongside and sliders for parameters. Its tools find a function's roots,
extrema and the area under it.

It installs a KPart as well, `kmplotpart`. A KPart is a KDE component that a program can embed in
its own window, and through this one other KDE programs embed a plot.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. KDOS passes it
  because the package-wide English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The toolbar's own icons (`newfunction`, `editplots`, `newparametric` and the rest) are not in this
package. [kdeedu-data](#port-kdeedu-data) installs them in hicolor, so that port is in `depends`
because KmPlot needs it at run time.

The handbook is built under upstream's `BUILD_DOC` option, on by default, which makes
[kdoctools](#port-kdoctools) a requirement.

The desktop entry, the file that puts the program in the application launcher, claims the file
type `application/x-kmplot`, which [kcoreaddons](#port-kcoreaddons) defines in its `kde6.xml` MIME
package. `KAboutData` gives the window the app_id `org.kde.kmplot`, the name of upstream's entry.
