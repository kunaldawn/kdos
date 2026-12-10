# Input methods

This page is for typing a language that a
[keyboard layout](locale-and-console.md#changing-the-keyboard-layout-of-the-consoles-and-the-desktop)
alone cannot type. Chinese, Japanese, Korean and the Indic scripts are among them. An *input
method* is a program that turns the keys you press into such text. On KDOS that program is
[fcitx5]{.idx}, and it types each language through an *engine*, such as `pinyin` for Chinese or
`anthy` for Japanese.

The page covers:

- which engines ship;
- how KWin, the desktop's compositor (the program that puts every window on the screen), starts
  them;
- the files and the settings page they are configured through;
- switching between them;
- what to check when typing comes out as Latin.

How the engine, KWin and the application are wired together is in
[Input methods](../../kdos/03-architecture/session.md#input-methods).

## Installation

The input method is spread over these [ports](../17-appendices/glossary.md#port):

| Port | Provides |
|:--|:--|
| [fcitx5](#port-fcitx5) | The engine framework, its candidate window, `fcitx5-remote`, `fcitx5-diagnose`, and the English keyboard engine |
| [fcitx5-chinese-addons](#port-fcitx5-chinese-addons), over [libime](#port-libime) | `pinyin`, `shuangpin` and the table methods such as `wbx` (Wubi) and `cangjie` |
| [fcitx5-anthy](#port-fcitx5-anthy), over [anthy-unicode](#port-anthy-unicode) | `anthy`, for Japanese |
| [fcitx5-hangul](#port-fcitx5-hangul), over [libhangul](#port-libhangul) | `hangul`, for Korean |
| [fcitx5-m17n](#port-fcitx5-m17n), over [m17n-lib](#port-m17n-lib) and [m17n-db](#port-m17n-db) | `m17n_<language>_<method>`, such as `m17n_hi_inscript`, `m17n_hi_itrans`, `m17n_ta_tamil99` and `m17n_bn_inscript`: the Indic scripts, Sinhala, Thai, Lao, Khmer, Tibetan, Amharic and more |
| [fcitx5-table-other](#port-fcitx5-table-other) | Table methods typed by fcitx5-chinese-addons' table engine: Indic tables such as Tamil Remington and Malayalam phonetic, Amharic, Arabic, Cyrillic, IPA, LaTeX and emoji |
| [fcitx5-sayura](#port-fcitx5-sayura) | `sayura`, for Sinhala |
| [fcitx5-table-extra](#port-fcitx5-table-extra) | More Chinese tables: Cangjie 3 and 5, Quick, Array 30, Boshiamy, Zhengma, Wubi 98 and Cantonese |
| [fcitx5-unikey](#port-fcitx5-unikey) | `unikey`, for Vietnamese: Telex, VNI and VIQR |
| [fcitx5-rime](#port-fcitx5-rime), over [librime](#port-librime) and [rime-data](#port-rime-data) | `rime`, for Chinese through Rime's schemas: Luna Pinyin (Traditional, Simplified and Fluency), Terra Pinyin, Bopomofo, Cangjie 5 and Stroke, chosen from Rime's own menu |
| [fcitx5-chewing](#port-fcitx5-chewing), over [libchewing](#port-libchewing) | `chewing`, for Traditional Chinese by Zhuyin (Bopomofo), with phrase prediction |
| [fcitx5-qt](#port-fcitx5-qt) | fcitx5's Qt 6 module, for Qt 6 programs that do not use the Wayland text-input route |
| [fcitx5-gtk](#port-fcitx5-gtk) | fcitx5's GTK 3 and GTK 4 modules, which reach fcitx5 over D-Bus: the route of a GTK program under Xwayland |
| [fcitx5-configtool](#port-fcitx5-configtool) | System Settings → **Input Method**, and `fcitx5-config-qt` |
| [kwin](#port-kwin) | Starts fcitx5 for the session and relays it to applications over `text-input` |
| [plasma-keyboard](#port-plasma-keyboard) | The on-screen keyboard, the other input method KWin can start |

The `50_desktop` [phase](../17-appendices/glossary.md#phase) builds all of them except m17n-lib,
m17n-db, librime, rime-data and libchewing, which `41_system` builds.

Not every engine is on the ISO. The [base](../17-appendices/glossary.md#base) that the ISO carries
holds:

- the framework and its pieces: fcitx5, fcitx5-qt, fcitx5-configtool, kwin and plasma-keyboard;
- one engine, fcitx5-m17n with its two libraries. The base's fonts already draw its Indic
  scripts.

Every other engine comes with its language [group](../17-appendices/glossary.md#group), which
also brings fcitx5-gtk. The Chinese, Japanese and Korean groups bring the fonts the language needs
as well. You can also install an engine by name:

| Group | Engine | Install |
|:--|:--|:--|
| `lang-zh` | fcitx5-chinese-addons | `sudo kdos update install lang-zh` |
| `lang-ja` | fcitx5-anthy | `sudo kdos update install lang-ja` |
| `lang-ko` | fcitx5-hangul | `sudo kdos update install lang-ko` |
| `lang-in` | fcitx5-table-other and fcitx5-sayura, with fcitx5-chinese-addons for the table engine | `sudo kdos update install lang-in` |
| — | fcitx5-unikey | `sudo kdos update install fcitx5-unikey` |
| — | fcitx5-table-extra | `sudo kdos update install fcitx5-table-extra` |
| — | fcitx5-rime | `sudo kdos update install fcitx5-rime` |
| — | fcitx5-chewing | `sudo kdos update install fcitx5-chewing` |

An engine installed by name brings no fonts: Chinese needs [noto-cjk](#port-noto-cjk), which
`lang-zh` carries, or `sudo kdos update install noto-cjk` alone.

Installing a group is in [Groups](updating.md#groups).

You do not start fcitx5 yourself. There is no service script and no autostart entry.
[KWin](../../kdos/06-reference/glossary.md#kwin) starts fcitx5 as the session's input method and
restarts it if it dies, from `fs/usr/share/kdos/xdg/kwinrc`:

<!-- kfs:include fs/usr/share/kdos/xdg/kwinrc lines=54-58 pin=86dcb86db396 -->

A *toolkit* is the library a program draws its windows with, such as Qt or GTK, and each toolkit
has its own way to reach an input method. Two environment variables (named values a program
inherits when it starts), `QT_IM_MODULE` and `GTK_IM_MODULE`, can force that choice. The session
wrapper, the script the login screen starts the desktop session through, clears both, so each
toolkit picks its route itself:

- Qt 6, GTK 3 and GTK 4 reach fcitx5 through KWin's `text-input`, the Wayland protocol KWin
  relays typed text over.
- A GTK program under [Xwayland](../../kdos/06-reference/glossary.md#xwayland) reaches fcitx5
  through fcitx5-gtk's module over the session bus, the D-Bus message bus the programs of one
  login session call each other on.

Why each toolkit picks what it does is in
[Input methods](../../kdos/03-architecture/session.md#input-methods).

## Configuration

### ~/.config/fcitx5/profile

This file lists which engines a key can reach. You do not have to write it: `/etc/skel`, the
directory a new account's home is copied from, carries none, and the session writes it at the
first login, before KWin starts fcitx5, from the system keyboard layout in `/etc/kdos/xkb.conf`.

The generated profile is one group, `Default`. A group here is fcitx5's own term for a list of
engines you switch between, and is not a language group:

- Its `Default Layout` is the first layout of `XKBLAYOUT` with the first variant of `XKBVARIANT`
  after a dash (`de-nodeadkeys`).
- Its first item is `keyboard-<layout>`.
- Then come `pinyin`, `anthy` and `hangul`, the engines of the three CJK (Chinese, Japanese and
  Korean) language groups.
- Then, on a machine set up for India, and when fcitx5-m17n's add-on is installed, as it is on
  the base, come `m17n_hi_inscript` (Hindi Inscript) and `m17n_ta_tamil99` (Tamil 99). A machine
  is set up for India by the rule the installer ticks `lang-in` by: `in` is among `XKBLAYOUT`'s
  layouts, or `/etc/localtime` links to `Asia/Kolkata`'s zone file.

Any other machine's profile names no m17n method. The first `Ctrl+Space` turns on the first
installed engine after the layout, so on a machine with no CJK group an m17n method in the
profile would turn on Hindi.

fcitx5 offers an item only when its engine is installed, so the profile can name engines you
have not installed yet.

With no layout in `xkb.conf` the session takes the one locale1 serves, which follows the console
keymap, and `us` when that names none either. locale1 is the system service that programs ask
for the system-wide keyboard layout. A profile that exists is never rewritten, so the choices you
make on the Input Method page stand.

The code is in `fs/usr/local/lib/kdos/session-common.sh`, which `kdos-session-wrapper` and the
Plasma environment script both call:

<!-- kfs:include fs/usr/local/lib/kdos/session-common.sh lines=154-253 pin=67f3803ac8d2 -->

The first item is the *inactive* state, plain typing in the layout. The others are what turning
the [input method]{.idx} on can reach. The Input Method page edits this file, and fcitx5 writes
it itself when it saves its state.

The layout in the profile can matter beyond fcitx5. With *Allow Overriding System XKB Settings*
on, fcitx5 writes the group's layout into `~/.config/kxkbrc`. That file outranks
`/etc/xdg/kxkbrc`, which holds the installer's layout and is rewritten by
[kdos-settingsd](#port-kdos-settingsd) on every locale1 layout change. A profile naming another
layout would therefore put that layout under the lock screen too. KDOS ships the option off (see
`wayland.conf` below), and you can turn it back on from the Input Method page. Because the
generated profile names the system's layout, the layout fcitx5 writes then is still the
system's.

### /etc/xdg/fcitx5/config

This file holds fcitx5's global options, its hotkeys among them. fcitx5 reads one file:
`~/.config/fcitx5/config` when it exists, else this one. `Meta+Space` opens
[KRunner](../../kdos/06-reference/glossary.md#krunner), Plasma's search and launch bar, so KDOS
moves group switching off `Meta+Space`, from `fs/etc/xdg/fcitx5/config`:

<!-- kfs:include fs/etc/xdg/fcitx5/config lines=16-28 pin=d03efcf96f8d -->

An add-on is a plug-in that fcitx5 loads, such as an engine. Each add-on's options are in
`~/.config/fcitx5/conf/<addon>.conf`, such as `conf/pinyin.conf`, once the Input Method page has
saved them. Without one, fcitx5 reads `fcitx5/conf/<addon>.conf`
along `XDG_CONFIG_DIRS`, the list of directories programs search for system configuration.

### /etc/xdg/fcitx5/conf/wayland.conf

This file holds the options of fcitx5's Wayland module. KDOS uses it to turn off *Allow
Overriding System XKB Settings*. XKB is the keyboard layout system the desktop uses.

The reason is that KWin owns the keyboard layout list. With the option on, fcitx5 writes its
group's layout, the one in the profile above, into `~/.config/kxkbrc` at every start and on
every input-method change. That replaces the layout the installer, locale1 or
System Settings → Keyboard set. From `fs/etc/xdg/fcitx5/conf/wayland.conf`:

<!-- kfs:include fs/etc/xdg/fcitx5/conf/wayland.conf -->

With it off, the profile's `keyboard-<layout>` first item is only the inactive state: fcitx5
decodes keys with the keymap KWin hands it, whatever layout that is.

### /etc/xdg/fcitx5/conf/classicui.conf

This file holds the options of fcitx5's candidate window, the small window that lists the
characters or words you can choose from while you type. Its compiled default is the light
`default` theme on every desktop. KDOS changes two things:

- It sets `UseDarkTheme=True` with `DarkTheme=default-dark`, so the window follows the portal's
  colour scheme: dark under the seven dark accents, light under Paper.
- It sets `UseAccentColor=True`, so the window's highlight is the portal's accent colour.

Here the [portal](../../kdos/06-reference/glossary.md#portal) is the desktop service the window
reads the colour scheme and the accent colour from.

A copy the Input Method page saves in `~/.config/fcitx5/conf/classicui.conf` replaces this one
whole.

### ~/.local/share/fcitx5/rime

The Rime engine's own data. Rime reads its schemas and dictionaries from `/usr/share/rime-data`,
which [rime-data](#port-rime-data) fills with Rime's preset set and fcitx5-rime adds its
`fcitx5.yaml` to, and compiles them into this directory: the first time the engine starts, and
again after **Deploy** in its tray menu. Until that first compile has finished, typing produces no
candidates. Changes go in `*.custom.yaml` files here, such as a
`default.custom.yaml` whose `patch:` sets `schema_list`, and take effect at the next Deploy;
nothing under `/usr/share/rime-data` is edited. ``Ctrl+` `` or `F4` opens Rime's schema menu
while the engine is on.

### The build

This section is for readers who want to see how the ports are compiled. fcitx5 is built for
[Wayland]{.idx} only, with no X11 frontend and no autostart entry
(`ports/core/input/fcitx5/build.sh`); every flag is explained on its
[package page](#port-fcitx5):

<!-- kfs:include ports/core/input/fcitx5/build.sh lines=15-37 pin=fae713b9465c -->

The GTK modules are built for GTK 3 and GTK 4 alone. The build also writes
`/usr/lib/gtk-3.0/3.0.0/immodules.cache`, the list GTK 3 loads a module through, because GTK 3
ignores a module that list does not name (`ports/core/input/fcitx5-gtk/build.sh`; the reasons
are on its [package page](#port-fcitx5-gtk)):

<!-- kfs:include ports/core/input/fcitx5-gtk/build.sh lines=14-30 pin=620f4bf4e677 -->

The Chinese engines are built without cloud pinyin, which would send what you type to a remote
service:

<!-- kfs:include ports/core/input/fcitx5-chinese-addons/build.sh lines=20-22 pin=ac3f6438b8e8 -->

### Inside a box

A [box](../../kdos/06-reference/glossary.md#box) is the container a boxed application runs in. A
boxed application reaches fcitx5 through KWin, never directly. `kdos-appbox`, the program that
starts boxed applications, sets one variable for it (`src/system/kdos-appbox/main.c`):

<!-- kfs:include src/system/kdos-appbox/main.c lines=529-541 pin=afbe7df0b3c1 -->

## Usage

### Typing in another language

1. Install the language's group, if you have not: `sudo kdos update install lang-zh` (or
   `lang-ja`, `lang-ko`, `lang-in`), then log out and in again so fcitx5 loads the new engine.
   The m17n engine, for Hindi, Tamil and the other Indic scripts, is already installed; outside a
   machine set up for India, add its method (`m17n_hi_inscript`, say) on the Input Method page
   first, since the profile names it only there.
2. Click into a text field of an application, host or boxed.
3. Press `Ctrl+Space` to turn the input method on. fcitx5 switches from the layout item
   (`keyboard-de` on a German machine) to the engine used last. The first time, that is the
   first installed engine after it in the profile (`pinyin`, then `anthy`, then `hangul`, then
   `m17n_hi_inscript` where the profile names it), so on a machine set up for India with no CJK
   group it is Hindi Inscript.
4. Type. The text being composed is shown in the field, and the numbered candidates appear in
   fcitx5's candidate window beside it. Choose a candidate with its number key.
5. Press `Ctrl+Space` again to go back to plain typing.

To reach another engine, press `Ctrl+Space` and keep `Ctrl` held. The second `Space` turns the
input method off again, and each `Space` after it steps to the next engine in the group.

While an engine is on, the left `Shift` on its own switches to plain typing and back. The input
method's tray icon shows which engine is in use.

### Adding an engine

The profile starts with a few engines. To add another one you have installed:

1. Open System Settings → **Input Method**.
2. Choose **Add Input Method**. The list opens with **Only Show Current Language** ticked, and
   the session's language is always English, so it holds only English keyboard layouts. Untick
   it, or type the engine's name in the list's **Search…** field. Pick the engine, for example
   **Shuangpin**, **Wubi**, **Anthy**, **Rime**, **Chewing**, or one of the m17n methods, whose
   names end in *(M17N)*, and choose **Add**.
3. Choose **Apply**. fcitx5 reloads, and the engine is in the group at once.

The same page sets the hotkeys and, through each engine's configure button, its options.

### The language's glyph forms

Chinese, Japanese and Korean share many characters, but each language draws some of them in its
own shape. Which shape you see depends on which font variant comes first.

Each language group carries [noto-cjk](#port-noto-cjk) and a default that makes that language's
variant of it the first CJK face:

- [noto-cjk-prefer-ja](#port-noto-cjk-prefer-ja) in `lang-ja` (Noto Sans CJK JP);
- [noto-cjk-prefer-zh](#port-noto-cjk-prefer-zh) in `lang-zh` (SC, Simplified Chinese);
- [noto-cjk-prefer-ko](#port-noto-cjk-prefer-ko) in `lang-ko` (KR).

The session runs in `en_US.UTF-8`, so the text typed here names no language, and the default
decides whether a kanji takes its Japanese or its Korean or Chinese shape. With two groups
installed, the lower file name wins, `ja` before `ko` before `zh`. How fontconfig, the library
that picks the font for a piece of text, orders them is in
[Han text and the language groups](fonts-and-theming.md#han-text-and-the-language-groups).

### Switching engine from a prompt

`fcitx5-remote` asks the running fcitx5 which engine is in use, or tells it to switch:

```bash
fcitx5-remote -n             # the engine in use
fcitx5-remote -s anthy       # switch to anthy
fcitx5-remote -s keyboard-de # back to the layout, on a German machine
fcitx5-remote                # 1 inactive, 2 active, 0 no text field has the focus
```

Each of these acts on the text field that has the focus, so run them in Konsole, the terminal
program, which is itself such a field. An engine that is not in the profile's group cannot be
switched to.
`fcitx5-remote --check` exits with status 1 and starts nothing when fcitx5 is not running.

### The on-screen keyboard

The on-screen keyboard is the other input method KWin can start, and only one input method runs
at a time. System Settings → **Keyboard** → **Virtual Keyboard** chooses between fcitx5 and
Plasma Keyboard. See [Accessibility](accessibility.md#the-on-screen-keyboard).

### The live medium and an installed system

The engines and the profile are the same on both. On the live medium the home directory is in
memory, so a changed profile lasts until power-off unless a persistence store exists
([kdos persist](../../kdos/04-programs/kdos-command.md#kdos-persist)).

## Tips

- `kdos doctor` says whether fcitx5 is running.
- Leave `GTK_IM_MODULE` unset, and do not set `QT_IM_MODULE=fcitx` in a profile. The session
  wrapper clears both, but a value set later in `plasma-workspace/env` chooses the route for
  every program of that toolkit. That includes boxed programs, where the D-Bus route does not
  exist.
- `fcitx5-gtk3-immodule-probing` and `fcitx5-gtk4-immodule-probing`, run in Konsole, print the
  module a GTK 3 or GTK 4 program started there would use: `fcitx` for fcitx5-gtk's, `wayland`
  for KWin's `text-input`. Both commands come with fcitx5-gtk, so they exist only once a
  language group is installed.

## Troubleshooting

**`Ctrl+Space` does nothing and every key arrives as Latin.**

1. Run `pgrep -a fcitx5`, which lists the running fcitx5 process. No line means fcitx5 is not
   running. Check that **Fcitx 5** is chosen on the Virtual Keyboard page, and run
   `grep -A1 Wayland ~/.config/kwinrc` to look for an `InputMethod` of your own that names
   something else.
2. Run `fcitx5-remote -n` while the field has the focus. If it prints the layout item, such as
   `keyboard-us`, after `Ctrl+Space`, no engine in the profile is installed. The profile names
   pinyin, anthy and hangul, each of which comes only with its language group, and the m17n
   methods only when fcitx5-m17n was installed at the first login of a machine set up for India.
   `kdos update groups` shows which groups are installed. Install the one you need with
   `sudo kdos update install lang-zh` (or `lang-ja`, `lang-ko`, `lang-in`), then log out and back
   in, and add an engine the profile does not name on the Input Method page.
3. Try the input method in another program. If it works in another GTK or Qt program and not in
   this one, the toolkit is the cause.

**A GTK application takes no input method although others do.** Something in its environment
sets `GTK_IM_MODULE`, a wrapper script or a profile of your own. Unset it there.

On Wayland, check which module GTK chose:

- `gtk-query-settings | grep im-module` must print `wayland` for GTK 3.
- `gtk4-query-settings | grep im-module` must print an empty string for GTK 4. GTK 4 prints
  `simple`, plain typing, when no portal backend answers `org.gnome.desktop.interface`, which
  [xdg-desktop-portal-gtk](#port-xdg-desktop-portal-gtk) serves.

GTK 3 reads the same portal under `GTK_USE_PORTAL=1` and still prints `wayland`: it sets that
value itself whenever KWin offers `text-input-v3`, above the portal's empty one.

Under Xwayland, `grep fcitx5 /usr/lib/gtk-3.0/3.0.0/immodules.cache` must print the module's
lines. Without them GTK 3 never loads fcitx5-gtk's module and falls back to plain typing.
fcitx5-gtk comes with a language group, so with no group installed the cache has no fcitx5 lines
and a GTK program under Xwayland has no input method.

**The keyboard layout goes back to another one at every login.** Work through these checks:

1. Run `grep -E 'LayoutList|Use' ~/.config/kxkbrc`. If it prints a `LayoutList` you did not
   choose, something wrote it for you.
2. Run
   `grep -r 'XKB Settings' ~/.config/fcitx5/conf/wayland.conf /etc/xdg/fcitx5/conf/wayland.conf`.
   It must print `False`. A `True` of your own, saved from the Input Method page, lets fcitx5
   write its group's layout into `kxkbrc` again.
3. Run `grep 'Default Layout' ~/.config/fcitx5/profile`. It names the layout fcitx5 writes.
4. Then set the layout on System Settings → Keyboard, or delete `~/.config/kxkbrc` and log in
   again to take the system's.

**Running fcitx5 in the foreground for its messages.** `fcitx5-diagnose` prints upstream's report
of the environment. KWin restarts fcitx5 when it exits; its messages go to the session log,
`~/.local/share/sddm/wayland-session.log`.

## Known gaps

- [Every program speaks English](../../kdos/06-reference/known-gaps.md#every-program-speaks-english):
  input methods type other languages, but no program's menus are translated

## See also

- [Input methods](../../kdos/03-architecture/session.md#input-methods): how KWin starts fcitx5 and
  relays typed text to applications
- [The environment a box receives](../../kdos/03-architecture/session.md#the-environment-a-box-receives)
- [Accessibility](accessibility.md): the on-screen keyboard and the other aids
- [Locale and console](locale-and-console.md): the keyboard layout the session types in
- [Xwayland and X11 applications](xwayland-and-x11-apps.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 441.* Previous: [440. Xwayland and X11 applications](xwayland-and-x11-apps.md) · [Contents](../README.md) · Next: [442. Fonts and theming](fonts-and-theming.md)
