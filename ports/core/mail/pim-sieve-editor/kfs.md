## About
Sieve Editor writes the mail filters that run on an IMAP server, as text or with a rule editor. It is
[libksieve](#port-libksieve)'s editor as a program of its own; [kmail](#port-kmail) has it built in.

## Flags
- `-D OPTION_ADD_AUTOGENERATETEXT=OFF` — leaves out scripts written by a language model, which is on by
  default.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6TextSpeechToText=ON` — without it, dictation drops out with only a
  warning.

## Notes
Build [libksieve](#port-libksieve) with the same `OPTION_ADD_AUTOGENERATETEXT=OFF`. Its installed
`config-libksieveui.h` defines the same macro, and with the option on there this port looks for headers it
has no path to.

Drop `autogen-include.patch` when a release guards those includes itself.
