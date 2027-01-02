## About
[minizip]{.idx} is zlib's small ZIP library, from `contrib/minizip`. [chromium](#port-chromium),
[qt6-qtwebengine](#port-qt6-qtwebengine), [keepassxc](#port-keepassxc), [wireshark](#port-wireshark)
and [vlc](#port-vlc) use it. [minizip-ng](#port-minizip-ng) is another library with other file names,
so both can be installed.

## Notes
The source is zlib's release, so the version follows zlib's. `contrib/minizip` has no `configure`;
`autoreconf -fi` makes it.
