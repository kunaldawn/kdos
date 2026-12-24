## About

Plasma Setup is the first-boot wizard for a machine that is handed over without a user account.
You get such a machine by picking "Let the first person to start it set it up (OEM)" in the
installer. On that machine's first boot the login manager signs in a special `plasma-setup` user
with no password, and that user's session runs only the wizard. The wizard:

- creates the first real account, in the groups KDOS gives its own account;
- sets the keyboard layout, time zone, host name and Wi-Fi network;
- writes `/etc/plasma-setup-done`, so it never runs again, and logs the new user in.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

- `-D KDE_INSTALL_CONFDIR=/usr/share/kdos/xdg` — Installs the wizard's configuration file,
  `plasmasetuprc`, into `/usr/share/kdos/xdg` instead of `/etc/xdg`. Every KDOS default lives in
  `/usr/share/kdos/xdg`, while `/etc/xdg` belongs to the machine's owner and no package ships into
  it (see [Session](../../../../docs/kdos/03-architecture/session.md)). Plasma Setup does not find
  the file through `XDG_CONFIG_DIRS`, the list of directories programs search for configuration.
  It reads the file by an absolute path, `PLASMA_SETUP_CONFIG_PATH`, which is compiled in from
  this directory, so the one setting moves the file and the path together. Nothing else of this
  port installs into the configuration directory.

## Patches

`plasmasetuprc-kdos-groups.patch` sets `[Accounts] UserGroups` to the groups the image gives its own
account in `fs/etc/group` (`wheel,users,audio,video,render,input,kvm,cdrom,dialout,lpadmin,tty`)
instead of `wheel` alone. The reason is that an account can be made in two ways, and the two would
otherwise differ. On an OEM install, Plasma Setup's helper makes the first account with
`useradd -m -U`, which gives it `/etc/default/useradd`'s `GROUPS=audio`, and then runs
`usermod -a -G` with this list. An account made by the installer keeps the live account's
memberships.

The missing groups matter: without `kvm` a box gets no hardware virtualisation, and without
`lpadmin` the printer pages ask for an administrator. Every group named must exist in
`/etc/group`, or `useradd` refuses the account; the list follows `fs/etc/group`'s `kdos` lines.
The patch is not proposed upstream: the file is upstream's documented place for a distribution's
choice.

`plasma-setup-kdos-firstboot.patch` changes the keyboard, landing, Account and Time pages; its code
is to be offered upstream. Each change is described below, with what upstream does instead.

**Keyboard layout list order.** The keyboard page's two lists sort through a new
`LayoutVariantSortModel` over upstream's filters. The layout list sorts by description, A to Z,
as the keyboard settings' Add Layout dialog does. While a search is applied it sorts by the
fuzzy-match score, best match first, with equal scores by description. Before a search every
score is 0, because an empty pattern matches everything at score 0, so the score gives no order
until a search is applied. The layout model's own order is that of the rules files of XKB, the
system's keyboard-layout database, which is not alphabetical (*Armenian* before *Arabic*, the
extra layouts after *Wolof*). Upstream sorts by the score ascending, so a search for *German*
lists plain *German* last.

**Variant list order.** The variant list puts the layout's own row without a variant first,
then the variants by description. While a search is applied it sorts by match score, best first,
with equal scores by description. Upstream sorts it by score ascending, so after a search for
*German* the list opens on *Romanian (Germany, no dead keys)* with plain *German* last, and a
click on the first row picks the wrong layout. The model's `searching` property follows the
search string the layout search model holds, which the field sets when Enter is pressed. Its
`plainFirst` property is set for the variant list alone.

**Highlight follows the applied layout.** After any re-sort or re-filter of either list, and
after a click, both lists highlight the layout and variant in use and scroll them into view. The
layout in use is the system's current layout, which a click replaces. When a search hides that
layout, nothing is highlighted. The patch is needed because a ListView keeps its row number across
a re-sort or re-filter. Without the patch it would highlight whichever row moved into that
position while a different layout stays applied. A click also re-filters the variant list, so the
plain *German* row would stay unhighlighted after *German* is clicked. Arrow keys still move the
highlight without applying it, and the variant list of a layout reached that way highlights
nothing.

**Keyboard page text.** The subtitle reads *Select your keyboard layout.*, since the page has no
language control. The search field shows no *Ctrl+F* hover tooltip, since the page focuses the
field itself and the tooltip would open over the subtitle.

**Landing wallpaper.** The landing page takes its background from the wallpaper package named by
`[Appearance] Wallpaper` in `plasmasetuprc` (default `Next`). Of the images named `WxH` in the
screen's orientation, it picks the one with the longest short side. It looks in `images_dark`
first when the active colour scheme's window background is dark by Kirigami's
`ColorUtils.brightnessForColor`. Upstream asks the Dark Theme page's `PrepareUtil.usingDarkTheme`
instead, which is true only for the scheme named `BreezeDark`, so every KDOS scheme would show
the light image behind the wizard's headline. Upstream also names `Next`'s own `5120x2880.png`
and `1440x2960.png`, which no KDOS wallpaper carries.

