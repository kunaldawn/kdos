## About

KAlarm is KDE's personal alarm scheduler: you tell it what should happen and when. An alarm shows
a message, plays a sound, speaks its text, runs a command or sends an email. It goes off once or
on a recurrence, with reminders before it and snoozing after it.

Alarms live in KAlarm's own calendar files. Its plugin for Akonadi, the storage service of the
KDE PIM (personal information management) programs, adds three things: birthday alarms from the
address book, email alarms sent through [kmailtransport](#port-kmailtransport), and the address
book for email recipients.

KAlarm can keep an icon in the system tray, through
[kstatusnotifieritem](#port-kstatusnotifieritem), to show and pause the pending alarms.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Compiles none of the translation catalogues in `po/`. kpkg, the
  KDOS package tool, removes every non-English catalogue from the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Auth=ON` — Tells CMake to stop unless it finds
  [kauth](#port-kauth), which keeps the feature that wakes the machine from suspend for an alarm
  through the real-time clock (RTC). `ENABLE_RTC_WAKE_FROM_SUSPEND` is on by default, but
  upstream turns it off by itself when it does not find kauth. With kauth required, the RTC
  helper is always built.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6GlobalAccel=ON` — Keeps the global shortcuts for a new alarm
  and for spreading the alarm windows. They work through [kglobalaccel](#port-kglobalaccel), which
  upstream looks for without `REQUIRED`.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6IconThemes=ON` — Keeps the call to `KIconTheme::initTheme()`
  at start-up, which makes the icons follow the desktop's icon theme and colour scheme. Upstream
  finds [kiconthemes](#port-kiconthemes) without `REQUIRED` and links it only when it is found.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — The handbook, the program's manual, is built
  only when [kdoctools](#port-kdoctools) is found. With it required, a missing kdoctools stops the
  configure step instead of dropping the handbook.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6TextEditTextToSpeech=ON` — Keeps the choice of speaking an
  alarm's text. It works through the `TextEditTextToSpeech` library of
  [ktextaddons](#port-ktextaddons), which exists only when ktextaddons found
  [qt6-qtspeech](#port-qt6-qtspeech). Upstream looks for it as optional. With it required, a
  ktextaddons without speech stops the configure step instead of dropping the choice.
- `-D WITH_X11=OFF` — Builds no X11 code. Upstream builds it by default, through KWindowSystem's
  `KX11Extras`, and uses it to keep alarm windows off other virtual desktops and to raise an edit
  dialog. All of that happens only when KAlarm runs as an X11 client, and on KDOS it runs as a
  Wayland client.

## Notes

Sound alarms play through a plugin, and upstream builds two: one on [vlc](#port-vlc) and one on
[mpv](#port-mpv). `ENABLE_LIBVLC` and `ENABLE_LIBMPV` are both on by default, and each finds its
library with `REQUIRED`. The configure step stops if both are off. Both libraries are therefore in
`depends`, the recipe's list of the ports this one needs, and the build has no optional sound
backend.

The RTC helper is `kalarm_helper`, a KAuth helper: a small program that does one privileged job
on behalf of an ordinary one. D-Bus activation runs it as root for the action
`org.kde.kalarm.rtcwake.settimer`. The action's polkit default is `auth_admin`, so setting a
wake-up time asks for an administrator's password.

Global shortcuts are registered with the session's `kglobalacceld`. It is installed with the
Plasma session and is not named in this port's `depends`. The shortcuts do nothing in a session
without it.

Upstream installs `kalarm.autostart.desktop` into `/etc/xdg/autostart`, the directory of programs
the desktop starts at login. The entry carries
`X-KDE-autostart-condition=kalarmrc:General:AutoStart:false`, so KAlarm starts at login only once
the user has turned on its own start-at-login setting.

[kdepim-runtime](#port-kdepim-runtime) is in `depends` for run time only. The Akonadi plugin reads
birthdays from its address-book resources and sends email alarms through its mail dispatcher
agent.

The Wayland app id, the name a window gives the desktop for itself, is `org.kde.kalarm`.
`main.cpp` sets it as the desktop file name, and it is the name of the entry upstream installs.
That entry carries no `StartupWMClass`, so the task manager matches the window to it with no
change.

`KF_SKIP_PO_PROCESSING` stops only `ki18n_install()`. `kdoctools_install()` still builds the
handbook in every translated language, and kpkg's language rule removes
`/usr/share/doc/HTML/<lang>/` from the package.
