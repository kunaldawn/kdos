## About

The Rime engine for [fcitx5](#port-fcitx5), over [librime](#port-librime): Chinese through
whichever Rime schema is chosen in Rime's own menu, from [rime-data](#port-rime-data)'s Luna
Pinyin, Terra Pinyin, Bopomofo, Cangjie 5 and Stroke to any schema a user drops into
`~/.local/share/fcitx5/rime`. The port belongs to no group: `sudo kdos update install
fcitx5-rime` adds it, and the Input Method page of System Settings then lists **Rime**. See
[Input methods](../../../../docs/kfs/16-wiki/input-methods.md).

## Flags

- `-D RIME_DATA_DIR=/usr/share/rime-data` — the directory compiled in as Rime's shared data,
  named instead of found by upstream's `FindRimeData`, which picks among four candidate
  directories by which of them exist in the chroot.

## Notes

The engine names the lowest fcitx5 it builds against (5.1.22 for 5.1.17). It installs
`fcitx5.yaml` into the shared data directory, beside [rime-data](#port-rime-data)'s files.
kpkg does not unpack a `.tar.zst`, so `build.sh` unpacks the source archive itself.
