## About

KDESu lets a KDE program run another program as a different user, root by default. It works in
three steps:

1. It drives `sudo` (or `su`, or `doas`) on a pseudo-terminal from [kpty](#port-kpty). A
   pseudo-terminal is a terminal with a program at the other end in place of a keyboard and
   screen.
2. It answers the password prompt with the password the user typed into a dialog.
3. It starts the program through `kdesu_stub`, which passes on the environment the program needs.

The `kdesu` command of [kde-cli-tools](#port-kde-cli-tools) is its front end.

## Flags

- `-D KDESU_USE_SUDO_DEFAULT=ON` — Use `sudo` as the default backend, which asks for the user's
  own password. The installer locks the root account by default and makes the first user a member
  of `wheel`, a group that [sudo](#port-sudo)'s policy lets run anything (see
  [The pages](../../../../docs/kdos/04-programs/kinstall.md#the-pages)). Upstream's default, `su`,
  would therefore ask for a root password that does not exist. sudo is in `depends` for this.
- `-D KDESU_USE_DOAS_DEFAULT=OFF` — Do not make `doas` the default. Upstream refuses a configure
  that asks for both, and this states which one the recipe chose.
- `-D KF_SKIP_PO_PROCESSING=ON` — Build none of the gettext catalogues under `po/`. A catalogue
  holds the program's messages in one other language, and `ki18n_install()` would compile each
  into a `.mo` file, the form gettext loads. The strings in the source are English, and the
  package-wide English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language.

## Notes

The configure looks for libX11 as optional. When it finds it, `kdesu_stub` can pass the X
authority on to the program it starts, for a program that runs under Xwayland (the X server a
Wayland desktop keeps for X11 programs). [libX11](#port-libX11) is in `depends` so that this is
always built.

The password exchange needs `sudo` to print nothing before its prompt. KDESu takes the first line
that ends in a colon with nothing after it for the prompt, so a lecture (the warning text `sudo`
can print ahead of the prompt) fails every attempt as a wrong password. [sudo](#port-sudo) is
built `--without-lecture` for this reason.
