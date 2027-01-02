## About

Chinese input for [fcitx5](#port-fcitx5): pinyin, and the table methods such as Wubi and Cangjie,
over [libime](#port-libime).

## Flags

- `-D ENABLE_CLOUDPINYIN=Off` — It sends what you type to an online service.
- `-D ENABLE_GUI=Off` — The two editors need [fcitx5-qt](#port-fcitx5-qt).
- `-D ENABLE_OPENCC=On` — Convert with [opencc](#port-opencc).
- `-D CMAKE_DISABLE_FIND_PACKAGE_Fcitx5ModuleLuaAddonLoader=ON` — No option turns this search off.

## Notes

The two tables must lie packed in `modules/pinyinhelper/`, or the build downloads them. Their names
and hashes are also in that directory's `CMakeLists.txt`: change both together.
