## About

fcitx5-table-extra adds more Chinese table input methods to [fcitx5](#port-fcitx5), the program
that turns keystrokes into text a keyboard cannot type directly. A table method looks up each
character by a fixed key code listed in a table. This port carries Cangjie 3 and 5, Quick,
Array 30, Boshiamy, Zhengma, Wubi 98, Stroke 5, Wu, Scj6, T9 and Cantonese (Jyutping and Hong
Kong). They sit beside the Wubi and Cangjie tables
[fcitx5-chinese-addons](#port-fcitx5-chinese-addons) carries.

The tables are typed by that port's `table` addon, which is why it is in `depends`. The port
belongs to no group: `sudo kdos update install fcitx5-table-extra` adds it to a machine with
`lang-zh`.

## Notes

The build compiles each table into libime's binary dictionary with `libime_tabledict` from
[libime](#port-libime), so a libime release that changes the format needs this port rebuilt.

kpkg does not unpack a `.tar.zst`, so `build.sh` unpacks the source archive itself.
