## About

sddm-kcm is the Login Screen (SDDM) page of System Settings. You use it to change how the login
screen looks and behaves. SDDM calls the program that draws that screen the greeter.

The page does these things:

- It lists the greeter themes under `/usr/share/sddm/themes` and sets a theme's background.
- It sets the autologin user and session.
- It sets the range of user IDs the greeter shows.
- It sets the halt and reboot commands.
- Its "Apply Plasma Settings" button copies the signed-in user's `kdeglobals` (colours and
  fonts), `plasmarc`, `kcminputrc` (cursor theme and size, Num Lock) and `kwinoutputconfig.json`
  (screen layout and scale) to the greeter's own configuration.

Every change is written as root by a KAuth helper, `kcmsddm_authhelper`. A KAuth helper is a
small program that does one privileged task for a desktop program. This one writes into
`/etc/sddm.conf.d/kde_settings.conf`, the greeter user's configuration and the theme's
`theme.conf.user`.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

polkit is the service that decides whether a program may carry out a privileged action. The
helper has five polkit actions: `org.kde.kcontrol.kcmsddm.save`, `.installtheme`,
`.uninstalltheme`, `.sync` and `.reset`. All of them are `auth_admin`, which means polkit asks
for an administrator's password. polkit's default administrator rule names the `wheel` group. A
member of `wheel` therefore confirms each change with their own password in the agent's dialog,
and nobody else can change the greeter.

The page decides whether to list itself by asking `org.freedesktop.systemd1` on the system bus
whether `sddm.service` is enabled. The system bus in KDOS has no such name, so the call fails with
`ServiceUnknown`. Upstream treats that answer as "list the page", so the page is always shown.

"Apply Plasma Settings" writes into `~/.config` of the account named `sddm`, which the helper
looks up by that name. The greeter runs as that account and reads its own configuration from
there. Without an `sddm` account that has a home directory, the helper refuses the sync.

The configuration paths are compiled in from CMake cache variables. Their defaults are the paths
[sddm](#port-sddm) reads: `/etc/sddm.conf`, `/etc/sddm.conf.d` and `/usr/lib/sddm/sddm.conf.d`,
with sessions from `/usr/share/wayland-sessions` and `/usr/share/xsessions`.

The "Get New…" action opens KNewStuff with `sddmtheme.knsrc`, whose install command is the
bundled `sddmthemeinstaller`. KDOS restricts KNewStuff with `ghns=false` under
`[KDE Action Restrictions]`. That turns the action off, so nothing is downloaded and the
installer is never run.

[sddm](#port-sddm) and [systemsettings](#port-systemsettings) are in `depends` because the page
needs them at run time: it is a plugin that System Settings loads, and it configures SDDM.

Three more run-time dependencies come from the QML modules the page imports:

- The page's main file imports Kirigami and QtMultimedia. QtMultimedia previews a theme's video
  background there. These are [kirigami](#port-kirigami) and
  [qt6-qtmultimedia](#port-qt6-qtmultimedia).
- The Behavior page imports the KItemModels module, from [kitemmodels](#port-kitemmodels).

A missing module in the main file leaves the whole page blank.
