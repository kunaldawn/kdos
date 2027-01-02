## About

[Skanlite]{.idx} is KDE's program for scanning a page to an image. It uses any scanner that
[sane-backends](#port-sane-backends) or [sane-airscan](#port-sane-airscan) reaches.

## Notes

`build.sh` writes its own desktop entry. The window's app id is `org.kde.skanlite`, and upstream's entry
names `skanlite`, so the window would not match it.
