## About

KLettres is the alphabet trainer from KDE Education, for young children and for adults starting a
new language. It says a letter or a syllable aloud and the learner types it. It ships the
recorded sounds of 22 languages, four themes and levels from single letters to syllables.
Upstream offers more languages through [knewstuff](#port-knewstuff), the KDE framework an
application uses to download extra content, which is off on KDOS (see Notes).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. KDOS is English
  only, and the rule applied to every package would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The sound files under `/usr/share/klettres/<language>` are the program's data, not translations,
so the language rule keeps every one of them. They are most of the 47 MB tarball. Playback goes
through Qt Multimedia.

Upstream adds its `tests/` directory to the build whatever `BUILD_TESTING` says. The configure
step therefore requires Qt Test, which is part of [qt6-qtbase](#port-qt6-qtbase). The test
program is built and not installed.

`KAboutData` gives the window the app_id `org.kde.klettres`, the name by which a Wayland window
identifies its program. It is also the name of upstream's entry, the `.desktop` file that puts
the program in the menu.

KNewStuff is off on KDOS (`[KDE Action Restrictions][$i] ghns=false` in
`/usr/share/kdos/xdg/kdeglobals`). "Get Alphabet in New Language..." is a plain action that opens
the KNewStuff dialog, so that key alone would leave it in the menu, where it opens a page that
only says downloading is not allowed. `kiosk-get-new.patch` hides the action under the same check
KNewStuff's own actions make. The alphabets the package installs are all there is.
