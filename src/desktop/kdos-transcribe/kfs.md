## About

Adds **Transcribe** to the right-click menu of an audio or video file. It runs
[`kdos speech transcribe`](../../../docs/kdos/04-programs/kdos-command.md), which writes what is said into a
text file beside the recording.
See [Transcribe](../../../docs/kdos/04-programs/plasma-shell.md#transcribe).

## Notes

- It is a plugin and not a service menu. KIO cannot hide a service menu while a program or a file is
  missing. The plugin looks each time the menu opens, and shows nothing without `whisper-cli`, `kdos` or
  a speech model.
- The plugin looks for the model where `kdos speech` does: `$KDOS_WHISPER_MODEL`, then
  `~/.local/share/whisper.cpp/models`, then the system's. Change the two together.
- Its metadata names `application/octet-stream`, which every audio and video type inherits. The code
  narrows that to `audio/` and `video/`.
- The file names follow `--`, so a name that begins with `-` is never an option.
