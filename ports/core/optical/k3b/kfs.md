## About

[K3b]{.idx} is KDE's program for burning, copying and ripping CDs, DVDs and Blu-ray discs. It runs other
programs to write: `cdrskin`, `growisofs`, `cdrdao` and `mkisofs`.

## Flags

- `-D K3B_BUILD_MUSE_DECODER_PLUGIN=OFF` — no Musepack; its library is not a port.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Qt6WebEngineWidgets=ON` — do not load a browser engine to style one
  pane.

## Notes

Upstream drops an audio format, without an error, when its library is missing. The
`CMAKE_REQUIRE_FIND_PACKAGE` switches prevent that.

The burning programs are found on `PATH`, and [libcdio-paranoia](#port-libcdio-paranoia) is loaded at
run time, so nothing links them. Keep them in `depends`.

The port's own desktop entry names `org.kde.k3b`, the window's app id, where upstream's has `k3b`. It
claims only K3b's project files, so that K3b does not become the default for disc images.
