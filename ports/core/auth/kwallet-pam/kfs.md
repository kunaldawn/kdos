## About

kwallet-pam opens the KDE wallet with the login password, so programs reach their saved passwords
with no second prompt.

## Notes

- The module starts the daemon at the path that [kwallet](#port-kwallet) gave at build time. The
  `test -x` stops a build without `ksecretd`, which would unlock nothing.
- [socat](#port-socat) is needed at run time; configure only warns.
- The module acts only where a PAM stack names it; [sddm](#port-sddm) writes those lines. With an
  autologin there is no password, so the wallet asks for its own.
