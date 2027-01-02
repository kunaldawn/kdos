## About

The pinyin and table engines under [fcitx5-chinese-addons](#port-fcitx5-chinese-addons), with their
language model and dictionaries.

## Flags

- `-D ENABLE_TOOLS=On` — The data step runs these tools, and fcitx5-chinese-addons runs
  `libime_pinyindict`.

## Notes

- **The data archives must lie packed in `data/`,** or the build tries the network. Their names and
  hashes are also in upstream's `data/CMakeLists.txt`: change both together.
- `build.sh` unpacks the source, because kpkg does not unpack a `.tar.zst`.
