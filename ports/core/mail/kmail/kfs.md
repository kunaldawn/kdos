## About
KMail is KDE's mail program, alone or as a page of [kontact](#port-kontact). The port also builds its
background agents and the viewer for Outlook's `winmail.dat`.

## Flags
- `-D OPTION_ADD_AUTOGENERATETEXT=OFF` — leaves out text written by a network language model, which is on
  by default.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6TextEditTextToSpeech=ON` — this and the three other such switches stop
  the build when reading aloud, dictation or Plasma activities would drop out.

## Notes
Keep [kmail-account-wizard](#port-kmail-account-wizard),
[akonadi-import-wizard](#port-akonadi-import-wizard), [kdepim-runtime](#port-kdepim-runtime) and
[gnupg](#port-gnupg) in `depends`. The build does not need them, but KMail runs them.