**Landing headline.** The headline is `[Appearance] Welcome` when that key is set, instead of
*Welcome to Plasma Desktop*. The headline and the *Begin Setup* button sit on a scrim: a rounded
panel of the colour scheme's window background at 85% opacity, padded by twice
`Kirigami.Units.largeSpacing`. The headline takes the scheme's text colour instead of white.
White text over a wallpaper reads only where the image is dark, and the KDOS mascot's light
belly runs through the letters.

**Account avatar.** The Account page's avatar is a plain kirigami-addons `Avatar`, a display
element, in the colour scheme's highlight colour (the accent). Upstream uses a disabled
`AvatarButton` in a colour hashed from the typed name, which has nothing to do with the scheme.
The colour has to be resolved outside a disabled button. `AvatarButton` takes the `Button` colour
set, whose disabled highlight on a KDOS scheme is the window background, so the initials would
vanish once a name is typed.

**Time zone preselection.** The Time page preselects the machine's time zone only when the
selector's map shows it. A zone with no place on the map, such as `UTC`, raises the selector's
*The currently selected time zone is not available for visualization on this map* banner, and
its location box then looks up a region the zone has none of and throws. Left unset, the region
box reads *Choose…* and the machine keeps its zone until one is picked.

The same patch sets KDOS's values in `plasmasetuprc`: `Wallpaper=KDOS-Bone`, the default accent's
wallpaper (an install in another accent still shows Bone's here), and a `Welcome=` headline of
*Welcome to KDOS* in the upstream headline's two-line form. Those two lines are KDOS's choice, not
part of the offer.

## Notes

**Two pages removed.** The wizard's pages are KPackages, KDE's directory format for an add-on,
and the wizard finds them by listing `/usr/share/plasma/packages`. `build.sh` removes two of them:

- `org.kde.plasmasetup.language`, whose list holds the one language the image ships;
- `org.kde.plasmasetup.prepare` (*Before we get started*), whose only control is a Dark Theme
  switch that applies the Breeze or Breeze Dark global theme over the KDOS accent.

The `prepareutil` QML module that the second page used stays installed and is loaded by nothing.
The wizard's pages are Keyboard, Account, Host name, Time and Wi-Fi, then Finished.

**The systemd pieces.** Upstream arms the wizard with three systemd pieces, and `build.sh` deletes
all three: `plasma-setup.service` under `/usr/lib/systemd/system`, the `plasma-setup` user in
`/usr/lib/sysusers.d`, and the user's home in `/usr/lib/tmpfiles.d`. KDOS has no systemd, and
kpkg's [package lint](../../../../docs/kfs/17-appendices/glossary.md#package-lint) refuses
`usr/lib/systemd` (see
[No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd-init-units-or-service-manager)).

A boot script, `/etc/init.d/62_plasma-setup.sh`, does their work instead. It runs before the login
manager starts, and only while `/etc/plasma-setup-done` is absent and the system is not the live
medium. The script:

- provides the `plasma-setup` account;
- builds its home in `/run/plasma-setup`: the autostart entry for the wizard, the global-shortcut
  allow-list from `/usr/share/plasma-setup/kglobalaccelrc`, and the settings that turn off the
  screen locker, the wallet, the welcome tour and the default panel;
- runs `plasma-setup-bootutil`, which writes the autologin drop-in
  `/etc/sddm.conf.d/99-plasma-setup.conf`. A drop-in is a small configuration file that a program
  reads on top of its main one.

The wizard deletes `99-plasma-setup.conf` as it starts, so a wizard closed before it finishes
leaves the next boot at the login screen unless the script arms it again, which it does at every
boot until `/etc/plasma-setup-done` exists. Once that file exists, the script deletes any
`99-plasma-setup.conf` still present, so no boot logs the `plasma-setup` account in again.

**Which login manager.** `plasma-setup-bootutil` asks systemd over the system bus whether Plasma
Login Manager (`plasmalogin.service`) is enabled. The system bus is D-Bus's machine-wide channel,
over which programs send each other messages. With no systemd the call fails and it writes SDDM's
drop-in. SDDM is the login manager KDOS runs ([sddm](#port-sddm)).

**Privileged steps.** The wizard's privileged steps go through its KAuth helper,
`plasma-setup-auth-helper`. KAuth is the KDE framework that lets a desktop program hand a root
task to a small helper. The helper runs `useradd`, `chpasswd` and `usermod` from
[shadow](#port-shadow), found in `/usr/sbin`. The wizard's pages change the system through the
`hostname1`, `locale1` and `timedate1` D-Bus interfaces KDOS's `kdos-settingsd` serves, and
through NetworkManager. The polkit rule upstream installs,
`/usr/share/polkit-1/rules.d/plasma-setup-polkit.rules`, lets the `plasma-setup` user take exactly
those actions without a password, and nobody else. polkit is the service that decides whether a
program may take an administrator's action. Accounts the wizard creates join `audio`
through `useradd`'s default and the groups in `/usr/share/kdos/xdg/plasmasetuprc` through
`usermod -a`. The wizard reads the first ordinary UID from `/etc/login.defs`.

**Other ports it needs.** The keyboard page needs `org.kde.plasma.private.kcm_keyboard` from
[plasma-desktop](#port-plasma-desktop) at build time (`ecm_find_qmlmodule(... REQUIRED)`). The
Wi-Fi page loads [plasma-nm](#port-plasma-nm)'s QML at run time. On a touch screen the wizard's
session shows [plasma-keyboard](#port-plasma-keyboard).
