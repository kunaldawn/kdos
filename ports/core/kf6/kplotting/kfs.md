## About

KPlotting is a small Qt Widgets library for drawing data plots. Its classes include:

- `KPlotWidget` is the plot itself, with axes, labels and a grid;
- `KPlotObject` is a set of points drawn as markers, lines or bars;
- `KPlotPoint` is one point.

[kalzium](#port-kalzium), [step](#port-step) and [knights](#port-knights) draw their charts with
it. It needs nothing beyond Qt Widgets.

## Flags

- `-D BUILD_DESIGNERPLUGIN=OFF` — Build no Qt Designer plugin for the widget. Qt Designer is Qt's
  graphical editor for laying out windows. Upstream builds the plugin by default, and the
  configure step then requires Qt's `UiPlugin` module from [qt6-qttools](#port-qt6-qttools), which
  this port's `depends` does not name.

## Notes

The source carries no translations, so the recipe has no `KF_SKIP_PO_PROCESSING`.
