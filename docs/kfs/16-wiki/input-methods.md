# Input methods

An *input method* turns the keys you press into text that a
[keyboard layout](locale-and-console.md#changing-the-keyboard-layout-of-the-consoles-and-the-desktop)
alone cannot type, such as Chinese, Japanese, Korean or Hindi. On KDOS it is [fcitx5]{.idx}, which types
each language through an *engine*. KWin starts it with the session; there is no service to enable.

## Installation

The image carries fcitx5 and one engine, `m17n`, for the Indic scripts, Thai, Lao, Khmer, Tibetan,
Amharic and more. Install the others by [group](updating.md#groups), which brings the fonts for Chinese,
Japanese and Korean too, or by name, without fonts:

| Install | Engine | Types |
|:--|:--|:--|
| `lang-zh` | `pinyin`, `shuangpin`, `wbx`, `cangjie` | Chinese |
| `lang-ja` | `anthy` | Japanese |
| `lang-ko` | `hangul` | Korean |
| `lang-in` | `sayura`, and tables | Sinhala, more Indic methods, and LaTeX, IPA and emoji |
| [fcitx5-unikey](#port-fcitx5-unikey) | `unikey` | Vietnamese: Telex, VNI and VIQR |
| [fcitx5-rime](#port-fcitx5-rime) | `rime` | Chinese, through Rime's schemas |
| [fcitx5-chewing](#port-fcitx5-chewing) | `chewing` | Traditional Chinese by Zhuyin |
| [fcitx5-table-extra](#port-fcitx5-table-extra) | tables | Cangjie 3 and 5, Quick, Array 30, Boshiamy, Zhengma, Wubi 98, Cantonese |

For example:

```bash
sudo kdos update install lang-ja
```

The ports behind it are [fcitx5](#port-fcitx5), [fcitx5-m17n](#port-fcitx5-m17n),
[fcitx5-qt](#port-fcitx5-qt), [fcitx5-gtk](#port-fcitx5-gtk) for GTK programs under
[Xwayland](../../kdos/06-reference/glossary.md#xwayland), which every language group brings, and
[fcitx5-configtool](#port-fcitx5-configtool) for the **Input Method** page.

## Configuration

Change these on System Settings → **Input Method**. It writes them under `~/.config/fcitx5/`.

### ~/.config/fcitx5/profile

This file lists the engines a key can reach. The session writes it at the first login that finds none,
in this order:

1. `keyboard-<layout>`, plain typing in the system's layout, from `/etc/kdos/xkb.conf`.
2. `pinyin`, `anthy` and `hangul`.
3. On a machine set up for India, `m17n_hi_inscript` (Hindi) and `m17n_ta_tamil99` (Tamil). That means a
   layout `in`, or the time zone `Asia/Kolkata`.

fcitx5 offers only what is installed. An existing profile is never rewritten, so any engine that is not
in this list, every other m17n method included, is [added by hand](#adding-an-engine).

### /etc/xdg/fcitx5/config

This file holds the hotkeys. `~/.config/fcitx5/config` replaces it whole when it exists. KDOS moves one
key, because `Meta+Space` opens KRunner:

<!-- kfs:include fs/etc/xdg/fcitx5/config lines=16-28 pin=d03efcf96f8d -->

Each engine's own options are in `~/.config/fcitx5/conf/<addon>.conf`.

### /etc/xdg/fcitx5/conf/wayland.conf

KWin owns the keyboard layout. This file stops fcitx5 from writing its own over it:

<!-- kfs:include fs/etc/xdg/fcitx5/conf/wayland.conf -->

Leave *Allow Overriding System XKB Settings* off. Turned on, it can change the layout under the lock
screen too, and your password is then typed on another layout than you expect.

### /etc/xdg/fcitx5/conf/classicui.conf

This file makes the candidate window follow the accent, dark or light. The Input Method page saves a
copy in your home, which replaces it whole.

### ~/.local/share/fcitx5/rime

Rime compiles its data here the first time it starts, and types nothing until that is done. Put your
changes here in `*.custom.yaml` files, never under `/usr/share/rime-data`, then choose **Deploy** in its
tray menu. ``Ctrl+` `` or `F4` chooses a schema.

## Usage

### Typing in another language

1. Install the language's group, then log out and in. For Hindi, Tamil and the other languages of `m17n`
   nothing has to be installed: [add the method](#adding-an-engine), unless the machine is set up for
   India and the profile has it.
2. Click into a text field.
3. Press `Ctrl+Space`. The first time, this turns on the first installed engine of the profile.
4. Type, and choose a candidate by its number.
5. Press `Ctrl+Space` again for plain typing.

To step through several engines, hold `Ctrl` and press `Space` again: the second press turns the input
method off, and each one after it moves to the next engine. While an engine is on, the left `Shift`
alone switches to plain typing and back. The tray icon shows the engine in use.

### Adding an engine

1. Open System Settings → **Input Method** and choose **Add Input Method**.
2. Untick **Only Show Current Language**. The session's language is English, so with it ticked the list
   holds only English layouts.
3. Pick the engine, such as **Shuangpin** or **Rime**. The m17n methods end in *(M17N)*. Choose **Add**,
   then **Apply**.

### Switching engine from a prompt

Run these in Konsole, which is the text field they act on:

```bash
fcitx5-remote                # 1 inactive, 2 active, 0 no text field has the focus
fcitx5-remote -n             # the engine in use
fcitx5-remote -s anthy       # switch to anthy
fcitx5-remote -s keyboard-de # back to the layout, on a German machine
```

An engine that is not in the profile cannot be switched to. `fcitx5-remote --check` exits 1 when fcitx5
is not running.

### The on-screen keyboard

Only one input method runs at a time. System Settings → **Keyboard** → **Virtual Keyboard** chooses
between fcitx5 and [Plasma Keyboard](accessibility.md#the-on-screen-keyboard).

## Tips

- Do not set `GTK_IM_MODULE` or `QT_IM_MODULE`. Each toolkit finds fcitx5 by itself, and a value can cut
  off every program of that toolkit, boxed ones included.
- Which shapes Han characters take is a matter of fonts. See
  [Han text and the language groups](fonts-and-theming.md#han-text-and-the-language-groups).
- On the live medium your profile lasts until power-off, unless the medium has a
  [persistence store](live-persistence.md).

## Troubleshooting

**`Ctrl+Space` does nothing.**

1. Run `pgrep -a fcitx5`. If it prints nothing, choose **Fcitx 5** on the Virtual Keyboard page.
2. Run `fcitx5-remote -n` after `Ctrl+Space`. If it prints a layout, such as `keyboard-us`, no engine of
   the profile is installed. `kdos update groups` shows which groups are. Install one and log in again,
   or [add the engine](#adding-an-engine).
3. Try another program. If it works there, the first program's toolkit is the cause.

**A GTK program takes no input.** Unset any `GTK_IM_MODULE` of your own. Then ask what GTK chose:

```bash
gtk-query-settings | grep im-module      # GTK 3: wayland
gtk4-query-settings | grep im-module     # GTK 4: empty
```

Under Xwayland, a GTK program needs `fcitx5-gtk`, which comes with any language group.
`grep fcitx5 /usr/lib/gtk-3.0/3.0.0/immodules.cache` must print its lines.

**The keyboard layout goes back to another one at every login.**

1. Look for a `LayoutList` you did not choose: `grep -E 'LayoutList|Use' ~/.config/kxkbrc`.
2. Check that the override above is off. This must print `False`:

   ```bash
   grep -r 'XKB Settings' ~/.config/fcitx5/conf/wayland.conf /etc/xdg/fcitx5/conf/wayland.conf
   ```

3. Set the layout on System Settings → **Keyboard**, or delete `~/.config/kxkbrc` and log in again for
   the system's.

**Anything else.** `fcitx5-diagnose` prints a report. fcitx5's messages are in the session log,
`~/.local/share/sddm/wayland-session.log`.

## Known gaps

- [X11 programs other than GTK ones get no input method](../../kdos/06-reference/known-gaps.md#x11-programs-other-than-gtk-ones-get-no-input-method)
- [Rime runs without its plug-ins, and Rime and Chewing have not been typed with](../../kdos/06-reference/known-gaps.md#rime-runs-without-its-plug-ins-and-rime-and-chewing-have-not-been-typed-with)
- [Every program speaks English](../../kdos/06-reference/known-gaps.md#every-program-speaks-english)

## See also

- [Input methods](../../kdos/03-architecture/session.md#input-methods): how KWin, fcitx5 and the
  toolkits are connected
- [Locale and console](locale-and-console.md), [Xwayland and X11 applications](xwayland-and-x11-apps.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 447.* Previous: [446. Xwayland and X11 applications](xwayland-and-x11-apps.md) · [Contents](../README.md) · Next: [448. Fonts and theming](fonts-and-theming.md)
