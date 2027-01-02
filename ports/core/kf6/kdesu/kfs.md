## About

KDESu runs a program as another user, mostly root, by answering `sudo` with the password typed into
a dialog. [kde-cli-tools](#port-kde-cli-tools)' `kdesu` uses it.

## Flags

- `-D KDESU_USE_SUDO_DEFAULT=ON` — Uses `sudo`. Upstream's `su` asks for a root password, and the
  installer locks that account.

## Notes

[sudo](#port-sudo) must print nothing before its prompt, or every password is reported as wrong.
That is why it is built `--without-lecture`.

Without [libX11](#port-libX11), a program under Xwayland gets no access to the display.
