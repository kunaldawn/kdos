## About

Rime's preset data: the schemas and dictionaries upstream's own installer, plum, puts in place
by default. `rime-prelude` holds `default.yaml`, which lists the schemas, with the shared key
bindings, punctuation and symbols; `rime-essay` the word-frequency corpus every dictionary
draws on; and the schemas are Luna Pinyin (Traditional, with Simplified, Fluency and Taiwan
variants), Terra Pinyin with tones, Bopomofo, Cangjie 5 and Stroke. They are one port because
they depend on one another: Luna Pinyin and Bopomofo look up strokes, Stroke and Cangjie look
up pinyin. Everything goes to `/usr/share/rime-data`, where [fcitx5-rime](#port-fcitx5-rime)
points [librime](#port-librime).

## Notes

None of the seven repositories has releases, so each is a commit, named by a helper in the
recipe, and the version is the date of the newest of them. The files are installed as they are,
uncompiled: Rime compiles them into each user's own directory the first time the engine starts,
and a compiled copy here would carry the build's time stamps. `default.yaml` also names Quick 5,
which is not in the set; Rime leaves out a listed schema it cannot find.
