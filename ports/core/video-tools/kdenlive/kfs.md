## About
[Kdenlive]{.idx} is KDE's video editor. You arrange clips of video and sound on several tracks and
save the result as one file. [MLT](#port-mlt) plays and renders the timeline, and
[ffmpeg](#port-ffmpeg) reads and writes the files. Effects come from MLT and
[frei0r](#port-frei0r-plugins).

## Notes
Speech-to-text and object masking download a Python environment and models when you first use them.
Without a network both report a missing module, and the editor goes on.

`build.sh` writes its own desktop entry. It claims only Kdenlive's project type, so a video opens in
a player. `StartupWMClass` must stay `org.kde.kdenlive`, the window's name.
