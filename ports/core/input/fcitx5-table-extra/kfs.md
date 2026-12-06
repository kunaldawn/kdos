## About

More Chinese table input methods for [fcitx5](#port-fcitx5): Cangjie 3 and 5, Quick, Array 30,
Boshiamy, Zhengma, Wubi 98, Stroke 5, Wu, Scj6, T9 and Cantonese (Jyutping and Hong Kong), beside
the Wubi and Cangjie tables [fcitx5-chinese-addons](#port-fcitx5-chinese-addons) carries. They
are typed by that port's `table` addon, which is why it is in `depends`. The port belongs to no
group: `sudo kdos update install fcitx5-table-extra` adds it to a machine with `lang-zh`.

## Notes

The build compiles each table into libime's binary dictionary with `libime_tabledict` from
[libime](#port-libime), so a libime release that changes the format needs this port rebuilt.
kpkg does not unpack a `.tar.zst`, so `build.sh` unpacks the source archive itself.
