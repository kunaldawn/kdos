## About

`kdos-sddm-theme` is the KDOS login screen. The build copies the Breeze theme that
[plasma-desktop](#port-plasma-desktop) installs and applies one patch, so the login and lock screens
share their components and layout. `/etc/sddm.conf.d/00-kdos.conf` chooses the theme.

## Flags

- `cp -a /usr/share/sddm/themes/breeze/. .` — Start from the installed theme, so that an upstream
  change fails this build and not the login screen.
- `rm -f preview.png default-logo.svg Messages.sh KeyboardButton.qml` — Drop what the KDOS theme
  replaces or does not use.
- `python3 "$PORT_SRC/genpreview.py"` — Draw the picture that the Login Screen settings page shows,
  in the default accent.
- `install -m644 "$PORT_SRC/sddm-theme.desktop" metadata.desktop` — Replace the metadata whole;
  upstream's is mostly translations, which change at every release.

## Notes

**Colours, Plasma style and cursor** are not in the theme. They are settings files of the `sddm`
account, copied from [kdos-plasma-look](#port-kdos-plasma-look) for the machine's accent by the
image build, the installer and `kdos theme`. The login screen is always dark, so `paper` has its
dark partner's files.

**What the patch changes.** Keep each of these when you carry it to a new Plasma. It is KDOS's own
and not for upstream.

- The mark, and the background from `/var/lib/sddm/kdos-background.png`. `theme.conf` has no
  `color=` line, so a greeter without that file shows the accent's ground.
- The clock, in `MonoClock.qml`. It replaces the narrow space before AM and PM, which JetBrains Mono
  does not have; the taller fallback font would push the date down.
- The credit with the release, in the footer.
- Meta+Alt+S for Orca. The greeter's KWin has no global shortcuts, so the theme binds the key
  itself. Orca starts alone when the account's `kaccessrc` enables it.
- A fade through black, which hides the change of display mode.
- No Hibernate button where the machine cannot hibernate.
- An accessible name for the password field, which Breeze leaves out.

**The layout button** replaces Breeze's. That one reads SDDM's keyboard model, which is empty on
Wayland, so it would never show. This one, and the Virtual Keyboard button, call KWin over the
greeter's session bus, which [turnstile](#port-turnstile) starts.

**`QML_XHR_ALLOW_FILE_READ=1`** must stay in `GreeterEnvironment` of `00-kdos.conf`. Without it QML
may read no local file: the footer has no release, and Orca does not start by itself.

**`KDOS_ALSA_DEFAULT=kdos_card`** must stay there too. The `sddm` account has no PipeWire, so
without it Orca is silent.

**The layout of the user box is not patched,** so the box stays at one place on the login and lock
screens.

**The template beside the recipe is named `sddm-theme.desktop`.** As `metadata.desktop` it would
make the port directory look like a theme without a `Main.qml`.

**The build fails at its first line** when plasma-desktop is built without `INSTALL_SDDM_THEME`.

**The command that starts Orca** is a fixed string, run with no shell. Keep it so: nothing typed at
the login screen may reach it.
