## About
Plasma Camera is the Plasma Mobile camera. It takes photos and records video, and works with any
camera that [libcamera](#port-libcamera) drives, laptop webcams included.

## Notes
The program opens `/dev/media*` and `/dev/video*` itself, not through PipeWire or the camera portal.
The user must be in the `video` group, as the default account is.

Without `app-id.patch` the panel cannot match the window to its desktop entry. Drop it when upstream
gives the program its desktop file name.
