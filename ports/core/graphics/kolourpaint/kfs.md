## About

KolourPaint is KDE's simple paint program. It has freehand and shape tools, selections, text,
colour effects, resizing and cropping, and it can scan a picture in through
[libksane](#port-libksane). It opens and saves the formats Qt's image plugins and
[kimageformats](#port-kimageformats) read.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`. The image
  is English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D BUILD_DOC=ON` — Builds the handbook through [kdoctools](#port-kdoctools). This is the
  default of upstream, the KolourPaint project itself, named.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KSaneWidgets6=ON` — Requires [libksane](#port-libksane) for
  File → Scan. Upstream looks for it as optional and leaves scanning out without it.

## Notes

A desktop entry is the `.desktop` file that puts an application in the menu. This one is KDOS's
own, written over upstream's.

Its `StartupWMClass` is `org.kde.kolourpaint`. That is the desktop file name KAboutData sets, and
it is also the window's Wayland app_id, the name the window reports to the desktop. With the two
equal, the task manager can match the window to its entry.

The entry also lists the image types KolourPaint opens in `MimeType=`, so it is offered under
Open With for them. The default handlers are set in the shipped MIME associations, not here.
