## About

KScreenLocker is the Plasma lock screen: it covers the session until you unlock it. The port has
four parts.

- `libKScreenLocker` is the locking side, which [kwin](#port-kwin) links. It locks at three
  moments: after the idle time set in `kscreenlockerrc`; when the session is told to
  (`org.freedesktop.ScreenSaver.Lock`, `loginctl lock-session`, the lock shortcut); and before
  the machine sleeps. It keeps the session locked until the greeter reports success.
- The greeter, `/usr/lib/libexec/kscreenlocker_greet`, draws the unlock screen over every output.
  It takes the screen from the lock-screen QML of the current Plasma look-and-feel package, and
  falls back to a plain theme compiled into it.
- `kscreenlocker_worker` is the helper through which the greeter checks each attempt. It runs one
  PAM conversation and runs as the user, not as root. PAM (Pluggable Authentication Modules) is
  the system library that checks passwords and other proofs of identity.
- The Screen Locking page of System Settings (`kcm_screenlocker`).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Compiles none of the translation catalogues. kpkg removes
  every non-English catalogue from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-D KSCREENLOCKER_PAM_PASSWORD_SERVICE=kde` — Names the PAM service a password is checked
  against, `/etc/pam.d/kde`. A PAM service is a file under `/etc/pam.d` that lists the checks to
  run. The name is upstream's own. The recipe states it because `build.sh` writes the service
  file under that name, so the two must agree. An unlock against a service with no file falls
  through to `/etc/pam.d/other`, which denies everything, and nobody can unlock. The password
  service cannot be turned off.
- `-D KSCREENLOCKER_PAM_FINGERPRINT_SERVICE=kde-fingerprint` — Names the service for unlocking
  with a fingerprint, `/etc/pam.d/kde-fingerprint`, whose stack uses `pam_fprintd.so` from
  [fprintd](#port-fprintd). The greeter offers it only once
  `kscreenlockerrc [Authenticators] Fingerprint=true` is set.
- `-D KSCREENLOCKER_PAM_SMARTCARD_SERVICE=disabled` — Compiles smart card unlocking out.
  `disabled` is the value kscreenlocker's own cache help names for turning an authenticator off.
  Smart card unlocking needs a PAM module for smart cards, such as `pam_pkcs11`, and none is a
  port. If it were built in, turning it on in `kscreenlockerrc [Authenticators]` would offer an
  unlock method whose PAM service does not exist, which `/etc/pam.d/other` refuses.
- `-D KSCREENLOCKER_PAM_FACE_SERVICE=disabled` — Compiles face unlocking out. It needs a PAM module
  for face recognition, such as Howdy's, and none is a port.
- `-D KSCREENLOCKER_PAM_UNIVERSAL2FACTOR_SERVICE=disabled` — Compiles unlocking with a U2F or FIDO2
  key out. The authenticator runs a PAM service of its own whose stack names `pam_u2f`, from
  [pam_u2f](#port-pam_u2f), and KDOS puts that module in no stack: a key is added to a stack by
  the administrator (see
  [Known gaps](../../../../docs/kdos/06-reference/known-gaps.md#a-security-key-unlocks-nothing-until-you-add-it-to-a-pam-stack)).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_loginctl=ON` — Makes `loginctl`, from [elogind](#port-elogind),
  a requirement of the configure, the step where CMake checks what the build needs. The window a
  crashed greeter leaves tells the user to run `loginctl unlock-session` from another virtual
  terminal. Upstream looks for `loginctl` only as a run-time package, and when it finds none
  falls back to looking for ConsoleKit, which is not a port. With the flag the configure stops
  in a build root without elogind instead.
- `-Wno-dev` — Silences the CMake warnings that are meant for the project's own developers.

## Notes

`build.sh` writes the lock screen's two PAM stacks, `/etc/pam.d/kde` and
`/etc/pam.d/kde-fingerprint`. A stack is the list of modules one service runs.

The password stack, `kde`:

- kscreenlocker runs only the auth phase, `pam_authenticate` and then `pam_setcred` with
  `PAM_REFRESH_CRED`, and never account or session. So `kde` is `system-auth`'s auth lines and
  nothing else that would run.
- `pam_kwallet5` is not in it. Its auth phase only keeps the password for a session phase, and a
  lock screen has none, so an unlock opens no wallet.
- `pam_unix` checks the password through the setuid `unix_chkpwd` that [pam](#port-pam) installs.
  A setuid program runs with its owner's rights, here root's, whoever starts it. That is how a
  worker running as the user reads `/etc/shadow`.
- `system-auth` carries `nullok`, so an account with no password, such as the live medium's,
  unlocks with an empty field.

The fingerprint stack, `kde-fingerprint`:

- It is the fingerprint authenticator's service, used only when it is turned on in
  `kscreenlockerrc [Authenticators] Fingerprint`.
- `pam_fprintd` is `required`, so a reader that is absent or a finger that does not match fails
  the attempt rather than falling through.
- It names `pam_fprintd.so`, which [fprintd](#port-fprintd) installs. Without fprintd the stack
  fails closed, so fprintd is not in `depends`.

The session is tracked by [elogind](#port-elogind) over `org.freedesktop.login1`. The locker
listens for the session's `Lock` and `Unlock` signals and for `PrepareForSleep`. It holds a sleep
delay inhibitor so that the lock is drawn before the machine suspends. If the greeter crashes,
the locker keeps the session locked behind a black window. The window tells the user to switch to
another virtual terminal, log in and run `loginctl unlock-session <id>`.

The fallback theme imports `org.kde.plasma.private.sessions` from plasma-workspace, which also
provides the look-and-feel package whose lock screen the greeter normally draws. plasma-workspace
depends on this port, so it is not named in `depends`. The other QML modules the fallback theme
and the settings page import at run time come from [kirigami](#port-kirigami),
[kdeclarative](#port-kdeclarative) (`org.kde.kquickcontrols` and `org.kde.kquickcontrolsaddons`),
[kcmutils](#port-kcmutils), [ksvg](#port-ksvg) and [libplasma](#port-libplasma).
