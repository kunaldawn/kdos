## About
The code in [kmail](#port-kmail) that reads, shows, lists and writes messages, as seven libraries.
[mailcommon](#port-mailcommon), [kdepim-addons](#port-kdepim-addons) and [merkuro](#port-merkuro) link it
too.

## Flags
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Inotify=ON` — lets the composer see when you save an attachment in
  another program; musl's own header is enough.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6TextEditTextToSpeech=ON` — without it, reading a message aloud drops
  out.

## Notes
Keep [gnupg](#port-gnupg) in `depends`: signed and encrypted mail runs `gpg` and `gpgsm`.
