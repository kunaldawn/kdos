## About
KDE's support for Sieve, the language of mail filters that run on the server. It has the client that
uploads scripts, and the editor that [kmail](#port-kmail) and
[pim-sieve-editor](#port-pim-sieve-editor) show.

## Flags
- `-D OPTION_ADD_AUTOGENERATETEXT=OFF` — leaves out text written by a language model.
  [pim-sieve-editor](#port-pim-sieve-editor) must have the same setting, or it does not compile.
- `-D CMAKE_DISABLE_FIND_PACKAGE_KF6DocTools=ON` — the release has only translated handbooks.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6TextEditTextToSpeech=ON` — without it, reading a script aloud drops
  out with only a warning.
