## About

KImageMapEditor edits HTML image maps, the markup that makes regions of a picture on a web page
clickable. It opens an image or an HTML page, lets you draw regions (rectangles, circles,
polygons, freehand) over each image, and writes the `<map>` and `<area>` markup back.

It is a KDE application on Qt 6. It also installs a KPart, a component that a KParts host
(another program) can embed in its own window, so such a host can embed the editor. The page
preview is drawn with [qt6-qtwebengine](#port-qt6-qtwebengine), which upstream requires.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The handbook is built through [kdoctools](#port-kdoctools). Upstream lists it among its required
frameworks, so no switch is needed to keep it.

The program sets its desktop file name to `org.kde.kimagemapeditor`, the name its entry is
installed under. The Wayland app_id, the name a window reports so that the desktop can match it
to its menu entry, therefore agrees with the entry without a patch.
